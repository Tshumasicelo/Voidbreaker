// The hangar screens: ships, weapons, upgrades, missions and settings. The same words and layout as VBMenu.cpp.
import { icon } from './hud.js';

const OWNED = 0, READY = 1, NEED_MISSION = 2, NEED_SHIP = 3, NEED_POINTS = 4, MAXED = 5;
const TABS = [['HANGAR', 'Hangar'], ['WEAPONS', 'Weapons'], ['UPGRADES', 'Upgrade'], ['MISSIONS', 'Missions']];
const STATS = [['FIREPOWER', 'Laser', 'Damage', '#FF8A36'], ['SHIELD', 'Shield', 'Shield', '#36E5F2'], ['ARMOUR', 'Armour', 'Hull', '#B9C7D6'], ['SPEED', 'Speed', 'Speed', '#438CFF'], ['FIRE RATE', 'Energy', 'FireRate', '#38CFC1']];
const UPGRADE_ICONS = { LaserDamage: 'Laser', FireRate: 'Energy', Speed: 'Speed', Armour: 'Armour', ShieldCapacity: 'Shield' };
const SWITCHES = [['AutoFire', 'AUTO-FIRE', 'The laser fires without holding the button.'], ['LeftHanded', 'LEFT-HANDED', 'Swaps the stick and the buttons.'], ['Music', 'MUSIC', 'A track for each region and boss.'], ['Sounds', 'SOUND EFFECTS', 'Weapons, explosions and buttons.']];
const GRAPHICS = { smooth: 'A softer picture, for older or hot phones.', normal: 'Adjusts its sharpness to the phone.', ultra: 'Full sharpness, shadows, sparks and lens light. For strong phones.' };
const money = value => value.toLocaleString('en');

export function createMenu(root, rules, hooks) {
	const { ships, weapons, upgrades, missions } = rules.data;
	let tab = 'HANGAR', shown = 0, state = rules.profile();
	shown = Math.max(0, ships.findIndex(s => s.Name === state.ship));
	const best = key => Math.max(...ships.map(s => s[key])) * 1.25;
	const buyText = (code, item) => code === NEED_MISSION ? `CLEAR MISSION ${item.UnlockMission}` : code === NEED_SHIP ? 'NEEDS A BIGGER SHIP' : code === MAXED ? 'MAX' : code === OWNED ? 'OWNED' : money(item.Price);
	const price = (code, text, action, width = 140) => `<div class="f small mid ${code === READY ? 'btn tap' : 'off tap'}" data-do="${action}" style="width:${width}px;height:56px;gap:6px;font-size:${text.length > 9 ? 13 : 19}px;padding:0 8px;color:${code === READY ? '#fff' : '#8fa0b0'}">${code === READY || code === NEED_POINTS ? icon('Currency', 24) : ''}${text}</div>`;

	const pages = {
		HANGAR() {
			const s = ships[shown], now = state.ships[shown], label = now.state === READY || now.state === NEED_POINTS ? 'FOR SALE' : buyText(now.state, s);
			return `<div class="a f" style="left:24px;top:126px;width:290px;padding:16px 18px 18px">
<div class=row style="justify-content:space-between"><span class=lab style="font-size:14px">SHIP 0${shown + 1} / 05</span><span style="font-size:13px;color:${now.state === OWNED ? '#38CFC1' : '#FFC45C'}">${label}</span></div>
<div class=or style="font-size:25px;margin:7px 0 4px">${s.DisplayName.toUpperCase()}</div><div class=quiet style="font-size:15px;padding-bottom:8px;border-bottom:1px solid #38CFC144">${s.Role}</div>
${STATS.map(([name, picture, key, colour]) => `<div class=row style="gap:10px;margin-top:9px">${icon(picture, 30)}<div style="flex:1"><div class=row style="justify-content:space-between;font-size:15px"><span>${name}</span><span style="font-size:18px">${now[key] < 10 ? +now[key].toFixed(1) : Math.round(now[key])}</span></div><span class=bar style="height:11px;margin-top:3px"><i style="transform:scaleX(${Math.min(1, now[key] / best(key)).toFixed(3)});background:${colour}"></i></span></div></div>`).join('')}
<div class=row style="gap:10px;margin-top:9px">${icon('Special', 30)}<div style="flex:1"><div class=gold style="font-size:15px">${s.SpecialName}</div><div class=quiet style="font-size:15px;margin-top:2px">${s.SpecialNote}</div></div></div></div>
<div class="a row" style="left:50%;transform:translateX(-50%);bottom:102px;gap:8px">${ships.map((q, i) => `<div class="f small tap row ${i === shown ? 'sel' : 'soft'}" data-do="show:${i}" style="width:126px;height:62px;gap:6px;padding:0 10px;${state.ships[i].state === OWNED ? '' : 'opacity:.8'}">${icon(state.ships[i].state === OWNED ? 'Hangar' : 'Lock', 27)}<div><div class=lab style="font-size:11px">0${i + 1}</div><div style="font-size:14px;margin-top:2px">${q.DisplayName.toUpperCase()}</div></div></div>`).join('')}</div>`;
		},
		WEAPONS() {
			return `<div class="a f" style="left:24px;top:126px;width:580px;padding:18px 20px"><div class=or style="font-size:20px">WEAPONS</div><div class=quiet style="font-size:16px;margin:7px 0 6px">One main gun at a time. Missiles are always fitted.</div>
${weapons.map((w, i) => { const code = state.weapons[i], fitted = state.weapon === w.Name; return `<div class=row style="gap:14px;padding:12px 0;border-top:1px solid #38CFC133">${icon(i === 1 ? 'Weapons' : i === 3 ? 'Energy' : 'Laser', 46)}<div style="flex:1"><div style="font-size:20px">${w.DisplayName.toUpperCase()}</div><div class=quiet style="font-size:16px;margin-top:4px">${w.Shots} shot${w.Shots === 1 ? '' : 's'}, ${Math.round(w.DamagePerShot * 100)}% damage each${w.Pierces ? '. Flies through enemies' : w.Chains ? '. Jumps to 2 more enemies' : ''}</div></div>${code === OWNED ? `<div class="f small mid ${fitted ? 'sel' : 'btn tap'}" ${fitted ? '' : `data-do="SelectWeapon:${w.Name}"`} style="width:150px;height:56px;font-size:19px">${fitted ? 'FITTED' : 'FIT'}</div>` : price(code, buyText(code, w), 'BuyWeapon:' + w.Name, 150)}</div>`; }).join('')}</div>`;
		},
		UPGRADES() {
			return `<div class="a f" style="left:24px;top:126px;width:560px;padding:18px 20px"><div class=or style="font-size:20px">UPGRADE CENTRE</div><div class=quiet style="font-size:16px;margin:7px 0 4px">Permanent. Every ship you own gets these.</div>
${upgrades.map((u, i) => { const { level, state: code } = state.upgrades[i], cost = u.Costs[level], bonus = Math.round(u.BonusPerLevel * 100 * (code === MAXED ? level : level + 1)); return `<div class=row style="gap:12px;padding:5px 0;border-top:1px solid #38CFC133">${icon(UPGRADE_ICONS[u.Name], 42)}<div style="flex:1"><div style="font-size:19px">${u.DisplayName.toUpperCase()}</div><div class=row style="gap:5px;margin-top:6px">${u.Costs.map((_, n) => `<span style="width:28px;height:8px;transform:skewX(-14deg);background:${n < level ? '#36E5F2' : '#050B1Acc'};border:1px solid #4FA6C4"></span>`).join('')}<span class=lab style="font-size:14px;margin-left:8px">+${bonus}%${code === MAXED ? '' : ' NEXT'}</span></div></div>${code === MAXED ? '<div class="f small mid sel" style="width:140px;height:56px;font-size:19px">MAX</div>' : price(code, money(cost), 'BuyUpgrade:' + u.Name)}</div>`; }).join('')}</div>`;
		},
		MISSIONS() {
			return `<div class="a" style="left:24px;top:126px;width:820px;display:grid;grid-template-columns:repeat(3,1fr);gap:10px">${missions.map((m, i) => { const { open, best: record } = state.missions[i]; return `<div class="f ${open ? 'sel tap' : ''}" ${open ? `data-do="play:${m.Number}"` : ''} style="height:194px;padding:18px 18px;${open ? '' : 'opacity:.8'}"><div class=row style="justify-content:space-between"><span class=lab style="font-size:14px">MISSION 0${m.Number}</span>${icon(open ? 'Missions' : 'Lock', 36)}</div><div class=or style="font-size:15px;line-height:1.25;margin:4px 0;height:38px">${m.DisplayName}</div><div style="height:28px;margin:8px 0;background:linear-gradient(100deg,${m.Palette.join(',')});clip-path:polygon(8px 0,100% 0,calc(100% - 8px) 100%,0 100%)"></div><div class=quiet style="font-size:16px">${open ? record ? 'BEST SCORE ' + money(record) : 'TAP TO START' : `CLEAR MISSION ${m.Number - 1} FIRST`}</div></div>`; }).join('')}</div>`;
		},
		SETTINGS() {
			return `<div class="a f" style="left:24px;top:126px;width:480px;padding:20px 22px"><div class=or style="font-size:20px">SETTINGS</div>${SWITCHES.map(([key, name, note]) => { const on = state.set[key]; return `<div class=row style="margin-top:14px"><div style="flex:1"><div style="font-size:19px">${name}</div><div class=quiet style="font-size:16px;margin-top:3px">${note}</div></div><div class="f small mid tap ${on ? 'tabon' : 'off'}" data-do="Switch:${key}" style="width:112px;height:54px;font-size:18px">${on ? 'ON' : 'OFF'}</div></div>`; }).join('')}
<div style="font-size:19px;margin-top:16px">GRAPHICS</div><div class=quiet style="font-size:16px;margin:3px 0 8px">${GRAPHICS[rules.graphics()]}</div><div class=row style="gap:8px">${Object.keys(GRAPHICS).map(name => `<div class="f small mid tap ${name === rules.graphics() ? 'tabon' : 'off'}" data-do="graphics:${name}" style="flex:1;height:54px;font-size:18px">${name.toUpperCase()}</div>`).join('')}</div></div>
<div class="a f soft quiet" style="left:520px;top:126px;width:330px;padding:20px 22px;font-size:16px;line-height:1.4">VOID BREAKER<br>Aspect Studios<br><br>Phone test build ${hooks.version}. Made from the same rules, ships and sounds as the Unreal project.<br><br><span class=lab>NOW DRAWING</span><br><span id=report>${hooks.report()}</span><br><br><div class="f small btn tap mid" data-do="film" style="height:54px;font-size:18px;color:#E6EEF6">WATCH THE INTRO</div></div>`;
		},
	};

	function draw() {
		state = rules.profile();
		const s = ships[shown], now = state.ships[shown], buying = tab === 'HANGAR' && now.state !== OWNED;
		root.innerHTML = `<img class=a src=Art/UI/Logo.png style="left:24px;top:2px;width:300px" alt="">
<div class="a f soft row" style="right:24px;top:16px;height:78px;gap:16px;padding:0 18px"><span class=ic style="width:46px;height:46px;background-image:url(Art/People/Captain.png);border:2px solid #B9C7D6"></span><div><div class=lab style="font-size:13px">PILOT</div><div style="font-size:19px;margin-top:3px">CAPTAIN ASPECT</div></div><span style="width:1px;height:36px;background:#38CFC166"></span>${icon('Currency', 38)}<div style="font-size:26px;min-width:70px">${money(state.points)}</div><span style="width:1px;height:36px;background:#38CFC166"></span><div class="tap mid" data-do="tab:SETTINGS" style="width:60px;height:64px;margin:0 -10px">${icon('Settings', 42)}</div></div>
${pages[tab]()}
<div class="a row" style="left:24px;bottom:18px;gap:10px">${TABS.map(([name, picture]) => `<div class="f small tap row ${name === tab ? 'tabon' : 'tab'}" data-do="tab:${name}" style="width:166px;height:70px;gap:9px;justify-content:center;${name === tab ? '' : 'opacity:.85'}">${icon(picture, 38)}<span style="font-size:19px;letter-spacing:.6px">${name}</span></div>`).join('')}</div>
<div class="a f tap mid ${buying && now.state !== READY ? 'off' : 'main'}" data-do="${buying ? 'BuyShip:' + s.Name : 'play:' + state.next}" style="right:24px;bottom:18px;width:256px;height:96px;gap:14px">${buying ? `<div><div class=or style="font-size:21px">BUY SHIP</div><div class=mid style="gap:8px;margin-top:6px;font-size:20px">${icon('Currency', 24)}${money(s.Price)}</div></div>` : `${icon('Navigation', 50)}<div style="text-align:left"><div class=or style="font-size:30px;letter-spacing:1px">PLAY</div><div style="font-size:14px;margin-top:5px;color:#D8FDFF">MISSION 0${state.next}</div></div>`}</div>`;
	}
	root.addEventListener('click', event => {
		const target = event.target.closest('[data-do]');
		if (!target) return;
		const [what, name] = target.dataset.do.split(':');
		if (what === 'play') { hooks.sound('Tap'); hooks.play(+name); return; }
		if (what === 'graphics') { rules.graphics(name); hooks.sound('Tap'); hooks.settings(); draw(); return; }
		if (what === 'film') { hooks.film(); return; }
		if (what === 'tab') { tab = name; hooks.sound('Tap'); }
		else if (what === 'show') {
			shown = +name;
			hooks.sound('Tap');
			if (state.ships[shown].state === OWNED) rules.act('SelectShip', ships[shown].Name);
		}
		else {
			const worked = rules.act(what, name);
			hooks.sound(worked ? what.startsWith('Buy') ? 'Buy' : 'Tap' : 'Deny');
			if (worked && what === 'BuyShip') rules.act('SelectShip', name);
			if (what === 'Switch') hooks.settings();
		}
		draw();
	});
	setInterval(() => { const line = root.hidden ? null : root.querySelector('#report'); if (line) line.textContent = hooks.report(); }, 1000);
	return { draw, open(name = 'HANGAR') { tab = name; state = rules.profile(); shown = Math.max(0, ships.findIndex(s => s.Name === state.ship)); draw(); }, get ship() { return shown; } };
}
