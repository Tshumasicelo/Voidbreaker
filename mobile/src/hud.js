// The fight screen: joystick, buttons, bars, boss, radio and dialogue. Only what changed is written, which keeps phones cool.
const FACES = { 'CAPTAIN ASPECT': 'People/Captain', 'MRS. MICHELLE': 'People/Michelle', 'VARKON': 'UI/Portrait_Varkon', "DRAK'THUL": 'UI/Portrait_Drakthul', 'NYXARA': 'UI/Portrait_Nyxara', 'KRAEVON': 'UI/Portrait_Kraevon', 'ZERATH': 'UI/Portrait_Zerath', 'XERATHION': 'UI/Portrait_Xerathion',
	'FOUNDRY COLOSSUS': 'UI/Portrait_FoundryColossus', 'MAW HERALD': 'UI/Portrait_MawHerald', 'ECHO SHADE': 'UI/Portrait_EchoShade', 'HOLLOW CAPTAIN': 'UI/Portrait_HollowCaptain' };
export const face = who => `url("Art/${FACES[who] || 'UI/Icon_Radar'}.png")`;
export const icon = (name, size, extra = '') => `<span class=ic style="width:${size}px;height:${size}px;background-image:url(Art/UI/Icon_${name}.png);${extra}"></span>`;
const seen = new WeakMap();
function put(element, key, value) { // Writes a text or style only when it is different.
	// Other screens are switched on and off elsewhere too, so for this one the element itself is asked.
	if (key === 'hidden') { if (element.hidden !== value) element.hidden = value; return; }
	let old = seen.get(element);
	if (!old) seen.set(element, old = {});
	if (old[key] === value) return;
	old[key] = value;
	if (key === 'text') element.textContent = value;
	else if (key === 'class') element.className = value;
	else element.style[key] = value;
}
const EFFECTS = [['Speed', 'SPEED'], ['Shield', 'BUBBLE'], ['Laser', 'OVERCHARGE'], ['Energy', 'RAPID FIRE'], ['Special', 'DOUBLE DAMAGE']];

export function createHud(root, talkRoot, hooks) {
	root.innerHTML = `
<div id=stickzone><div id=stick><i></i></div></div>
<div class=a style="left:20px;top:2px;width:300px"><img src=Art/UI/Logo.png style="width:186px;display:block" alt=""><div id=where class=or style="margin:-2px 0 6px 20px;font-size:12px;letter-spacing:1px;color:#B9C7D6;white-space:nowrap"></div>
<div class="f soft row" style="display:inline-flex;gap:18px;height:66px;padding:0 20px"><div><div class=lab style="font-size:13px">SCORE</div><div id=score style="font-size:27px;margin-top:3px;min-width:60px"></div></div><span style="width:1px;height:38px;background:#38CFC188"></span><div style="text-align:center"><div id=times style="font-size:26px"></div><div class=lab style="font-size:12px;margin-top:2px">MULTIPLIER</div></div></div>
<div id=effects style="margin:6px 0 0 8px;font-size:14px;display:flex;flex-direction:column;gap:4px"></div></div>
<div id=boss class="a f boss" style="left:50%;transform:translateX(-50%);top:12px;width:520px;height:88px;text-align:center;padding-top:13px"><div id=bossname class=or style="font-size:17px;letter-spacing:1px"></div><div id=bossbar class=row style="margin-top:8px;gap:2px;justify-content:center">${'<span style="width:54px;height:15px;transform:skewX(-14deg);background:#2a0a12;border:1px solid #7a2a30;display:block"><i style="display:block;height:100%;transform-origin:0 0;background:linear-gradient(#FFB08A,#F2452F 45%,#C22A2A)"></i></span>'.repeat(8)}</div><div id=bosshull style="font-size:15px;margin-top:6px;color:#FFD9CC"></div></div>
<div id=pause class="rd tap" style="right:24px;top:18px;width:68px;height:68px;background-image:url(Art/UI/Round.png)">${icon('Pause', 30)}</div>
<div id=radio class="a f row" style="right:24px;top:98px;width:372px;min-height:92px;gap:12px;padding:13px 16px;align-items:flex-start"><span id=radioface style="flex:none;width:64px;height:64px;background:center/cover;border:2px solid #B9C7D6"></span><div><div id=radioname class=gold style="font-size:15px"></div><div id=radiotext style="font-size:18px;font-weight:600;line-height:1.18;margin-top:5px"></div></div></div>
<div id=status class="a f soft row" style="left:28px;bottom:16px;height:80px;padding:0 18px;gap:14px"><div><div class=row style="gap:8px">${icon('Shield', 25)}<span class=bar style="width:150px"><i id=shield style="background:linear-gradient(90deg,#1FA9B8,#36E5F2)"></i></span><span id=shieldtext style="width:46px;font-size:17px"></span></div><div class=row style="gap:8px;margin-top:4px">${icon('Armour', 25)}<span class=bar style="width:150px"><i id=hull></i></span><span id=hulltext style="width:46px;font-size:17px"></span></div></div><span style="width:1px;height:46px;background:#38CFC188"></span>${icon('Missile', 38)}<span id=missiles style="font-size:27px;width:30px"></span></div>
<div id=buttons class=a style="right:0;bottom:0;width:400px;height:360px"></div>`;
	const $ = id => root.querySelector('#' + id), buttons = $('buttons');
	// Name, picture, size, right, bottom and the bit the rules read.
	const LIST = [['Fire', 'Laser', 150, 34, 32, 1], ['Missile', 'Missile', 98, 200, 128, 2], ['Shield', 'Shield', 98, 196, 20, 4], ['Special', 'Special', 104, 92, 194, 8], ['Roll', 'Roll', 88, 206, 238, 16]];
	const parts = {};
	let held = 0;
	const move = { x: 0, y: 0 };
	for (const [name, picture, size, right, bottom, bit] of LIST) {
		const made = document.createElement('div');
		made.className = 'rd';
		made.style.cssText = `right:${right}px;bottom:${bottom}px;width:${size}px;height:${size}px;background-image:url(Art/UI/Round.png)`;
		made.innerHTML = icon(picture, size * 0.56) + '<b></b>';
		buttons.append(made);
		parts[name] = { made, text: made.lastChild };
		const press = event => { event.preventDefault(); made.setPointerCapture(event.pointerId); held |= bit; made.style.filter = 'brightness(1.4)'; };
		const release = () => { held &= ~bit; made.style.filter = ''; };
		made.addEventListener('pointerdown', press);
		made.addEventListener('pointerup', release); made.addEventListener('pointercancel', release); made.addEventListener('lostpointercapture', release);
	}

	// ---- Joystick: it comes to the thumb ----
	const zone = $('stickzone'), stick = $('stick'), knob = stick.firstChild;
	let finger = null, homeX = 156, homeY = 206, middleX = 0, middleY = 0, flipped = false;
	const local = event => { const box = zone.getBoundingClientRect(), scale = hooks.scale(); let x = (event.clientX - box.left) / scale; const y = (box.bottom - event.clientY) / scale; if (flipped) x = box.width / scale - x; return [x, y]; };
	const rest = () => { finger = null; move.x = move.y = 0; stick.style.left = homeX + 'px'; stick.style.bottom = homeY - 0 + 'px'; stick.style.opacity = 0.55; knob.style.transform = ''; };
	stick.style.marginBottom = '-98px';
	rest();
	zone.addEventListener('pointerdown', event => {
		if (finger !== null) return;
		finger = event.pointerId; zone.setPointerCapture(finger);
		[middleX, middleY] = local(event);
		middleX = Math.max(104, middleX); middleY = Math.max(104, middleY);
		stick.style.left = middleX + 'px'; stick.style.bottom = middleY + 'px'; stick.style.opacity = 0.95;
		steer(event);
	});
	function steer(event) {
		const [x, y] = local(event);
		let dx = (x - middleX) / 70, dy = (y - middleY) / 70;
		const long = Math.hypot(dx, dy);
		if (long > 1) { dx /= long; dy /= long; }
		const turned = flipped ? -1 : 1;
		knob.style.transform = `translate(${dx * turned * 56}px,${-dy * 56}px)`;
		move.x = long < 0.12 ? 0 : dx * turned; move.y = long < 0.12 ? 0 : dy;
	}
	zone.addEventListener('pointermove', event => { if (event.pointerId === finger) steer(event); });
	for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) zone.addEventListener(type, event => { if (event.pointerId === finger) rest(); });
	$('pause').addEventListener('click', () => hooks.pause());

	// ---- Dialogue ----
	talkRoot.innerHTML = `<div id=bridge><div class=a style="inset:0;background:radial-gradient(#0A1428,#050B1A)"></div><div id=scene class=a style="left:0;right:0;height:388px;background:url(Art/People/Bridge.jpg) center 18%/cover;border:solid #38CFC1;border-width:2px 0"></div><img id=banner class=a src=Art/UI/BannerWon.png style="left:50%;transform:translateX(-50%);top:-6px;width:710px" alt=""><div id=brief class=a style="left:0;right:0;top:18px;text-align:center"><span id=briefnumber class=lab style="font-size:15px"></span><span id=briefname class=or style="font-size:24px;margin-left:16px"></span></div></div>
<div class="a tap" id=next style="inset:0"></div>
<div class=side id=left><div class="words f"></div><div class="name mid"></div><div class=face></div></div><div class=side id=right><div class="words f"></div><div class="name mid"></div><div class=face></div></div>
<div class="a lab" style="right:40px;bottom:6px;font-size:14px">TAP TO CONTINUE</div><div id=skip class="a f btn tap mid small" style="right:28px;top:18px;width:120px;height:54px;font-size:18px">SKIP</div>`;
	const t = id => talkRoot.querySelector('#' + id), sides = { left: t('left'), right: t('right') };
	sides.left.style.left = '34px'; sides.right.style.right = '34px';
	for (const [name, box] of Object.entries(sides)) { const [words, tag, picture] = box.children; words.style[name] = '112px'; tag.style[name] = '140px'; picture.style[name] = '0'; if (name === 'right') words.style.padding = '32px 26px 0 34px'; }
	t('next').addEventListener('click', () => hooks.next());
	t('skip').addEventListener('click', () => hooks.skip());
	let shownStage = -1, shownText = '', other = 'MRS. MICHELLE', said = {};
	function dialogue(f, mission) {
		const talking = !!(f.l && f.l[0]);
		put(talkRoot, 'hidden', !talking);
		if (!talking) { shownText = ''; return; }
		const bridge = f.st === 0 || f.st === 7, done = f.st === 7;
		put(t('bridge'), 'hidden', !bridge);
		put(t('banner'), 'hidden', !done); put(t('brief'), 'hidden', done);
		put(t('scene'), 'top', done ? '108px' : '62px');
		put(t('briefnumber'), 'text', 'MISSION 0' + mission.Number); put(t('briefname'), 'text', mission.DisplayName);
		if (shownText === f.l[2] && shownStage === f.st) return;
		if (shownStage !== f.st || !shownText) { said = {}; other = 'MRS. MICHELLE'; }
		shownStage = f.st; shownText = f.l[2];
		const [, who, text] = f.l, captain = who === 'CAPTAIN ASPECT';
		said[who] = text;
		if (!captain) other = who;
		for (const [name, person, active] of [['left', 'CAPTAIN ASPECT', captain], ['right', other, !captain]]) {
			const [words, tag, picture] = sides[name].children;
			sides[name].classList.toggle('rest', !active);
			words.classList.toggle('sel', active);
			words.textContent = said[person] || ''; words.hidden = tag.hidden = !said[person];
			tag.textContent = person; picture.style.backgroundImage = face(person);
		}
	}

	const segments = [...$('bossbar').querySelectorAll('i')], effects = $('effects');
	return {
		input: () => [move.x, move.y, held],
		restart() { shownStage = -1; shownText = ''; }, // Nobody has said anything yet.
		release() { held = 0; rest(); for (const name in parts) parts[name].made.style.filter = ''; },
		handed(left) {
			flipped = left;
			zone.style.left = left ? 'auto' : 0; zone.style.right = left ? 0 : 'auto'; zone.style.transform = left ? 'scaleX(-1)' : ''; stick.style.transform = left ? 'scaleX(-1)' : '';
			buttons.style.right = left ? 'auto' : 0; buttons.style.left = left ? 0 : 'auto'; buttons.style.transform = left ? 'scaleX(-1)' : '';
			for (const name in parts) parts[name].made.style.transform = left ? 'scaleX(-1)' : '';
			$('status').style.left = left ? 'auto' : '28px'; $('status').style.right = left ? '28px' : 'auto';
		},
		draw(f, mission, special) {
			dialogue(f, mission);
			const talking = !!(f.l && f.l[0]), over = f.st >= 8;
			put(root, 'hidden', over || (talking && (f.st === 0 || f.st === 7)));
			for (const id of ['stickzone', 'buttons', 'pause', 'status']) put($(id), 'hidden', talking);
			put($('where'), 'text', `MISSION 0${mission.Number} - ${mission.DisplayName}`);
			put($('score'), 'text', f.sc.toLocaleString('en')); put($('times'), 'text', 'x' + f.x); put($('times'), 'color', f.x > 1 ? '#FFC45C' : '#E6EEF6');
			const shield = f.h[2] / f.h[3], hull = f.h[0] / f.h[1];
			put($('shield'), 'transform', `scaleX(${shield.toFixed(2)})`); put($('shieldtext'), 'text', Math.round(shield * 100) + '%');
			put($('hull'), 'transform', `scaleX(${hull.toFixed(2)})`); put($('hulltext'), 'text', Math.ceil(hull * 100) + '%');
			put($('hull'), 'background', hull > 0.35 ? 'linear-gradient(90deg,#7F93A8,#D5E2EE)' : 'linear-gradient(90deg,#FF5A36,#FF8A36)');
			put($('missiles'), 'text', String(f.ms).padStart(2, '0'));
			const b = f.b && !f.b.in && !f.b.wreck ? f.b : null;
			put($('boss'), 'hidden', !b);
			if (b) {
				put($('bossname'), 'text', b.d); put($('bosshull'), 'text', b.pt.length ? `ARMOUR: ${b.pt.length} LEFT` : `HULL ${Math.ceil(b.hp * 100)}%`);
				segments.forEach((one, i) => put(one, 'transform', `scaleX(${Math.max(0, Math.min(1, b.hp * 8 - i)).toFixed(2)})`));
			}
			const radio = f.l && !f.l[0] ? f.l : null;
			put($('radio'), 'hidden', !radio);
			if (radio) { put($('radioface'), 'backgroundImage', face(radio[1])); put($('radioname'), 'text', radio[1]); put($('radiotext'), 'text', radio[2]); }
			const button = (name, on, text, bright) => { put(parts[name].made, 'backgroundImage', `url(Art/UI/${bright || 'Round'}.png)`); put(parts[name].made, 'opacity', on ? 1 : 0.6); put(parts[name].text, 'text', text); };
			button('Fire', true, '', held & 1 ? 'RoundOn' : 'Round');
			button('Missile', f.ms > 0, String(f.ms));
			button('Shield', f.sd <= 0 || f.sa > 0, f.sd > 0 ? String(Math.ceil(f.sd)) : '', f.sa > 0 ? 'RoundOn' : 'Round');
			button('Special', f.sp >= 1, f.sp >= 1 ? special : Math.floor(f.sp * 100) + '%', f.sp >= 1 ? 'RoundHot' : 'Round');
			button('Roll', f.rc <= 0 || f.rl > 0, f.rc > 0 ? String(Math.ceil(f.rc)) : '', f.rl > 0 ? 'RoundOn' : 'Round');
			const now = EFFECTS.map(([picture, name], i) => f.fx[i] > 0 ? `<div class=row style="gap:6px">${icon(picture, 22)}${name} <span class=gold>${Math.ceil(f.fx[i])}</span></div>` : '').join('');
			if (effects.dataset.now !== now) { effects.dataset.now = now; effects.innerHTML = now; }
		},
	};
}
