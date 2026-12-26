// The hangar and the opening film.
import { T, M, turn } from './engine.js';

const SHIPS = ['Vanguard', 'Phantom', 'Nova', 'Eclipse', 'Aetherion'];

export async function createHangar(engine) {
	const scene = new T.Scene(), { view } = engine;
	await engine.prepare([M.Sky, M.Planet, M.Hangar, ...SHIPS.map(n => M[n])]);
	const sky = new T.Mesh(engine.ready[M.Sky][0].shape, new T.MeshBasicMaterial({ map: engine.X.Sky1 })), home = engine.group(M.Planet), bay = engine.group(M.Hangar), ships = SHIPS.map(n => engine.group(M[n]));
	sky.scale.setScalar(900); sky.rotation.y = 2.4;
	home.scale.setScalar(150); home.position.set(330, -1130, -2600); home.rotation.set(0.5, 2.2, 0);
	bay.traverse(o => { if (o.isMesh && o.material.isMeshStandardMaterial) o.receiveShadow = true; });
	for (const ship of ships) { ship.scale.setScalar(1.5); ship.visible = false; ship.traverse(o => { if (o.isMesh && o.material.isMeshStandardMaterial) o.castShadow = o.receiveShadow = true; }); }
	scene.add(sky, home, bay, ...ships);
	const lamp = (hex, strength, from, to, shadow) => {
		const light = new T.SpotLight(hex, strength, 0, 0.8, 0.7, 0);
		light.position.set(...from); light.target.position.set(...to);
		if (shadow) { light.castShadow = true; light.shadow.mapSize.set(1024, 1024); light.shadow.bias = -0.0008; light.shadow.camera.near = 20; light.shadow.camera.far = 900; }
		scene.add(light, light.target);
	};
	lamp(0xf4f8ff, 2.3, [-120, 200, 120], [0, 0, 0], true); lamp(0x6fc4ff, 0.9, [160, 120, -250], [0, 0, 0]); lamp(0xffa65a, 0.75, [270, 70, 170], [0, 0, 0]); lamp(0xffb070, 0.8, [-300, 60, 60], [-372, 60, 0]);
	scene.add(new T.HemisphereLight(0x8fb0d0, 0x1a222e, 0.45));
	let clock = 0;
	return {
		scene,
		draw(index, seconds) {
			clock += seconds;
			engine.sun();
			ships.forEach((ship, i) => { ship.visible = i === index; });
			const ship = ships[index];
			ship.position.y = 2 + Math.sin(clock * 1.1) * 1.6;
			turn(Math.sin(clock * 0.7) * 0.8, -146 + clock * 7, 0, ship.quaternion);
			if (view.fov !== 52) { view.fov = 52; view.near = 1; view.far = 20000; view.updateProjectionMatrix(); }
			view.position.set(-20, 52, 255);
			view.lookAt(-20, 16, 0);
			engine.draw(scene, 0.2);
		},
	};
}

export async function createFilm(engine, rules) {
	const scene = new T.Scene(), { view } = engine;
	await engine.prepare([M.Sky, M.Vanguard, M.Planet, M.PlanetRed, M.PlanetTeal, M.Boulder, M.Dreadnought, M.Gate, M.Shock]);
	const stars = new T.MeshBasicMaterial({ map: engine.X.Sky1 }), sky = new T.Mesh(engine.ready[M.Sky][0].shape, stars), sun = new T.DirectionalLight(0xffffff, 3), fill = new T.AmbientLight(0x8aa0ff, 0);
	sky.scale.setScalar(20000); sky.rotation.y = 2.2;
	scene.add(sky, sun, sun.target, fill);
	const objects = {}, get = index => { if (!objects[index]) scene.add(objects[index] = engine.group(index)); return objects[index]; };
	for (const index of [M.Vanguard, M.Planet, M.PlanetRed, M.PlanetTeal, M.Boulder, M.Dreadnought, M.Gate]) get(index).visible = false;
	const push = new T.InstancedMesh(engine.ready[M.Shock][0].shape, engine.additive.ray(), 1);
	push.instanceColor = new T.InstancedBufferAttribute(new Float32Array(3), 3);
	push.frustumCulled = false;
	const holder = new T.Group();
	holder.add(push);
	scene.add(holder);
	const red = new T.SpriteMaterial({ map: engine.X.Flare, color: new T.Color(4, 0.16, 0.2), blending: T.AdditiveBlending, depthWrite: false, transparent: true });
	const lamps = Array.from({ length: 6 }, () => { const one = new T.Sprite(red); one.visible = false; scene.add(one); return one; });
	const times = rules.filmTimes(), blue = new T.Color(0x7fe6ff);
	return {
		scene, times,
		draw(time) {
			const f = rules.film(time);
			engine.sun();
			if (view.fov !== times.fov) { view.fov = times.fov; view.near = 10; view.far = 400000; view.updateProjectionMatrix(); }
			view.position.set(0, 0, 0); view.rotation.set(0, 0, 0);
			stars.color.setScalar(f.st);
			sun.position.set(-f.sun[1], -f.sun[2], f.sun[0]).multiplyScalar(1000);
			sun.color.setRGB(...f.sc); sun.intensity = 3.45 * f.sl; fill.intensity = 1.2 * f.fl;
			engine.reflect(1.8 * f.fl);
			for (const index in objects) objects[index].visible = false;
			for (const [index, ahead, across, up, yaw, pitch, roll, size] of f.m) {
				const o = get(index);
				o.visible = true; o.position.set(across, up, -ahead); o.scale.setScalar(size);
				turn(pitch, yaw, roll, o.quaternion);
			}
			holder.visible = f.wv > 0;
			if (f.wv > 0) {
				const o = objects[f.m[0][0]];
				holder.quaternion.copy(o.quaternion); holder.scale.setScalar(60);
				holder.position.set(0, 0, -44).applyQuaternion(o.quaternion).add(o.position);
				blue.clone().multiplyScalar(f.wv).toArray(push.instanceColor.array); push.instanceColor.needsUpdate = true;
				push.setMatrixAt(0, new T.Matrix4());
			}
			lamps.forEach((one, i) => { const l = f.l[i]; one.visible = !!l; if (l) { one.position.set(l[1], l[2], -l[0]); one.scale.setScalar(l[3] * 2); } });
			engine.draw(scene, 0.3);
			return f;
		},
		leave() { engine.reflect(1); },
	};
}
