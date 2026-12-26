// Draws the game's models quickly. Everything of one kind goes to the graphics chip in a single command.
import * as T from 'three';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';
import { M } from './names.js';

export { T, M };
const S = { Hull: 0, Alien: 1, Glass: 2, Glow: 3, Flame: 4, Sky: 5, Planet: 6, Rock: 7, Land: 8, Room: 9, Ray: 10 };
const RAD = Math.PI / 180;
const END = '\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}';
// Places a point, for one object or for many drawn together.
const PLACE = `
#ifdef USE_INSTANCING
	mat4 Where = modelMatrix * instanceMatrix;
#else
	mat4 Where = modelMatrix;
#endif
	vec4 world = Where * vec4(position, 1.0);
	vec4 seen = viewMatrix * world;
	gl_Position = projectionMatrix * seen;
#ifdef USE_INSTANCING_COLOR
	tint = instanceColor;
#else
	tint = vec3(1.0);
#endif
`;
const FACING = 'facing = abs(dot(normalize(mat3(viewMatrix) * mat3(Where) * normal), normalize(-seen.xyz)));';

const colour = hex => new T.Color(hex);

export async function createEngine(rules, canvasHost, onProgress) {
	const renderer = new T.WebGLRenderer({ antialias: false, powerPreference: 'high-performance', stencil: false });
	renderer.toneMapping = T.ACESFilmicToneMapping;
	renderer.toneMappingExposure = 1.05;
	renderer.shadowMap.enabled = true;
	renderer.shadowMap.type = T.PCFShadowMap;
	canvasHost.prepend(renderer.domElement);

	// ---- Pictures ----
	const loader = new T.TextureLoader();
	const pictures = {};
	const steep = Math.min(4, renderer.capabilities.getMaxAnisotropy());
	async function picture(name, isColour = true, repeats = true) {
		if (!pictures[name]) {
			pictures[name] = loader.loadAsync(`Art/${name}.jpg`).then(map => {
				if (isColour) map.colorSpace = T.SRGBColorSpace;
				if (repeats) map.wrapS = map.wrapT = T.RepeatWrapping;
				map.anisotropy = steep;
				map.flipY = false;
				return map;
			});
		}
		return pictures[name];
	}
	const wanted = [['Hull_Colour'], ['Hull_Normal', false], ['Alien_Colour'], ['Alien_Normal', false], ['Alien_Lights'], ['Fire', true, false], ['Flare', true, false], ['Energy'], ['Land', false], ['Earth'], ['Sky1']];
	const X = {};
	let done = 0;
	await Promise.all(wanted.map(async ([name, ...rest]) => { X[name] = await picture(name, ...rest); onProgress(++done / wanted.length); }));

	// ---- Reflections: what metal sees in space, and in the hangar ----
	const maker = new T.PMREMGenerator(renderer);
	function reflections(inHangar) {
		const room = new T.Scene(), walls = new T.Mesh(new T.SphereGeometry(50, 32, 16), new T.MeshBasicMaterial({ map: X.Sky1, side: T.BackSide, color: new T.Color(2.2, 2.2, 2.4) }));
		room.add(walls);
		const lamp = (hex, strength, at, size) => {
			const panel = new T.Mesh(new T.PlaneGeometry(size, size), new T.MeshBasicMaterial({ color: colour(hex).multiplyScalar(strength), side: T.DoubleSide }));
			panel.position.set(...at);
			panel.lookAt(0, 0, 0);
			room.add(panel);
		};
		if (inHangar) {
			walls.material.color.setRGB(0.22, 0.25, 0.33);
			for (const x of [-12, 12]) for (let i = 0; i < 4; i++) lamp(0xf2faff, 4, [x, 24, -20 + i * 12], 5);
			lamp(0x36c8f5, 0.5, [0, 4, -30], 16); lamp(0xffa24a, 1.6, [-30, 4, 4], 8); lamp(0x7fd8ff, 1.6, [30, 2, 8], 12);
		} else {
			lamp(0xffffff, 6, [-20, 30, 10], 14); lamp(0x438cff, 3, [25, 8, 25], 14); lamp(0xb43e91, 2, [-26, -6, -20], 18);
		}
		return maker.fromScene(room, 0.02).texture;
	}
	const mirrors = { space: reflections(false), hangar: reflections(true) };

	// ---- Materials ----
	const light = (options) => new T.ShaderMaterial({ transparent: true, depthWrite: false, blending: T.AdditiveBlending, ...options });
	const metals = [], glows = [], flames = [];
	const additive = {
		flame: (tint, strength = 1, fall = 1.6) => light({
			uniforms: { c: { value: tint }, k: { value: strength }, f: { value: fall } },
			vertexShader: `varying vec2 vUv;varying float facing;varying vec3 tint;void main(){vUv=uv;${PLACE}${FACING}}`,
			fragmentShader: 'varying vec2 vUv;varying float facing;varying vec3 tint;uniform vec3 c;uniform float k,f;void main(){float a=pow(max(0.,1.-vUv.y),f)*pow(facing,1.8);gl_FragColor=vec4((c*2.2+vec3(pow(facing,6.)*pow(max(0.,1.-vUv.y),3.)*1.6))*a*k*tint,1.);}',
		}),
		ghost: (hex, strength) => light({
			uniforms: { c: { value: colour(hex) }, k: { value: strength } },
			vertexShader: `varying float facing;varying vec3 tint;void main(){${PLACE}${FACING}}`,
			fragmentShader: 'varying float facing;varying vec3 tint;uniform vec3 c;uniform float k;void main(){gl_FragColor=vec4(c*(.12+pow(1.-facing,1.6)*1.5)*k,1.);}',
		}),
		ray: () => light({
			side: T.DoubleSide,
			vertexShader: `varying vec2 vUv;varying vec3 tint;void main(){vUv=uv;${PLACE}}`,
			fragmentShader: 'varying vec2 vUv;varying vec3 tint;void main(){float e=sin(vUv.x*3.14159);gl_FragColor=vec4(tint*e*e*pow(max(0.,1.-vUv.y),1.6)*smoothstep(0.,.14,vUv.y),1.);}',
		}),
		bubble: () => light({
			uniforms: { t: { value: X.Energy } },
			vertexShader: `varying vec2 vUv;varying float facing;varying vec3 tint;void main(){vUv=uv;${PLACE}${FACING}}`,
			fragmentShader: 'varying vec2 vUv;varying float facing;varying vec3 tint;uniform sampler2D t;void main(){float r=pow(1.-facing,2.5);float e=texture2D(t,vUv*vec2(3.,1.5)).r;gl_FragColor=vec4(tint*(r*1.5+e*(.25+r)*.9),1.);}',
		}),
		// Flat pictures of light. The second attribute picks one frame of a 4 by 4 sheet, or -1 for the whole picture.
		sprite: map => light({
			side: T.DoubleSide, depthTest: true,
			uniforms: { t: { value: map } },
			vertexShader: `attribute float frame;varying vec2 vUv;varying vec3 tint;void main(){vUv=vec2(uv.x,1.-uv.y);if(frame>=0.)vUv=(vUv+vec2(mod(frame,4.),floor(frame/4.)))*.25;${PLACE}}`,
			fragmentShader: 'varying vec2 vUv;varying vec3 tint;uniform sampler2D t;void main(){gl_FragColor=vec4(texture2D(t,vUv).rgb*tint,1.);}',
		}),
		sheet: () => light({
			side: T.DoubleSide,
			vertexShader: `varying vec3 tint;void main(){${PLACE}}`,
			fragmentShader: 'varying vec3 tint;void main(){gl_FragColor=vec4(tint,1.);}',
		}),
	};
	const land = tint => new T.ShaderMaterial({
		uniforms: { t: { value: X.Land }, c: { value: tint } },
		vertexShader: `varying vec3 n;varying vec2 vUv;varying float d;varying vec3 tint;void main(){vUv=uv;${PLACE}n=normalize(mat3(Where)*normal);d=-seen.z;}`,
		fragmentShader: `uniform sampler2D t;uniform vec3 c;varying vec3 n;varying vec2 vUv;varying float d;varying vec3 tint;void main(){vec3 N=normalize(n);
vec3 paint=mix(vec3(.025,.007,.009),c,smoothstep(.5,.92,N.y))*(texture2D(t,vUv).r*2.);float l=max(0.,dot(N,normalize(vec3(-.8,.34,-.45))));
float fog=pow(clamp((d-900.)/4600.,0.,1.),.75);gl_FragColor=vec4(mix(paint*(vec3(1.,.39,.216)*l*1.25+vec3(.07,.045,.075)),vec3(.023,.003,.0037),fog),1.);${END}`,
	});
	// Interior mapping: works out what the eye would see in the room behind each window.
	const room = () => new T.ShaderMaterial({
		vertexShader: `varying vec2 vUv;varying vec3 eye;varying vec3 tint;void main(){vUv=uv;${PLACE}vec3 n=normalize(mat3(Where)*normal);vec3 e=normalize(cameraPosition-world.xyz);vec3 r=normalize(cross(vec3(0.,1.,0.),n));eye=vec3(dot(e,r),dot(e,-normalize(cross(n,r))),dot(e,n));}`,
		fragmentShader: `varying vec2 vUv;varying vec3 eye;varying vec3 tint;float hash(vec2 p){p=mod(p,61.);return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
void main(){vec2 cell=floor(vUv),f=fract(vUv);vec3 d=vec3(-eye.x,-eye.y*1.5,max(eye.z,.02));vec3 p=vec3(f,0.);vec3 t=(step(vec3(0.),d)-p)/(d+vec3(1e-4)*step(abs(d),vec3(1e-4)));float m=min(t.x,min(t.y,t.z));vec3 h=p+d*m;
float a=hash(cell),b=hash(cell+7.3);vec3 lamp=mix(vec3(1.,.62,.28),vec3(.45,.75,1.),step(.72,b));float s=.5;
if(t.z<=m+1e-5){s=.75*(.7+.5*step(.12,abs(h.x-b))*step(.2,h.y));}else if(t.y<=m+1e-5){s=d.y>0.?.28:1.5*(.35+2.*step(abs(h.x-.5),.18));}
s*=1.15-.65*h.z;float q=.35+.3*b;vec3 g=p+d*(q/d.z);if(q/d.z<m){float w=abs(g.x-(.25+.5*a));if(g.y>.62&&w<.24)s*=.16;if(b>.45&&w<.05&&g.y>.38)s*=.12;}
float glass=step(.05,f.x)*step(f.x,.95)*step(.09,f.y)*step(f.y,.91);gl_FragColor=vec4(lamp*s*(step(.45,a)*.95+.03)*glass+vec3(.012,.016,.022),1.);${END}`,
	});
	function metal(options) {
		const made = new T.MeshStandardMaterial({ envMap: mirrors.space, ...options });
		made.userData.mirror = made.envMapIntensity;
		metals.push(made);
		return made;
	}
	async function planet(tint) {
		const red = tint.b < 0.1, teal = tint.r < 0.1;
		const air = red ? 'vec3(.38,.15,.063)' : teal ? 'vec3(.17,.52,.5)' : 'vec3(.10,.42,1.)';
		const made = metal({ map: await picture(red ? 'PlanetRed' : teal ? 'PlanetTeal' : 'Earth'), color: new T.Color(0.42, 0.45, 0.52), roughness: 0.85, metalness: 0, envMapIntensity: 0.03 });
		made.customProgramCacheKey = () => air;
		made.onBeforeCompile = shader => {
			shader.fragmentShader = shader.fragmentShader.replace('#include <opaque_fragment>', `float rim=pow(1.-abs(dot(normalize(vNormal),normalize(vViewPosition))),2.6);outgoingLight+=${air}*rim*1.6*min(1.,dot(reflectedLight.directDiffuse,vec3(4.))+.08);\n#include <opaque_fragment>`);
		};
		return made;
	}
	const known = {};
	async function material(part) {
		const key = part.s + ':' + part.c.join();
		return known[key] ||= (async () => {
			const c = new T.Color(...part.c);
			switch (part.s) {
				case S.Hull: return metal({ color: c, map: X.Hull_Colour, normalMap: X.Hull_Normal, normalScale: new T.Vector2(0.9, -0.9), roughness: 0.46, metalness: 0.45, envMapIntensity: 0.9 });
				case S.Alien: return metal({ color: c, map: X.Alien_Colour, normalMap: X.Alien_Normal, normalScale: new T.Vector2(1.1, -1.1), roughness: 0.4, metalness: 0.62, envMapIntensity: 1, emissiveMap: X.Alien_Lights, emissive: new T.Color(4, 4, 4) });
				case S.Glass: return metal({ color: c, roughness: 0.08, metalness: 0.9, envMapIntensity: 1.6 });
				case S.Glow: { const made = new T.MeshBasicMaterial({ color: c }); glows.push([made, c.clone()]); return made; }
				case S.Flame: { const made = additive.flame(c); flames.push(made); return made; }
				case S.Planet: return planet(c);
				case S.Rock: return metal({ color: c, map: X.Alien_Colour, normalMap: X.Alien_Normal, normalScale: new T.Vector2(1.2, -1.2), roughness: 0.92, metalness: 0, envMapIntensity: 0.35 });
				case S.Land: return land(c);
				case S.Room: return room();
				case S.Ray: return additive.ray();
				default: return new T.MeshBasicMaterial({ map: X.Sky1 });
			}
		})();
	}

	// ---- Models, built by the game's own code when first needed ----
	const models = {};
	async function model(index) {
		return models[index] ||= (async () => {
			const parts = JSON.parse(rules.model(index)), all = rules.points(parts.reduce((sum, p) => sum + p.n, 0) * 8);
			return Promise.all(parts.map(async p => {
				const shape = new T.BufferGeometry(), data = new T.InterleavedBuffer(all.slice(p.o * 8, (p.o + p.n) * 8), 8);
				shape.setAttribute('position', new T.InterleavedBufferAttribute(data, 3, 0));
				shape.setAttribute('normal', new T.InterleavedBufferAttribute(data, 3, 3));
				shape.setAttribute('uv', new T.InterleavedBufferAttribute(data, 2, 6));
				return { shape, paint: await material(p), surface: p.s };
			}));
		})();
	}
	const ready = {};
	async function prepare(indexes) {
		for (const index of indexes) ready[index] = await model(index);
	}
	function group(index) { // One separate object, for the hangar and the film.
		const out = new T.Group();
		for (const part of ready[index]) out.add(new T.Mesh(part.shape, part.paint));
		return out;
	}

	// ---- Many at once ----
	const NONE = new T.Color(1, 1, 1);
	class Crowd {
		constructor(scene, shape, paint, sheet) { Object.assign(this, { scene, shape, paint, sheet, count: 0 }); this.grow(8); }
		grow(room) {
			const old = this.mesh, mesh = new T.InstancedMesh(this.shape, this.paint, room);
			mesh.instanceColor = new T.InstancedBufferAttribute(new Float32Array(room * 3).fill(1), 3);
			mesh.frustumCulled = false;
			mesh.instanceMatrix.setUsage(T.DynamicDrawUsage);
			if (this.sheet) {
				mesh.geometry = this.shape.clone();
				this.frames = new T.InstancedBufferAttribute(new Float32Array(room).fill(-1), 1);
				if (old) this.frames.array.set(old.geometry.getAttribute('frame').array);
				mesh.geometry.setAttribute('frame', this.frames);
			}
			if (old) {
				mesh.instanceMatrix.array.set(old.instanceMatrix.array);
				mesh.instanceColor.array.set(old.instanceColor.array);
				this.scene.remove(old);
				old.dispose();
			}
			this.room = room;
			this.mesh = mesh;
			this.scene.add(mesh);
		}
		add(place, tint = NONE, frame = -1) {
			if (this.count === this.room) this.grow(this.room * 2);
			place.toArray(this.mesh.instanceMatrix.array, this.count * 16);
			tint.toArray(this.mesh.instanceColor.array, this.count * 3);
			if (this.sheet) this.frames.array[this.count] = frame;
			this.count++;
		}
		finish() {
			const mesh = this.mesh;
			mesh.count = this.count;
			mesh.visible = this.count > 0;
			if (this.count) {
				mesh.instanceMatrix.needsUpdate = mesh.instanceColor.needsUpdate = true;
				if (this.sheet) this.frames.needsUpdate = true;
			}
			this.count = 0;
		}
	}

	// ---- Picture size, glow and speed ----
	const view = new T.PerspectiveCamera(48, 16 / 9, 5, 20000);
	const composer = new EffectComposer(renderer, new T.WebGLRenderTarget(4, 4, { type: T.HalfFloatType, samples: 0 }));
	const drawPass = new RenderPass(new T.Scene(), view), bloom = new UnrealBloomPass(new T.Vector2(256, 256), 0.5, 0.5, 0.82), output = new OutputPass();
	composer.addPass(drawPass); composer.addPass(bloom); composer.addPass(output);
	const HEIGHTS = [420, 500, 600, 720, 860, 1000];
	let level = 3, highest = 5, slow = 0, quick = 0, wide = 16 / 9;
	function resize() {
		const w = innerWidth, h = innerHeight, tall = Math.min(HEIGHTS[level], h * devicePixelRatio), ratio = tall / h;
		wide = w / h;
		renderer.setPixelRatio(ratio);
		renderer.setSize(w, h);
		composer.setPixelRatio(ratio);
		composer.setSize(w, h);
		// Glow is soft anyway, so half the size is enough.
		bloom.setSize(Math.round(w * ratio / 2), Math.round(h * ratio / 2));
		view.aspect = wide;
		view.updateProjectionMatrix();
	}
	addEventListener('resize', resize);
	resize();

	return {
		renderer, view, additive, mirrors, prepare, group, Crowd, picture, X, ready, S,
		get wide() { return wide; },
		get level() { return level; },
		setSmooth(on) { highest = on ? 2 : 5; if (level > highest || (!on && level < 3)) { level = Math.min(3, highest); resize(); } },
		// Sharper while there is time to spare, softer when pictures come late.
		pace(milliseconds) {
			if (milliseconds > 200) return;
			slow = milliseconds > 21 ? slow + 1 : Math.max(0, slow - 0.5);
			quick = milliseconds < 18.5 ? quick + 1 : 0;
			if (slow > 45 && level > 0) { highest = Math.min(highest, --level + 0); slow = quick = 0; resize(); }
			else if (quick > 420 && level < highest) { level++; quick = slow = 0; resize(); }
		},
		look(inHangar) { // Brightness of lamps and what metal reflects.
			for (const made of metals) made.envMap = inHangar ? mirrors.hangar : mirrors.space;
			for (const [made, base] of glows) made.color.copy(base).multiplyScalar(inHangar ? 0.95 : 2.5);
			for (const made of flames) made.uniforms.k.value = inHangar ? 0.35 : 1;
		},
		reflect(share) { for (const made of metals) made.envMapIntensity = made.userData.mirror * share; },
		draw(scene, glow) {
			drawPass.scene = scene;
			drawPass.camera = view;
			bloom.strength = glow;
			bloom.enabled = glow > 0;
			composer.render();
		},
		async warm(scene) { await renderer.compileAsync(scene, view); },
	};
}

// ---- Places, in the same words as the Unreal code: ahead, across and up, with turns in degrees ----
const E = new T.Euler(), Q = new T.Quaternion(), P = new T.Vector3(), K = new T.Vector3();
export function turn(pitch, yaw, roll, out = Q) { return out.setFromEuler(E.set(pitch * RAD, -yaw * RAD, -roll * RAD, 'YXZ')); }
export function place(out, ahead, across, up, rotation, long = 1, broad = long, tall = long) {
	return out.compose(P.set(across, up, -ahead), rotation, K.set(broad, tall, long));
}
