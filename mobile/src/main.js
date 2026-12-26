// VOID BREAKER on the phone: starts everything and moves between the film, the hangar and the missions.
import { createEngine, M } from './engine.js';
import { createWorld } from './world.js';
import { createHangar, createFilm } from './rooms.js';
import { createRules } from './rules.js';
import { createSound } from './sound.js';
import { createHud, icon } from './hud.js';
import { createMenu } from './menu.js';

const VERSION = globalThis.VERSION || 'dev', $ = id => document.getElementById(id);
const ui = $('ui'), bar = $('bar').firstElementChild, note = $('note');
let scale = 1;
function layout() {
	// 720 high, and never narrower than 1280.
	scale = Math.min(innerHeight / 720, innerWidth / 1280);
	ui.style.width = innerWidth / scale + 'px'; ui.style.height = innerHeight / scale + 'px'; ui.style.transform = `scale(${scale})`;
}
addEventListener('resize', layout);
layout();
const progress = (share, text) => { bar.style.width = share * 100 + '%'; if (text) note.textContent = text; };
const breathe = () => new Promise(done => setTimeout(done, 0));

async function begin() {
	const rules = await createRules();
	progress(0.1);
	if (rules.fresh) rules.act('Switch', 'AutoFire'); // Leaves the right thumb free on a phone. Settings can change it.
	const engine = await createEngine(rules, $('stage').parentNode, share => progress(0.1 + share * 0.45));
	const sound = createSound(), world = createWorld(engine);
	let hangar = null, film = null, mode = 'load', mission = null, result = null, filmTime = 0, last = 0, special = '';

	const settings = () => { const { set } = rules.profile(); sound.set(set.Sounds, set.Music); hud.handed(!!set.LeftHanded); engine.setQuality(rules.graphics()); world.setSmooth(!!set.Smooth); return set; };
	const hud = createHud($('hud'), $('talk'), { scale: () => scale, pause: () => pause(true), next: () => { rules.next(); sound.play('Talk', 0.8); }, skip: () => { rules.skip(); sound.play('Tap', 0.8); } });
	const menu = createMenu($('menu'), rules, { version: VERSION, sound: name => sound.play(name, 0.8, 0.02), play, settings, film: startFilm, report: () => engine.report });
	const show = name => { for (const id of ['film', 'hud', 'talk', 'menu', 'over']) $(id).hidden = id !== name; };

	// ---- Hangar ----
	async function openHangar() {
		mode = 'wait';
		show('');
		if (!hangar) { cover('PREPARING THE HANGAR'); await breathe(); hangar = await createHangar(engine); engine.look(true); await engine.warm(hangar.scene); }
		engine.look(true);
		menu.open();
		show('menu');
		uncover();
		mode = 'hangar';
		console.info('ready: hangar');
	}
	function cover(text) { note.textContent = text; bar.style.width = '0'; $('load').hidden = false; $('load').style.opacity = 1; }
	function uncover() { const box = $('load'); box.style.opacity = 0; setTimeout(() => { if (box.style.opacity === '0') box.hidden = true; }, 500); }

	// ---- Missions ----
	async function play(number) {
		const profile = rules.profile();
		if (!profile.missions[number - 1]?.open) { sound.play('Deny'); return; }
		mode = 'wait';
		mission = rules.data.missions[number - 1];
		const index = rules.data.ships.findIndex(s => s.Name === profile.ship), ship = rules.data.ships[index];
		special = ship.SpecialName;
		cover('MISSION 0' + number);
		sound.song('Region' + number); sound.load('Laser'); sound.load('Explosion'); sound.load('EnemyShot');
		progress(0.3); await breathe();
		await world.enter(number, index, ship.Special, mission.Boss, mission.MiniBoss);
		progress(0.7);
		if (!rules.start(number, (Math.random() * 4294967295) >>> 0)) { openHangar(); return; }
		engine.look(false);
		// Draw one moment behind the cover, so nothing has to be prepared during the fight.
		world.draw(rules.frame(), 0);
		await engine.warm(world.scene);
		progress(1);
		result = null;
		hud.release(); hud.restart(); sound.restart();
		show('hud');
		uncover();
		mode = 'mission';
		console.info('ready: mission');
	}
	function pause(on) {
		if (on ? mode !== 'mission' : mode !== 'paused') return;
		mode = on ? 'paused' : 'mission';
		hud.release();
		const over = $('over');
		over.hidden = !on;
		if (!on) return;
		over.innerHTML = `<div class="a tap" style="inset:0;background:#02060fbb"></div><div class="a f" style="left:50%;top:50%;transform:translate(-50%,-50%);width:380px;padding:30px 36px;text-align:center"><div class=or style="font-size:32px">PAUSED</div><div class=quiet style="font-size:15px;margin:8px 0 16px">${engine.report}</div>
<div class="f main tap mid" data-do=resume style="height:72px;font:20px Orb">RESUME</div><div class="f btn tap mid" data-do=again style="height:66px;margin-top:10px;font:17px Orb">RESTART MISSION</div><div class="f btn tap mid" data-do=leave style="height:66px;margin-top:10px;font:17px Orb">RETURN TO HANGAR</div></div>`;
	}
	function finish() {
		mode = 'over';
		result = rules.finish();
		const row = (name, value, gold) => `<div class=row style="justify-content:space-between;font-size:21px;margin-top:9px;${gold ? 'color:#FFC45C;font-size:25px;border-top:1px solid #38CFC155;padding-top:10px' : ''}"><span>${name}</span><span>${value.toLocaleString('en')}</span></div>`;
		$('over').innerHTML = `<div class=a style="inset:0;background:#02060f99"></div><img class=a src="Art/UI/${result.won ? 'BannerWon' : 'BannerLost'}.png" style="left:50%;top:34px;transform:translateX(-50%);width:760px" alt="">
<div class="a f" style="left:50%;top:220px;transform:translateX(-50%);width:540px;padding:26px 34px 30px"><div class=quiet style="font-size:17px;text-align:center;line-height:1.3">${result.won ? result.mission === 6 ? 'Chapter one is complete. The gates are open.' : 'Points are saved. Spend them in the hangar.' : 'You keep half of the points from this attempt, and everything you own.'}</div>
${row('Enemies destroyed', result.kills)}${row('Performance bonus', result.bonus)}${row('Mission clear bonus', result.clear)}${row('Points earned', result.total, true)}
<div class=row style="gap:16px;margin-top:20px;justify-content:center"><div class="f btn tap mid" data-do=again style="width:220px;height:70px;font:18px Orb">PLAY AGAIN</div><div class="f main tap mid" data-do=leave style="width:220px;height:70px;font:20px Orb">HANGAR</div></div></div>`;
		$('over').hidden = false;
	}
	$('over').addEventListener('click', event => {
		const action = event.target.closest('[data-do]')?.dataset.do;
		if (!action) return;
		sound.play('Tap', 0.8);
		if (action === 'resume') pause(false);
		else if (action === 'again') play(mission.Number);
		else { mode = 'wait'; openHangar(); }
	});

	// ---- Opening film ----
	const cards = {};
	async function startFilm() {
		mode = 'wait';
		show('');
		cover('');
		await breathe();
		film ||= await createFilm(engine, rules);
		engine.look(false);
		await sound.load('Music_Opening'); await Promise.all(['FlyBy', 'GiantPass', 'TitleHit', 'Ping', 'Special'].map(sound.load));
		const lines = rules.data.dialogue.filter(l => l.Mission === 0);
		$('film').innerHTML = `<div id=fbridge hidden><div class=a style="inset:0;background:#000"></div><div class=a style="left:0;right:0;top:92px;height:388px;overflow:hidden"><div id=fpicture style="width:100%;height:100%;background:url(Art/People/Bridge.jpg) center 18%/cover"></div></div><div id=fname class=a style="top:518px;width:100%;text-align:center;font:500 17px Jost;letter-spacing:.42em;color:#D9A27C"></div><div id=ftext class=a style="top:550px;left:14%;right:14%;text-align:center;font:400 27px/1.3 Jost;letter-spacing:.02em;color:#EAF0F2"></div></div>
<img id=flogo class=a src=Art/UI/LogoScene.jpg style="left:50%;top:0;height:100%;transform-origin:0 50%" hidden alt=""><div id=fflash class=a style="inset:0;background:#C4E9FF;opacity:0"></div><div id=fcards class=a style="inset:0"></div><div id=fblack class=a style="inset:0;background:#000"></div><div id=fskip class="a f btn small tap mid" style="right:28px;top:14px;width:120px;height:54px;font-size:18px" hidden>SKIP</div>`;
		film.lines = lines;
		for (const key in cards) delete cards[key];
		$('fskip').onclick = () => { filmTime = 1e9; };
		film.seen = !!rules.profile().set.SeenOpening;
		film.draw(0.05); await engine.warm(film.scene);
		filmTime = 0;
		show('film');
		uncover();
		await new Promise(done => setTimeout(done, 350));
		sound.song('Opening');
		mode = 'film';
		console.info('ready: film');
	}
	function drawFilm(seconds) {
		const before = filmTime, t = film.times;
		filmTime += Math.min(seconds, 0.1);
		const passed = moment => before < moment && filmTime >= moment && filmTime < t.end;
		for (let i = 0; i < t.signals; i++) if (passed(t.signal + i * t.gap)) sound.play('Ping', 0.7, 0);
		if (passed(0.15)) sound.play('FlyBy', 0.7, 0);
		if (passed(t.orbit - 0.4)) sound.play('GiantPass', 0.9, 0);
		if (passed(t.title)) sound.play('TitleHit', 0.9, 0);
		if (passed(t.titleEnd)) sound.play('TitleHit', 0.3, 0);
		if (passed(t.logo - 0.1)) { sound.play('TitleHit', 1, 0); sound.play('Special', 0.6, 0); }
		sound.hum('Cabin', filmTime > t.bridge && filmTime < t.bridgeEnd ? 0.45 : 0);
		if (filmTime >= t.end) {
			film.leave();
			sound.hum('Cabin', 0);
			if (!film.seen) rules.act('Switch', 'SeenOpening');
			openHangar();
			return;
		}
		const f = film.draw(filmTime), onBridge = filmTime >= t.bridge && filmTime < t.bridgeEnd, line = film.lines[f.ln];
		$('fbridge').hidden = !onBridge;
		if (onBridge) { $('fpicture').style.transform = `scale(${1.02 + 0.05 * (filmTime - t.bridge) / (t.bridgeEnd - t.bridge)})`; $('fname').textContent = line?.Speaker || ''; $('ftext').textContent = line?.Text || ''; }
		const logo = $('flogo');
		logo.hidden = filmTime < t.logo;
		if (!logo.hidden) logo.style.transform = `scale(${1 + 0.007 * (filmTime - t.logo)}) translateX(-50%)`;
		$('fflash').style.opacity = f.fx; $('fblack').style.opacity = f.b;
		$('fskip').hidden = !(film.seen || filmTime > t.skip);
		for (const key in cards) cards[key].hidden = !f.w.some(w => w.i === +key);
		for (const w of f.w) {
			let card = cards[w.i];
			if (!card) {
				card = cards[w.i] = document.createElement('div');
				card.className = 'card';
				card.style.cssText = `top:${w.y * 100}%;font-size:${w.s}px;font-weight:${w.s > 40 ? 500 : 400}`;
				card.innerHTML = [...w.x].map(letter => `<span>${letter === ' ' ? '&nbsp;' : letter}</span>`).join('');
				$('fcards').append(card);
			}
			const gap = `0 ${(w.g * w.s / 2).toFixed(2)}px`;
			[...card.children].forEach((letter, i) => { letter.style.padding = gap; letter.style.color = `rgb(${w.c[i]})`; if (w.e > 0) letter.style.webkitTextStroke = `1px rgba(120,100,84,${w.e})`; });
		}
	}

	// ---- Every picture ----
	function step(now) {
		requestAnimationFrame(step);
		const milliseconds = now - last;
		last = now;
		advance(Math.min(0.1, milliseconds / 1000), milliseconds);
	}
	function advance(seconds, milliseconds) {
		if (mode === 'film') drawFilm(seconds);
		else if (mode === 'hangar') { sound.song('Hangar'); sound.hum('Cabin', 0.35); sound.hum('Engine', 0); hangar.draw(menu.ship, seconds); }
		else if (mode === 'mission' || mode === 'over') {
			if (mode === 'mission') rules.tick(seconds, ...hud.input());
			const f = rules.frame();
			world.draw(f, seconds);
			hud.draw(f, mission, special);
			sound.follow(f, mission.Number, false);
			if (mode === 'mission' && f.st >= 8) finish();
			if (f.st === 1 && globalThis.lastFrame?.st !== 1) console.info('ready: fight');
			globalThis.lastFrame = f;
		}
		else if (mode === 'paused') sound.hum('Engine', 0);
		else return;
		if (milliseconds) engine.pace(milliseconds);
	}

	const away = () => { pause(true); sound.sleep(); };
	document.addEventListener('visibilitychange', () => document.hidden ? away() : sound.wake());
	addEventListener('keydown', event => { if (event.key === 'Escape' || event.key === 'p') back(); });
	// The phone's back button. Returns true if the game used it.
	function back() {
		if (mode === 'mission') { pause(true); return true; }
		if (mode === 'paused') { pause(false); return true; }
		if (mode === 'film') { if (film.seen || filmTime > film.times.skip) filmTime = 1e9; return true; }
		if (mode === 'over') { openHangar(); return true; }
		return mode === 'wait';
	}
	globalThis.game = { applySettings: settings, back, away, wake: sound.wake, play, rules, engine, hud, advance, openHangar, startFilm, get mode() { return mode; }, set filmTime(value) { filmTime = value; } };

	settings();
	await document.fonts.ready;
	progress(0.6, 'POWERED BY ASPECT STUDIOS');
	last = performance.now();
	if (!globalThis.HOLD) requestAnimationFrame(step);
	if (new URLSearchParams(location.search).has('hangar')) await openHangar(); else await startFilm();
}

begin().catch(error => {
	console.error(error);
	console.error('COULD NOT START');
	note.textContent = 'THE GAME COULD NOT START: ' + error.message;
	$('load').hidden = false; $('load').style.opacity = 1;
});
