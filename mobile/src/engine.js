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
// Smooth edges read a little outside a shape, where these values leave 0 to 1 and pow() would give no number at all.
const SAFE = 'float look=clamp(facing,0.,1.);';
const FACING = 'facing = abs(dot(normalize(mat3(viewMatrix) * mat3(Where) * normal), normalize(-seen.xyz)));';

const colour = hex => new T.Color(hex);

// The last step in Ultra: brightness and colours as in the normal picture, seen through a camera lens.
function lensPass() {
	const pass = new OutputPass(), paint = pass.material, plain = 'gl_FragColor = texture2D( tDiffuse, vUv );';
	if (!paint.fragmentShader.includes(plain)) throw new Error('The lens does not fit this version of three.js');
	Object.assign(paint.uniforms, { sun: { value: new T.Vector2() }, flare: { value: new T.Color(0, 0, 0) }, wide: { value: 16 / 9 }, time: { value: 0 } });
	paint.fragmentShader = paint.fragmentShader.replace('void main() {', `uniform vec2 sun;uniform vec3 flare;uniform float wide,time;
float disc(vec2 at,float size){float d=length((vUv-at)*vec2(wide,1.));return smoothstep(size,size*.82,d)*(.35+.65*smoothstep(size*.35,size,d));}
void main() {`).replace(plain, `vec2 out2 = vUv - .5; float far = dot(out2, out2);
// Colours part a little towards the corners.
vec2 split = out2 * far * .006;
gl_FragColor = vec4(texture2D(tDiffuse, vUv - split).r, texture2D(tDiffuse, vUv).g, texture2D(tDiffuse, vUv + split).b, 1.);
if (flare.r + flare.g + flare.b > 0.) {
	// The flare fades when something stands in front of the sun.
	float seen = smoothstep(.25, 1.2, dot(texture2D(tDiffuse, sun).rgb, vec3(.333)));
	vec2 off = (vUv - sun) * vec2(wide, 1.), axis = vec2(.5) - sun;
	float streak = exp(-abs(off.y) * 170.) * exp(-abs(off.x) * 2.6);
	float ghosts = disc(sun + axis * 1.35, .035) * .5 + disc(sun + axis * 1.7, .085) * .28 + disc(sun + axis * 2.25, .05) * .4;
	gl_FragColor.rgb += flare * seen * (streak * .9 + ghosts * .16);
}
gl_FragColor.rgb *= 1. - far * .55;`);
	// A trace of grain hides the bands in dark skies.
	const end = paint.fragmentShader.lastIndexOf('}');
	paint.fragmentShader = paint.fragmentShader.slice(0, end) + 'gl_FragColor.rgb += (fract(sin(dot(gl_FragCoord.xy + time * 61., vec2(12.9898, 78.233))) * 43758.5453) - .5) * .014;\n}';
	return pass;
}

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
			fragmentShader: 'varying vec2 vUv;varying float facing;varying vec3 tint;uniform vec3 c;uniform float k,f;void main(){float look=clamp(facing,0.,1.),along=clamp(1.-vUv.y,0.,1.);float a=pow(along,f)*pow(look,1.8);gl_FragColor=vec4((c*2.2+vec3(pow(look,6.)*pow(along,3.)*1.6))*a*k*tint,1.);}',
		}),
		ghost: (hex, strength) => light({
			uniforms: { c: { value: colour(hex) }, k: { value: strength } },
			vertexShader: `varying float facing;varying vec3 tint;void main(){${PLACE}${FACING}}`,
			fragmentShader: `varying float facing;varying vec3 tint;uniform vec3 c;uniform float k;void main(){${SAFE}gl_FragColor=vec4(c*(.12+pow(1.-look,1.6)*1.5)*k,1.);}`,
		}),
		ray: () => light({
			side: T.DoubleSide,
			vertexShader: `varying vec2 vUv;varying vec3 tint;void main(){vUv=uv;${PLACE}}`,
			fragmentShader: 'varying vec2 vUv;varying vec3 tint;void main(){float e=sin(vUv.x*3.14159);gl_FragColor=vec4(tint*e*e*pow(clamp(1.-vUv.y,0.,1.),1.6)*smoothstep(0.,.14,vUv.y),1.);}',
		}),
		bubble: () => light({
			uniforms: { t: { value: X.Energy } },
			vertexShader: `varying vec2 vUv;varying float facing;varying vec3 tint;void main(){vUv=uv;${PLACE}${FACING}}`,
			fragmentShader: `varying vec2 vUv;varying float facing;varying vec3 tint;uniform sampler2D t;void main(){${SAFE}float r=pow(1.-look,2.5);float e=texture2D(t,vUv*vec2(3.,1.5)).r;gl_FragColor=vec4(tint*(r*1.5+e*(.25+r)*.9),1.);}`,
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
			shader.fragmentShader = shader.fragmentShader.replace('#include <opaque_fragment>', `float rim=pow(max(0.,1.-abs(dot(normalize(vNormal),normalize(vViewPosition)))),2.6);outgoingLight+=${air}*rim*1.6*min(1.,dot(reflectedLight.directDiffuse,vec3(4.))+.08);\n#include <opaque_fragment>`);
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
		constructor(scene, shape, paint, sheet, casts) { Object.assign(this, { scene, shape, paint, sheet, casts, count: 0 }); this.grow(8); }
		grow(room) {
			const old = this.mesh, mesh = new T.InstancedMesh(this.shape, this.paint, room);
			mesh.instanceColor = new T.InstancedBufferAttribute(new Float32Array(room * 3).fill(1), 3);
			mesh.frustumCulled = false;
			mesh.castShadow = !!this.casts;
			mesh.receiveShadow = !!this.paint.isMeshStandardMaterial;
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
	const drawPass = new RenderPass(new T.Scene(), view), bloom = new UnrealBloomPass(new T.Vector2(256, 256), 0.5, 0.5, 0.82), output = new OutputPass(), lens = lensPass();
	composer.addPass(drawPass); composer.addPass(bloom); composer.addPass(output); composer.addPass(lens);
	lens.enabled = false;
	// One dot that is far too bright would light up half the screen.
	const bright = bloom.materialHighPassFilter;
	if (!bright.fragmentShader.includes('65504.0')) throw new Error('The glow does not fit this version of three.js');
	bright.fragmentShader = bright.fragmentShader.replace('65504.0', '24.0');
	output.needsSwap = lens.needsSwap = false; // Otherwise the two targets change places after every picture.
	const HEIGHTS = [420, 500, 600, 720, 860, 1000, 1200, 1440], TOP = { smooth: 2, normal: 5, ultra: 7 };
	let quality = 'normal', level = 3, highest = 5, slow = 0, quick = 0, wide = 16 / 9, average = 16.7;
	const native = () => innerHeight * devicePixelRatio;
	function edges(samples) { // Smooth edges: the chip looks at every dot this many times. The scene is drawn into the second target.
		const target = composer.renderTarget2;
		if (target.samples === samples) return;
		target.samples = samples;
		target.dispose();
	}
	function resize() {
		const w = innerWidth, h = innerHeight, tall = Math.min(HEIGHTS[level], native()), ratio = tall / h;
		wide = w / h;
		renderer.setPixelRatio(ratio);
		renderer.setSize(w, h);
		composer.setPixelRatio(ratio);
		composer.setSize(w, h);
		// Glow is soft anyway, so half the size is enough.
		bloom.setSize(Math.round(w * ratio / 2), Math.round(h * ratio / 2));
		lens.material.uniforms.wide.value = wide;
		view.aspect = wide;
		view.updateProjectionMatrix();
	}
	addEventListener('resize', resize);
	resize();

	return {
		renderer, view, additive, mirrors, prepare, group, Crowd, picture, X, ready, S,
		get wide() { return wide; },
		get level() { return level; },
		get ultra() { return quality === 'ultra'; },
		get edges() { return composer.renderTarget2.samples > 0; },
		// What is being drawn right now, for the settings and pause screens.
		get report() { return `${quality.toUpperCase()}, ${Math.round(Math.min(HEIGHTS[level], native()))} LINES, ${Math.round(1000 / average)} FPS`; },
		setQuality(name) {
			if (name === quality) return;
			quality = name;
			console.info('ready: ' + name);
			highest = TOP[name];
			level = Math.min(3, highest);
			if (name === 'ultra') while (level < highest && HEIGHTS[level] < native()) level++; // Full sharpness from the start.
			slow = quick = 0;
			edges(name === 'ultra' ? 4 : 0);
			lens.enabled = name === 'ultra';
			output.enabled = !lens.enabled;
			bloom.radius = name === 'ultra' ? 0.65 : 0.5;
			resize();
		},
		// Where the sun stands, for the lens flare. No colour means no flare.
		sun(at, tint) {
			const u = lens.material.uniforms;
			u.flare.value.setScalar(0);
			if (!tint || !lens.enabled) return;
			P.copy(at).project(view);
			if (P.z > 1 || Math.abs(P.x) > 1.05 || Math.abs(P.y) > 1.05) return;
			u.sun.value.set(P.x / 2 + 0.5, P.y / 2 + 0.5);
			u.flare.value.copy(tint);
		},
		// Sharper while there is time to spare, softer when pictures come late.
		pace(milliseconds) {
			if (milliseconds > 200) return;
			average += (milliseconds - average) * 0.03;
			slow = milliseconds > 21 ? slow + 1 : Math.max(0, slow - 0.5);
			quick = milliseconds < 18.5 ? quick + 1 : 0;
			if (slow > 45 && quality === 'ultra' && level <= 3 && composer.renderTarget2.samples) { edges(0); slow = quick = 0; }
			else if (slow > 45 && level > 0) { highest = Math.min(highest, --level); slow = quick = 0; resize(); }
			else if (quick > 420 && level < highest && HEIGHTS[level] < native()) { level++; quick = slow = 0; resize(); }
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
			lens.material.uniforms.time.value = (lens.material.uniforms.time.value + 0.37) % 10;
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
