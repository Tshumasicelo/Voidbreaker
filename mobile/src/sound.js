// Effects, engine and music. Follows VBSounds.cpp.
const HEARD = { 0: ['Laser', 0.5, 0.08], 1: ['Missile', 0.8, 0.05], 2: ['EnemyShot', 0.55, 0.09], 3: ['Hit', 0.5, 0.07], 4: ['Explosion', 0.7, 0.08], 5: ['PlayerHit', 1, 0.05], 6: ['ShieldHit', 0.6, 0.08], 7: ['BigExplosion', 1, 0.05], 8: ['Pickup', 0.8, 0.05],
	10: ['BossSting', 0.7, 0.05], 11: ['BigExplosion', 1, 0.05], 12: ['Explosion', 1, 0], 13: ['Warning', 0.8, 0.4], 14: ['Beam', 0.9, 0.2], 15: ['Blink', 0.8, 0.2], 16: ['Special', 1, 0.05], 17: ['ShieldUp', 1, 0.05], 18: ['Dash', 0.6, 0.1], 19: ['Pickup', 0.8, 0.05], 20: ['Slam', 0.9, 0.2], 21: ['Dash', 0.9, 0.05] };

export function createSound() {
	const ears = new (globalThis.AudioContext || globalThis.webkitAudioContext)({ latencyHint: 'interactive' });
	const out = ears.createDynamicsCompressor(), effects = ears.createGain(), music = ears.createGain();
	out.threshold.value = -8; out.ratio.value = 6;
	effects.connect(out); music.connect(out); out.connect(ears.destination);
	const kept = {}, last = {}, hums = {};
	let track = null, wanted = null, stage = -1, playing = 0;
	const load = name => kept[name] ||= fetch(`Audio/${name}.ogg`).then(r => { if (!r.ok) throw new Error('no sound ' + name); return r.arrayBuffer(); }).then(b => ears.decodeAudioData(b)).catch(error => { console.warn(error); return null; });
	const wake = () => { if (ears.state !== 'running') ears.resume(); };
	addEventListener('pointerdown', wake, { passive: true });

	async function play(name, volume = 1, gap = 0.05) {
		const now = ears.currentTime;
		if (effects.gain.value === 0 || ears.state !== 'running' || now - (last[name] ?? -9) < gap || playing > 28) return;
		last[name] = now;
		const sound = await load(name);
		if (!sound) return;
		const source = ears.createBufferSource(), level = ears.createGain();
		source.buffer = sound; source.playbackRate.value = 0.96 + Math.random() * 0.08; level.gain.value = volume;
		source.connect(level).connect(effects);
		playing++;
		source.onended = () => { playing--; level.disconnect(); };
		source.start();
	}
	async function song(name) {
		if (name === wanted) return;
		wanted = name;
		const old = track, now = ears.currentTime;
		track = null;
		if (old) { old.level.gain.cancelScheduledValues(now); old.level.gain.setValueAtTime(old.level.gain.value, now); old.level.gain.linearRampToValueAtTime(0, now + 0.8); old.source.stop(now + 0.9); }
		if (!name) return;
		const sound = await load('Music_' + name);
		for (const key in kept) if (key.startsWith('Music_') && key !== 'Music_' + wanted && key !== 'Music_Hangar') delete kept[key]; // Long tracks take a lot of memory.
		if (!sound || wanted !== name) return;
		const source = ears.createBufferSource(), level = ears.createGain();
		source.buffer = sound; source.loop = true;
		level.gain.setValueAtTime(0, ears.currentTime); level.gain.linearRampToValueAtTime(1, ears.currentTime + (name === 'Opening' ? 0.3 : 1));
		source.connect(level).connect(music);
		source.start();
		track = { source, level };
	}
	async function hum(name, volume, pitch = 1) {
		let one = hums[name];
		if (!one) {
			if (volume <= 0) return;
			one = hums[name] = { level: ears.createGain() };
			one.level.gain.value = 0; one.level.connect(effects);
			const sound = await load('Loop_' + name);
			if (!sound) return;
			one.source = ears.createBufferSource(); one.source.buffer = sound; one.source.loop = true;
			one.source.connect(one.level); one.source.start();
		}
		if (!one.source) return;
		one.level.gain.setTargetAtTime(volume, ears.currentTime, 0.12);
		one.source.playbackRate.setTargetAtTime(pitch, ears.currentTime, 0.12);
	}
	return {
		ears, play, song, hum, load,
		set(sounds, withMusic) { effects.gain.value = sounds ? 1 : 0; music.gain.value = withMusic ? 0.45 : 0; },
		sleep() { ears.suspend(); }, wake,
		ready: () => ears.state === 'running',
		// Everything that can be heard in a mission.
		follow(f, number, paused) {
			const names = ['Intro', 'Waves', 'MiniIntro', 'MiniFight', 'BossIntro', 'BossFight', 'BossDefeat', 'Complete', 'Victory', 'Defeat'], now = names[f.st];
			if (f.st !== stage) {
				stage = f.st;
				if (now === 'MiniIntro' || now === 'BossIntro') play('BossSting');
				if (now === 'Victory') play('Won');
				if (now === 'Defeat') play('Lost');
			}
			const boss = ['BossIntro', 'BossFight', 'MiniFight'].includes(now), done = now === 'Complete' || now === 'Victory' || now === 'Defeat', talking = !!(f.l && f.l[0]);
			song(done ? 'Hangar' : boss ? (number === 6 && now !== 'MiniFight' ? 'FinalBoss' : 'Boss') : 'Region' + number);
			const speed = Math.min(1.6, Math.hypot(f.p[2], f.p[3]) / 300);
			hum('Engine', paused || done ? 0 : talking ? 0.18 : 0.30 + 0.30 * speed, 0.88 + 0.30 * speed + (f.rl > 0 ? 0.25 : 0));
			hum('Cabin', 0);
			for (const [type] of f.v) if (HEARD[type]) play(...HEARD[type]);
		},
		restart() { stage = -1; },
	};
}
