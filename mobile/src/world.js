// Draws a mission from the rules' description of one moment. Follows VBWorldView.cpp in the Unreal project.
import { T, M, turn, place } from './engine.js';

const STAGES = ['Intro', 'Waves', 'MiniIntro', 'MiniFight', 'BossIntro', 'BossFight', 'BossDefeat', 'Complete', 'Victory', 'Defeat'];
const EVENT = { PlayerShot: 0, Hit: 3, Explosion: 4, PlayerHit: 5, PlayerDestroyed: 7, BossPhase: 10, BossDestroyed: 11, PartDestroyed: 12, Blink: 15, SpecialUsed: 16, Heal: 19, Slam: 20, Roll: 21 };
const KEY = [0xfff4ea, 0xfff4ea, 0xffd8c0, 0xe8e4ff, 0xfff0dc, 0xc8d8ff, 0xf0ecff], RIM = [0, 0x5f7bff, 0xff4a3a, 0x3aa0ff, 0xff9a4a, 0x2fe0a0, 0x8a6bff];
// The sun behind each region: colour, strength, ahead, across, up and size.
const SUNS = [null, [0x8fb0ff, 0.30, 3600, -1520, -1430, 3700], [0xff7a3a, 0.26, 3700, 420, -150, 3000], null, [0xffa850, 0.30, 2500, -650, 60, 2300], [0x3fffb0, 0.26, 2500, 620, 380, 2300], [0xb9a2ff, 0.24, 2300, 0, 40, 2100]];
const SCENERY = { 1: ['Planet'], 2: ['Ridge'], 3: ['Crystal'], 4: ['Gantry', 'Gate', 'Habitat'], 5: ['Spire'], 6: ['Gate'] };
const FOES = ['Scout', 'Fighter', 'Bulwark', 'Drone', 'Interceptor', 'CyberTrooper', 'Sentinel', 'Praetorian'];
const BOSSES = { Varkon: 'Dreadnought', CinderWarden: 'CinderWarden', Drakthul: 'Drakthul', EchoShade: null, Nyxara: 'Nyxara', FoundryColossus: 'FoundryColossus', Kraevon: 'Kraevon', MawHerald: 'MawHerald', Zerath: 'Zerath', HollowCaptain: null, Xerathion: 'Xerathion' };
const SHIPS = ['Vanguard', 'Phantom', 'Nova', 'Eclipse', 'Aetherion'];
const RIDGE = 1920, FIELD = 1000;
const clamp = (v, low, high) => Math.max(low, Math.min(high, v)), rand = (a, b) => a + Math.random() * (b - a);
const C = {};
const tint = (hex, strength = 1) => (C[hex + ':' + strength.toFixed(3)] ||= new T.Color(hex).multiplyScalar(strength));
const scratch = new T.Color();

export function createWorld(engine) {
	const scene = new T.Scene(), { view, Crowd, ready, additive } = engine;
	const key = new T.DirectionalLight(0xffffff, 3), rim = new T.DirectionalLight(0xffffff, 1.1), all = new T.AmbientLight(0x6a6fc0, 0.35);
	key.position.set(-0.55, 0.9, 0.45);
	rim.position.set(0.7, 0.25, -0.6);
	scene.add(key, rim, all);
	const skyPaint = new T.MeshBasicMaterial({ map: engine.X.Sky1 });
	let sky = null, region = 0, ship = 0, special = '', smooth = false;
	let clock = 0, focusX = 0, focusY = -216, placed = false, shake = 0, follow = 9, dying = 0, approach = 0, wasIntro = false;
	let bursts = [];
	const at = new T.Matrix4(), face = new T.Quaternion(), flat = new T.Quaternion().setFromAxisAngle(new T.Vector3(1, 0, 0), -Math.PI / 2), up90 = new T.Quaternion().setFromAxisAngle(new T.Vector3(1, 0, 0), Math.PI / 2);
	const q1 = new T.Quaternion(), q2 = new T.Quaternion(), q3 = new T.Quaternion(), still = new T.Quaternion();

	// ---- Crowds ----
	const crowds = new Map();
	const looks = {
		cloaked: additive.ghost(0x4080ff, 0.5), phased: additive.ghost(0x60e0ff, 1.6), echo: additive.ghost(0xb070ff, 1.5), decoy: additive.ghost(0x7a40d0, 0.65),
		hollow: new T.MeshStandardMaterial({ color: 0x1a0a10, roughness: 0.4, metalness: 0.7, emissive: 0x5a0410, emissiveIntensity: 0.5, envMap: engine.mirrors.space }),
	};
	function crowd(name, make) {
		let found = crowds.get(name);
		if (!found) crowds.set(name, found = make());
		return found;
	}
	// Draws a model at the place in `at`.
	function stamp(name, look, colour) {
		const parts = ready[M[name]];
		if (!parts) return;
		parts.forEach((part, i) => {
			const hull = part.surface === engine.S.Hull || part.surface === engine.S.Alien;
			const own = !look || (look === 'hollow' && !hull);
			crowd(name + i + (own ? '' : look), () => new Crowd(scene, part.shape, own ? part.paint : looks[look])).add(at, colour);
		});
	}
	const square = new T.PlaneGeometry(1, 1), ball = new T.SphereGeometry(0.5, 24, 16);
	const papers = { flare: additive.sprite(engine.X.Flare), fire: additive.sprite(engine.X.Fire), sheet: additive.sheet(), bubble: additive.bubble(), ray: additive.ray() };
	const beams = {
		laser: additive.flame(new T.Color(0x25c8ff), 1.05, 0.9), core: additive.flame(new T.Color(0xbdf6ff), 1, 0.7), orb: additive.flame(new T.Color(0x8a2bff), 1.3, 1.5),
		red: additive.flame(new T.Color(0xff2a48), 0.55, 0.12), redCore: additive.flame(new T.Color(0xffb4be), 0.55, 0.12), siege: additive.flame(new T.Color(0xffa040), 1, 0.25), siegeCore: additive.flame(new T.Color(0xfff0d0), 1, 0.25),
	};
	const solid = { orb: new T.MeshBasicMaterial({ color: new T.Color(1.5, 0.85, 2.2) }), well: new T.MeshBasicMaterial({ color: 0x05010c }) };
	const flare = (colour, ahead, across, up, size) => { place(at, ahead, across, up, face, size); crowd('flare', () => new Crowd(scene, square, papers.flare, true)).add(at, colour); };
	const fire = (frame, ahead, across, up, size) => { place(at, ahead, across, up, face, size); crowd('fire', () => new Crowd(scene, square, papers.fire, true)).add(at, tint(0xffffff, 1.7), frame); };
	const bubble = (ahead, across, up, size, strength = 1, broad = size, tall = size) => { turn(0, clock * 80, 0, q1); place(at, ahead, across, up, q1, size, broad, tall); crowd('bubble', () => new Crowd(scene, ball, papers.bubble)).add(at, scratch.set(0x61cdf3).multiplyScalar(strength)); };
	const orb = (paint, ahead, across, up, size) => { place(at, ahead, across, up, still, size); crowd(paint, () => new Crowd(scene, ball, solid[paint])).add(at); };
	function beam(paint, ahead, across, up, yaw, width, length) { // Ahead, across and up are its bright front end.
		const angle = yaw * Math.PI / 180;
		turn(0, yaw, 0, q1);
		place(at, ahead - Math.cos(angle) * length / 2, across - Math.sin(angle) * length / 2, up, q1, length, width, width);
		crowd('beam' + paint, () => new Crowd(scene, ready[M.Beam][0].shape, beams[paint])).add(at);
	}
	const strip = (colour, ahead, across, up, rotation, broad, long) => { at.compose(new T.Vector3(across, up, -ahead), rotation, new T.Vector3(broad, long, 1)); crowd('sheet', () => new Crowd(scene, square, papers.sheet)).add(at, colour); };
	const lane = (hex, across, half, strength, up) => strip(tint(hex, strength), 0, across, up, flat, half * 2, FIELD);
	function wave(hex, ahead, across, up, rotation, size, strength) {
		place(at, ahead, across, up, rotation, size);
		crowd('wave', () => new Crowd(scene, ready[M.Shock][0].shape, papers.ray)).add(at, scratch.set(hex).multiplyScalar(strength));
	}
	const burst = (kind, ahead, across, up, life, size) => { if (bursts.length < 64) bursts.push({ kind, ahead, across, up, life, all: life, size }); };

	// ---- Events ----
	function read(f) {
		for (const [type, x, y, size] of f.v) {
			const isBoss = f.b && !f.b.wreck && !f.b.in;
			switch (type) {
				case EVENT.PlayerShot: burst('muzzle', y, x - 9, 0, 0.07, 26); burst('muzzle', y, x + 9, 0, 0.07, 26); break;
				case EVENT.Hit:
					burst('hit', y, x, isBoss && y > 150 ? rand(20, 70) : 6, 0.16, 36);
					if (isBoss && y > 150 && Math.random() < 0.12) { burst('fire', y - 10, x, 50, 0.5, rand(70, 120)); burst('bubble', y, x, 40, 0.55, rand(110, 170)); }
					break;
				case EVENT.Explosion: burst('fire', y, x, 0, 0.7, size * 5.2); burst('hit', y, x, 0, 0.2, size * 11); break;
				case EVENT.PlayerHit: shake = Math.max(shake, 0.5); break;
				case EVENT.BossPhase: shake = 0.6; break;
				case EVENT.Slam: shake = Math.max(shake, 0.7); break;
				case EVENT.PartDestroyed: for (let i = 0; i < 4; i++) burst('fire', y - rand(20, 55), x + rand(-25, 25), 40, rand(0.6, 0.9), rand(120, 210)); shake = Math.max(shake, 0.4); break;
				case EVENT.Blink: burst('hit', y, x, 30, 0.4, 350); burst('bubble', y, x, 30, 0.5, size * 3.6); break;
				case EVENT.Roll: burst('muzzle', y, x, 0, 0.25, 260); break;
				case EVENT.Heal: burst('bubble', y, x, 30, 0.6, 260); break;
				case EVENT.SpecialUsed:
					burst('muzzle', y, x, 0, 0.4, 420);
					if (special === 'VoidStorm') { for (let i = 0; i < 5; i++) burst('bubble', y + 80 * i, x, 10, 0.7, 260 + 190 * i); shake = 0.8; }
					break;
				case EVENT.PlayerDestroyed: case EVENT.BossDestroyed: {
					const boss = type === EVENT.BossDestroyed, spread = boss ? Math.min(260, size) : 25;
					for (let i = 0; i < (boss ? 16 : 4); i++) burst('fire', y + rand(-30, 30), x + rand(-spread, spread), rand(0, 70), rand(0.6, boss ? 1.8 : 1.2), rand(120, 320));
					shake = 1;
				}
			}
		}
	}
	function drawBursts(seconds) {
		bursts = bursts.filter(b => (b.life -= seconds) > 0);
		for (const b of bursts) {
			const part = 1 - b.life / b.all, size = b.size * (1 - part * 0.6);
			if (b.kind === 'fire') fire(Math.min(15, Math.floor(part * 16)), b.ahead, b.across, b.up, b.size);
			else if (b.kind === 'bubble') bubble(b.ahead, b.across, b.up, b.size, Math.min(1, b.life * 4));
			else flare(b.kind === 'hit' ? tint(0xffc27a) : tint(0x66dcff), b.ahead, b.across, b.up, size * (b.kind === 'hit' ? 2.2 : 1));
		}
	}

	// ---- The place ----
	const rocks = Array.from({ length: 22 }, (_, i) => { let r = Math.sin(i * 91.7 + 3) * 43758.5; const next = () => (r = Math.abs(Math.sin(r) * 43758.5)) % 1; return { x: next() * 2600 - 1300, y: -160 - next() * 420 + (i % 4 ? 0 : 260), v: 0.8 + next() * 0.5, z: next() * 2600, k: 0.5 + next() * next() * 5 }; });
	const side = i => i % 2 ? 1 : -1;
	function drift(name, across, up, start, speed, size, pitch, yaw, roll = 0) {
		const past = (start - clock * speed) % 3640;
		turn(pitch, yaw, roll, q1);
		place(at, (past < 0 ? past + 3640 : past) - 500, across, up, q1, size);
		stamp(name);
	}
	function background(dark) {
		sky.position.copy(view.position);
		skyPaint.color.setScalar(1 - dark);
		rocks.forEach((r, i) => {
			if (region === 2 && r.y < -160) return; // The canyon is in the way.
			const spin = clock * r.v * 24;
			turn(spin, r.z, spin * 0.7, q1);
			place(at, 2100 - (r.z + clock * 70 * r.v) % 2600, r.x, r.y, q1, r.k);
			stamp('Asteroid');
		});
		const sun = SUNS[region];
		if (sun) {
			const [hex, strength, ahead, across, up, size] = sun, keep = region === 2 ? 0 : 0.9, x = view.position.x * keep + across, y = view.position.y + up, z = -view.position.z + ahead;
			for (let i = 0; i < (smooth ? 1 : 2); i++) {
				q2.copy(face).multiply(up90).multiply(q3.setFromAxisAngle(new T.Vector3(0, 1, 0), clock * (i ? -0.021 : 0.03)));
				place(at, z - 4 * i, x, y, q2, size * (i ? 0.8 : 1));
				crowd('sun', () => new Crowd(scene, ready[M.Rays][0].shape, papers.ray)).add(at, scratch.set(hex).multiplyScalar(strength * (i ? 0.7 : 1) * (1 - dark)));
			}
			flare(tint(hex, strength * 3 * (1 - dark)), z, x, y, size * 0.55);
		}
		switch (region) {
			case 1: turn(70, -126, 0, q1); place(at, -view.position.z + 2750, view.position.x * 0.7 - 1750, -2150, q1, 125); stamp('Planet'); break;
			case 2: { const tiles = smooth ? 3 : 4; for (let i = 0; i < tiles; i++) { const past = (i * RIDGE - clock * 110) % (RIDGE * tiles); place(at, (past < 0 ? past + RIDGE * tiles : past) - 1500, 0, -620, still); stamp('Ridge'); } break; }
			case 3: for (let i = 0; i < 14; i++) drift('Crystal', side(i) * (420 + i % 5 * 190), -200 - i % 4 * 90, i * 260, 50, 1.4 + i % 4 * 1.3, i * 40 + clock * 6, i * 70); break;
			case 4:
				for (let i = 0; i < 7; i++) drift('Gantry', side(i) * (760 + i % 3 * 260), -330 - i % 3 * 150, i * 520, 60, 1.5, 0, 90 + side(i) * 7);
				for (let i = 0; i < 5; i++) drift('Habitat', side(i) * (620 + i % 3 * 190), -380 - i % 2 * 60, i * 728 + 200, 60, 1.15 + i % 3 * 0.25, 0, side(i) * -18);
				for (let i = 0; i < 3; i++) drift('Gate', (i - 1) * 1500, -800, 900 + i * 1300, 25, 1.6, -68, i * 17);
				break;
			case 5: for (let i = 0; i < 9; i++) drift('Spire', side(i) * (720 + i % 4 * 230), -350 - i % 3 * 90, i * 420, 55, 0.9 + i % 3 * 0.4, 0, i * 57); break;
			case 6: for (let i = 0; i < 5; i++) drift('Gate', side(i) * (900 + i * 260), -420 + i * 110, 600 + i * 760, 22, 1.3 + i * 0.25, -77, i * 23);
		}
	}

	// ---- Ships ----
	function player(f) {
		if (STAGES[f.st] === 'Defeat') return;
		const [x, y, vx] = f.p, bank = clamp(vx / 270, -1.4, 1.4), rolled = f.rl > 0 ? clamp(1 - f.rl / 0.45, 0, 1) : 0, spin = 360 * f.rs * rolled * rolled * (3 - 2 * rolled);
		turn(0, bank * 7, 0, q1).multiply(turn(0, 0, bank * 34 * (1 - rolled) + spin, q2));
		place(at, y, x, 0, q1);
		stamp(SHIPS[ship], f.q === 2 ? 'phased' : f.q === 1 ? 'cloaked' : undefined);
		const push = f.rl > 0 ? Math.sin(Math.PI * rolled) : f.q === 2 || f.fx[0] > 0 ? 0.8 : 0;
		if (push > 0.05) wave(0x7fe6ff, y + 38, x, 0, turn(0, f.rl > 0 ? f.rs * 28 : 0, 0, q1), 50, 0.38 * push);
		if (f.sa > 0 || f.fx[1] > 0) bubble(y, x, 0, 140);
		if (f.q === 3) { beam('siege', y + FIELD + 30, x, 0, 0, 46, FIELD); beam('siegeCore', y + FIELD + 30, x, 0, 0, 19, FIELD); }
	}
	function foes(f) {
		for (const [type, x, y, base, shielded, what, mx, my] of f.e) {
			const up = Math.max(0, y - 250) * 0.5;
			turn(0, 180, Math.sin(clock * 2.2 + base) * 12, q1);
			place(at, y, x, up, q1, 1.15);
			stamp(FOES[type]);
			if (shielded) bubble(y - 16, x, up, 34, 1, 84, 62);
			if (what === 3) flare(tint(0x52ffc2), y, x, up, 90);
			if (what === 1) { const dx = mx - x, dy = my - y, long = Math.hypot(dx, dy) * 1.6; strip(tint(0xff3040, 0.5), y + dy * 0.8, x + dx * 0.8, 2, q2.setFromEuler(new T.Euler(-Math.PI / 2, 0, -Math.atan2(dx, dy))), 4, long); }
			if (what === 2) { const speed = Math.hypot(mx, my) || 1; wave(0xff5a40, y + my / speed * 26, x + mx / speed * 26, up, turn(0, Math.atan2(mx, my) * 180 / Math.PI, 0, q1), 32, 0.4); }
		}
	}
	function commander(f, seconds) {
		const b = f.b;
		dying = b?.wreck ? dying + seconds : 0;
		const intro = !!b?.in;
		approach = intro && !wasIntro ? 1 : approach * Math.exp(-1.5 * seconds);
		wasIntro = intro;
		if (!b) return;
		const fall = Math.min(dying, 6), up = 34 + Math.sin(clock) * 5 - fall * 28 + 260 * approach, ahead = b.y + 900 * approach, x = b.x, name = b.n;
		const facing = turn(fall * -3, 180, fall * 9, q1);
		if (name === 'Varkon' || name === 'Zerath') { turn(fall * -3, -90, -17 - fall * 7, q1); place(at, ahead + 30, x, up, q1); stamp(BOSSES[name]); }
		else if (name === 'EchoShade') {
			place(at, ahead, x, up, facing, 1.15); stamp(SHIPS[ship], 'echo');
			if (!b.wreck) for (const off of b.dc) { place(at, ahead, x + off, up, facing, 1.15); stamp(SHIPS[ship], 'decoy'); }
		}
		else if (name === 'HollowCaptain') { place(at, ahead, x, up, facing, 1.35); stamp(SHIPS[ship], 'hollow'); }
		else if (name === 'Kraevon' && b.ph === 2) { place(at, ahead, x, up, facing, 4.2); stamp('CyberTrooper'); }
		else {
			place(at, ahead, x, up, name === 'CinderWarden' ? turn(0, clock * 52, 0, q1) : facing, name === 'CinderWarden' ? 0.95 : name === 'Xerathion' ? 1.15 : 1);
			stamp(BOSSES[name]);
			if (name === 'Nyxara') for (let i = 0; i < 7; i++) { const a = clock * 1.1 + i * Math.PI * 2 / 7; place(at, ahead + Math.sin(a) * 70, x + Math.cos(a) * 98, up + Math.sin(a * 2) * 16, turn(0, a * 57.3, 0, q2), 0.8); stamp('Crystal'); }
		}
		if (b.wreck) return;
		const guns = name === 'Kraevon';
		for (const part of b.pt) { place(at, ahead - (guns ? 40 : 52), x + part, up + (guns ? 54 : 26), turn(guns ? 0 : -28, 180, 0, q2)); stamp(guns ? 'Turret' : 'ArmourPlate'); }
		if (b.dv === 1) lane(0xff4030, b.dx, b.dw, 0.22, -4);
		if (b.pl) for (let i = 0; i < 5; i++) { const part = (clock * 1.4 + i * 0.2) % 1; strip(tint(0x52ffc2, 0.4), ahead - 60 - (1 - part) * 380, x, up - 20, flat, 120 + (1 - part) * 360, 8); }
	}

	// ---- Things in the field ----
	function things(f) {
		for (const [kind, x, y, radius, active, warn, id] of f.t) {
			const tumble = () => turn(clock * 45 + id * 50, clock * 28 + id * 70, 0, q1);
			switch (kind) {
				case 0: place(at, y, x, 0, tumble(), radius / 9.5); stamp('Asteroid'); break;
				case 1: place(at, y, x, 0, tumble(), 1.3); stamp('Wreck'); break;
				case 2: place(at, y, x, 0, turn(0, clock * 23 + id * 40, 0, q1), 1.2); stamp('Pod'); break;
				case 3: case 4:
					if (!active) { const hex = kind === 3 ? 0xff3a50 : 0xffa030; lane(hex, x - radius, 1.3, 1, 1); lane(hex, x + radius, 1.3, 1, 1); lane(hex, x, radius, 0.08 + 0.2 * warn, 0); }
					else if (kind === 3) { beam('red', FIELD / 2 + 40, x, 0, 0, radius * 2.6, FIELD); beam('redCore', FIELD / 2 + 40, x, 0, 0, radius * 1.1, FIELD); }
					else { place(at, 0, x, 0, still, 1.25, radius / 52, 1); stamp('Crusher'); }
					break;
				case 5: orb('well', y, x, 0, radius * 1.6 * warn); bubble(y, x, 0, radius * 3.4 * warn, 1.6); break;
				case 6: bubble(y, x, 20, 40 + radius * 2.8 * warn);
			}
		}
		if (f.ed < 636) for (const s of [-1, 1]) { strip(tint(0x9a6bff, 0.35), 0, s * f.ed, 40, q2.setFromEuler(new T.Euler(0, Math.PI / 2, 0)), FIELD, 150); lane(0xc9b6ff, s * f.ed, 2.5, 0.9, 1); }
	}
	function shots(f) {
		for (const [kind, x, y, vx, vy, homing] of f.s) {
			const yaw = Math.atan2(vx, vy) * 180 / Math.PI;
			if (kind === 0) for (const s of [-9, 9]) { beam('laser', y + 30, x + s, 0, yaw, 6.5, 80); beam('core', y + 30, x + s, 0, yaw, 2.8, 62); }
			else if (kind === 1) { place(at, y, x, 0, turn(0, yaw, 0, q1)); stamp('Missile'); }
			else { if (homing) flare(tint(0xff70e0), y, x, 0, 85); beam('orb', y, x, 0, yaw, 13, 95); flare(tint(0xb765ff), y, x, 0, 38); orb('orb', y, x, 0, 9.2); }
		}
		for (const [, x, y] of f.k) { flare(tint(0x5dff8a), y, x, 0, 80); bubble(y, x, 0, 30); }
	}

	function camera(f, seconds) {
		let x = f.p[0];
		if (f.b?.in) { x *= 0.3; follow = 2.5; }
		follow = Math.min(9, follow + 6 * seconds);
		const blend = placed ? 1 - Math.exp(-follow * seconds) : 1;
		focusX += (x - focusX) * blend; focusY += (f.p[1] - focusY) * blend; placed = true;
		shake = Math.max(0, shake - seconds * 1.8);
		const strength = shake * shake * 8;
		view.position.set(focusX * 0.92 + Math.sin(clock * 71) * strength, 300 + Math.sin(clock * 53) * strength, -(-216 - 330 + (focusY + 216) * 0.55));
		view.rotation.set(-27 * Math.PI / 180, 0, 0);
		if (view.fov !== 48 || view.far !== 20000) { view.fov = 48; view.near = 5; view.far = 20000; view.updateProjectionMatrix(); }
		// Very wide or square screens still show the whole width that matters.
		face.copy(view.quaternion);
	}

	return {
		scene,
		async enter(number, shipIndex, shipSpecial, boss, mini) {
			region = number; ship = shipIndex; special = shipSpecial; bursts = []; shake = 0; placed = false; approach = 0; wasIntro = false; dying = 0;
			const names = ['Asteroid', 'Beam', 'Rays', 'Shock', 'Missile', 'Sky', SHIPS[ship], ...FOES, 'Wreck', 'Pod', 'Crusher', ...SCENERY[number], BOSSES[boss], BOSSES[mini], ...(boss === 'Kraevon' ? ['Turret'] : []), ...(boss === 'Drakthul' ? ['ArmourPlate'] : []), ...(boss === 'Nyxara' ? ['Crystal'] : [])];
			await engine.prepare([...new Set(names.filter(Boolean))].map(n => M[n]));
			if (!sky) { sky = new T.Mesh(ready[M.Sky][0].shape, skyPaint); sky.scale.setScalar(900); sky.rotation.y = 2.2; scene.add(sky); }
			skyPaint.map = await engine.picture('Sky' + number);
			key.color.set(KEY[number]); rim.color.set(RIM[number]);
			for (const c of crowds.values()) { scene.remove(c.mesh); c.mesh.dispose(); }
			crowds.clear();
		},
		setSmooth(on) { smooth = on; },
		draw(f, seconds) {
			clock += seconds;
			const dark = 0.93 * f.bk;
			key.intensity = 3 * (1 - dark); rim.intensity = 1.1 * (1 - dark); all.intensity = 0.35 * (1 - dark);
			camera(f, seconds);
			read(f);
			background(dark);
			player(f); foes(f); commander(f, seconds); things(f); shots(f);
			drawBursts(seconds);
			for (const c of crowds.values()) c.finish();
			engine.draw(scene, 0.5);
		},
	};
}
