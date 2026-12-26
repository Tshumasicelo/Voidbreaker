// Draws the interface art: icons, frames, buttons and bars. Output goes to Content/Art/UI.
//
// Run: node tools/make_ui.js   (needs Playwright with Chromium)
//
// Every icon uses the same 128 x 128 grid, line widths, metal and energy colours, so they read as one family:
//   plate()  dark armour with a metal outline      metal()  bright metal line
//   energy() glowing cyan or teal part             hot()    orange part, for weapons and warnings only
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const OUT = path.join(__dirname, '..', 'Content', 'Art', 'UI');
const FONTS = path.join(__dirname, '..', 'Content', 'Art', 'Fonts');

const defs = `
<linearGradient id="metal" x1="0" y1="0" x2="0.35" y2="1"><stop offset="0" stop-color="#F4FAFF"/><stop offset=".38" stop-color="#B9C7D6"/><stop offset=".55" stop-color="#7F93A8"/><stop offset="1" stop-color="#D5E2EE"/></linearGradient>
<linearGradient id="plate" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#27476B"/><stop offset=".5" stop-color="#12253F"/><stop offset="1" stop-color="#0A1428"/></linearGradient>
<linearGradient id="energy" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#D8FDFF"/><stop offset=".4" stop-color="#36E5F2"/><stop offset="1" stop-color="#1FA9B8"/></linearGradient>
<linearGradient id="hot" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#FFF0C4"/><stop offset=".45" stop-color="#FFC45C"/><stop offset="1" stop-color="#FF8A36"/></linearGradient>
<filter id="glow" x="-60%" y="-60%" width="220%" height="220%"><feGaussianBlur stdDeviation="3.2" result="b"/><feColorMatrix in="b" type="matrix" values="1 0 0 0 0 0 1 0 0 0 0 0 1 0 0 0 0 0 .85 0" result="c"/><feMerge><feMergeNode in="c"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
<filter id="drop" x="-30%" y="-30%" width="160%" height="160%"><feDropShadow dx="0" dy="2.5" stdDeviation="2" flood-color="#000814" flood-opacity=".8"/></filter>`;

const plate = (d, w = 4.5) => `<g filter="url(#drop)"><path d="${d}" fill="url(#plate)" stroke="#050B1A" stroke-width="${w + 3}" stroke-linejoin="miter"/><path d="${d}" fill="url(#plate)" stroke="url(#metal)" stroke-width="${w}" stroke-linejoin="miter"/></g>`;
const metal = (d, w = 4.5) => `<path d="${d}" fill="none" stroke="#050B1A" stroke-width="${w + 3}" stroke-linecap="butt" stroke-linejoin="miter"/><path d="${d}" fill="none" stroke="url(#metal)" stroke-width="${w}" stroke-linejoin="miter"/>`;
const solid = d => `<g filter="url(#drop)"><path d="${d}" fill="url(#metal)" stroke="#050B1A" stroke-width="2" stroke-linejoin="miter"/></g>`;
const energy = d => `<path d="${d}" fill="url(#energy)" filter="url(#glow)"/>`;
const beam = (d, w = 4) => `<path d="${d}" fill="none" stroke="#36E5F2" stroke-width="${w}" filter="url(#glow)"/><path d="${d}" fill="none" stroke="#D8FDFF" stroke-width="${w * 0.4}"/>`;
const hot = d => `<path d="${d}" fill="url(#hot)" filter="url(#glow)"/>`;
const seam = (d, w = 2) => `<path d="${d}" fill="none" stroke="#4FA6C4" stroke-opacity=".75" stroke-width="${w}"/>`;
const circle = (x, y, r) => `M${x - r} ${y}a${r} ${r} 0 1 0 ${2 * r} 0a${r} ${r} 0 1 0 ${-2 * r} 0Z`;
const polar = (r, degrees) => [64 + r * Math.sin(degrees * Math.PI / 180), 64 - r * Math.cos(degrees * Math.PI / 180)];
const P = (r, a) => polar(r, a).map(v => v.toFixed(2)).join(' ');
const arc = (r, from, to) => `M${P(r, from)}A${r} ${r} 0 ${to - from > 180 ? 1 : 0} 1 ${P(r, to)}`;
const ring = (sides, r, turn = 0) => 'M' + Array.from({ length: sides }, (_, i) => P(r, turn + i * 360 / sides)).join('L') + 'Z';
const around = (n, draw, turn = 0) => Array.from({ length: n }, (_, i) => `<g transform="rotate(${turn + i * 360 / n} 64 64)">${draw}</g>`).join('');
const gear = (teeth, inner, outer) => 'M' + Array.from({ length: teeth }, (_, i) => {
	const s = 360 / teeth, a = i * s;
	return [P(inner, a - s * 0.36), P(outer, a - s * 0.22), P(outer, a + s * 0.22), P(inner, a + s * 0.36)].join('L');
}).join('L') + 'Z';

const jet = 'M64 30L70 50L72 60L96 78L96 86L74 80L73 90L80 97L80 101L64 97L48 101L48 97L55 90L54 80L32 86L32 78L56 60L58 50Z';

const icons = {
	// A bay door frame with a ship on the pad.
	Hangar: plate('M10 104L10 46L34 18L94 18L118 46L118 104L104 104L104 52L88 32L40 32L24 52L24 104Z') + seam('M17 60L17 96M111 60L111 96')
		+ beam('M36 108L92 108', 3.5) + `<g transform="translate(0 6)">${solid(jet)}${energy('M58 101L61 101L60 110ZM67 101L70 101L68 110Z')}<path d="M64 42L67 52L64 60L61 52Z" fill="#12253F"/></g>`,

	// A twin cannon seen from above.
	Weapons: plate('M36 112L28 92L36 66L92 66L100 92L92 112Z') + solid('M40 72L40 22L54 22L54 72ZM74 72L74 22L88 22L88 72Z')
		+ `<path d="M37 34H57M37 44H57M71 34H91M71 44H91" stroke="#0A1428" stroke-width="4"/>` + hot('M43 20L47 6L51 20ZM77 20L81 6L85 20Z')
		+ plate(ring(6, 17, 0).replace(/(\d+\.\d+) (\d+\.\d+)/g, (_, x, y) => `${x} ${(+y + 25).toFixed(2)}`), 4) + energy(circle(64, 89, 6)),

	// A planet with an orbit and a waypoint marker.
	Missions: plate(circle(56, 74, 34)) + `<clipPath id="pl"><path d="${circle(56, 74, 31)}"/></clipPath><g clip-path="url(#pl)">${seam('M20 62Q56 78 94 58M20 80Q56 96 94 78', 3)}<path d="M20 74Q40 40 66 40L20 40Z" fill="#36E5F2" opacity=".16"/></g>`
		+ metal('M16 96C-2 108 60 104 98 74C118 58 116 50 98 56', 4) + solid('M92 8L112 28L92 58L72 28Z') + energy('M92 18L102 28L92 43L82 28Z'),

	// A ship on its side inside two turning arrows.
	Roll: `<g transform="rotate(-38 64 64) translate(17.9 20.9) scale(.72)">${solid(jet)}<path d="M64 42L67 52L64 60L61 52Z" fill="#12253F"/></g>`
		+ beam(arc(50, 20, 140), 6) + beam(arc(50, 200, 320), 6) + energy(`M${P(38, 140)}L${P(62, 140)}L${P(51, 166)}ZM${P(38, 320)}L${P(62, 320)}L${P(51, 346)}Z`),

	// A sealed cargo crate.
	Store: plate('M64 10L110 34L110 90L64 116L18 90L18 34Z') + metal('M18 34L64 58L110 34M64 58L64 116', 4) + seam('M28 48L54 62L54 100L28 86ZM100 48L74 62L74 100L100 86Z')
		+ energy('M40 23L86 47L86 60L77 65L77 52L31 28Z') + energy('M36 70L46 75L46 83L36 78ZM92 70L82 75L82 83L92 78Z'),

	// Rising chevrons inside a gear.
	Upgrade: plate(gear(8, 45, 57)) + `<path d="${circle(64, 64, 33)}" fill="#07101F" stroke="url(#metal)" stroke-width="4"/>`
		+ hot('M64 34L88 58L88 70L64 47L40 70L40 58Z') + energy('M64 57L88 81L88 91L64 69L40 91L40 81Z'),

	Settings: plate(gear(8, 43, 57)) + seam(circle(64, 64, 37)) + metal(ring(6, 24, 30), 5) + energy(ring(6, 13, 30)) + around(8, '<circle cx="64" cy="19" r="2.2" fill="#36E5F2"/>'),

	// A sweep with contacts.
	Radar: plate(circle(64, 64, 54)) + seam(circle(64, 64, 38)) + seam(circle(64, 64, 21)) + seam('M64 14V114M14 64H114', 1.6)
		+ `<path d="M64 64L${P(49, 8)}A49 49 0 0 1 ${P(49, 74)}Z" fill="url(#energy)" opacity=".42"/>` + beam(`M64 64L${P(49, 74)}`, 3.5)
		+ energy(circle(84, 36, 5)) + hot(circle(43, 82, 5.5)) + hot(circle(37, 50, 3.5)) + around(4, metal('M64 4V14', 5)),

	// A locking reticle.
	Target: around(4, metal(arc(48, 14, 76), 6) + solid('M60 4H68L66 30H62Z')) + around(4, beam(arc(31, 20, 70), 3.5), 45)
		+ energy('M64 50L78 64L64 78L50 64Z') + '<path d="M64 57L71 64L64 71L57 64Z" fill="#07101F"/>' + around(4, energy('M64 36L68 42H60Z')),

	// An energy barrier: a faceted crest with a live hexagon grid.
	Shield: plate('M64 6L112 24L108 68C104 92 86 108 64 120C42 108 24 92 20 68L16 24Z', 5)
		+ `<clipPath id="sh"><path d="M64 19L100 32L97 67C93 85 80 97 64 106C48 97 35 85 31 67L28 32Z"/></clipPath><g clip-path="url(#sh)"><rect x="0" y="0" width="64" height="128" fill="#36E5F2" opacity=".30"/><rect x="64" y="0" width="64" height="128" fill="#36E5F2" opacity=".12"/>${[[64, 40], [43, 52], [85, 52], [64, 64], [43, 76], [85, 76], [64, 88], [43, 28], [85, 28]].map(([x, y]) => `<path transform="translate(${x - 64} ${y - 64})" d="${ring(6, 13.2, 30)}" fill="none" stroke="#7FF4FF" stroke-width="2"/>`).join('')}</g>`
		+ beam('M64 19L100 32L97 67C93 85 80 97 64 106C48 97 35 85 31 67L28 32Z', 3) + `<path transform="translate(0 0)" d="${ring(6, 11, 30)}" fill="url(#energy)" filter="url(#glow)"/>`,

	Missile: `<g transform="rotate(45 64 64)">${hot('M54 100L64 128L74 100Z')}${solid('M50 40C50 22 58 8 64 0C70 8 78 22 78 40L78 92L50 92Z')}<path d="M50 40H78V46H50ZM50 82H78V86H50Z" fill="#0A1428"/><path d="M64 4C69 11 75 22 77 34H51C53 22 59 11 64 4Z" fill="url(#plate)"/>${plate('M50 62L32 88L32 102L50 92ZM78 62L96 88L96 102L78 92Z', 3.5)}${plate('M54 92H74L71 102H57Z', 3)}${energy('M60 54H68V74H60Z')}</g>`,

	// A beam striking armour.
	Laser: `${solid('M8 8L26 12L38 24L24 38L12 26Z')}${energy('M27 33L33 27L88 76L76 88Z')}<path d="M31 31L80 80" stroke="#F2FFFF" stroke-width="4"/>`
		+ hot('M82 82L118 74L100 86L122 98L100 98L108 122L92 104L84 124L80 102L62 116L74 96Z') + `<path d="${circle(86, 88, 8)}" fill="#FFF7E0" filter="url(#glow)"/>` + seam('M100 58L112 46M110 62L120 56M58 100L46 112', 3),

	// A burst breaking out of a containment ring.
	Special: metal(arc(52, 200, 330), 6) + metal(arc(52, 20, 110), 6)
		+ hot('M112 10L86 54L110 58L80 70L92 98L66 80L50 116L50 82L14 96L40 68L18 50L48 54L44 24L64 46Z') + `<path d="M84 36L74 58L88 62L72 68L76 82L63 72L54 88L54 71L36 76L50 64L42 56L56 58L56 44L65 55Z" fill="#07101F"/>` + energy(circle(63, 65, 7)),

	Speed: solid('M54 16L84 64L54 112L38 112L64 64L38 16Z') + energy('M88 16L118 64L88 112L74 112L100 64L74 16Z') + beam('M8 40H36M2 64H42M8 88H36', 5),

	// Hull repair.
	Health: plate(ring(6, 56, 0)) + seam(ring(6, 45, 0)) + `<path d="M52 30H76V52H98V76H76V98H52V76H30V52H52Z" fill="#050B1A"/>` + energy('M55 33H73V55H95V73H73V95H55V73H33V55H55Z') + '<path d="M59 37H69V59H91V64H37V59H59Z" fill="#F2FFFF" opacity=".55"/>',

	// Overlapping plates.
	Armour: plate('M20 26L64 10L108 26L104 50L64 36L24 50Z') + plate('M23 56L64 42L105 56L99 80L64 66L29 80Z') + plate('M29 86L64 72L99 86L86 106L64 118L42 106Z')
		+ energy('M59 18H69V29L64 27L59 29ZM59 50H69V60L64 58L59 60Z') + energy('M64 84L74 91L64 106L54 91Z'),

	Energy: plate('M44 18H50V8H78V18H84L96 30V108L84 120H44L32 108V30Z') + seam('M41 34V104M87 34V104') + energy('M72 28L44 70H60L54 104L86 58H69Z'),

	// The coin: a cut gem with the game's V.
	Currency: plate(ring(8, 57, 22.5), 5) + seam(ring(8, 46, 22.5)) + hot('M30 38H48L64 74L80 38H98L70 98H58Z') + energy('M57 34H71L64 50Z'),

	Navigation: metal(arc(54, 25, 155), 5) + metal(arc(54, 205, 335), 5) + solid('M64 8L96 104L64 84Z') + plate('M64 8L32 104L64 84Z', 3) + energy('M64 34L73 72L64 66L55 72Z') + around(2, energy('M10 64L20 58V70Z')),

	Pause: solid('M34 20H54V108H34ZM74 20H94V108H74Z') + energy('M41 30H47V98H41ZM81 30H87V98H81Z'),

	Lock: metal('M42 60V40C42 12 86 12 86 40V60', 9) + plate('M26 56H102V104L92 114H36L26 104Z') + hot(circle(64, 80, 8)) + hot('M60 82H68L71 101H57Z'),
};

const svg = (w, h, body, extra = '') => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}"><defs>${defs}${extra}</defs>${body}</svg>`;

// Panels have cut corners at the top left and bottom right. They stretch in the middle only.
const cut = (w, h, c, m) => `M${m + c} ${m}H${w - m}V${h - m - c}L${w - m - c} ${h - m}H${m}V${m + c}Z`;
const both = (w, h, c, m) => `M${m + c} ${m}H${w - m - c}L${w - m} ${m + c}V${h - m - c}L${w - m - c} ${h - m}H${m + c}L${m} ${h - m - c}V${m + c}Z`;
const fill = (id, stops) => `<linearGradient id="${id}" x1="0" y1="0" x2="0" y2="1">${stops.map(([o, c, a]) => `<stop offset="${o}" stop-color="${c}" stop-opacity="${a}"/>`).join('')}</linearGradient>`;

function frame(shape, top, bottom, line, opts = {}) {
	const s = opts.size || 160, c = opts.cut || 26, m = 10, d = shape(s, s, c, m), inner = shape(s, s, c - 3, m + 6);
	return svg(s, s, `${opts.glow ? `<path d="${d}" fill="none" stroke="${line}" stroke-width="5" opacity=".7" filter="url(#glow)"/>` : ''}
		<path d="${d}" fill="url(#f)"/><path d="${d}" fill="none" stroke="#050B1A" stroke-width="6"/><path d="${d}" fill="none" stroke="${line}" stroke-width="${opts.width || 2.6}"/>
		<path d="${inner}" fill="none" stroke="${line}" stroke-opacity=".22" stroke-width="1.4"/>
		<path d="M${m} ${m + c + 22}V${m + c}L${m + c} ${m}H${m + c + 22}M${s - m} ${s - m - c - 22}V${s - m - c}L${s - m - c} ${s - m}H${s - m - c - 22}" fill="none" stroke="${opts.corner || '#D8FDFF'}" stroke-width="4"/>`, fill('f', [[0, ...top], [1, ...bottom]]));
}

const frames = {
	Panel: frame(cut, ['#14304E', 0.86], ['#070F20', 0.9], '#38CFC1'),
	PanelSoft: frame(cut, ['#0F2440', 0.62], ['#050B1A', 0.68], '#2E8FA6', { corner: '#7FE9F2', width: 1.8 }),
	PanelSelected: frame(cut, ['#1B5A74', 0.88], ['#0A1E36', 0.92], '#36E5F2', { glow: true }),
	PanelBoss: frame(both, ['#3A0F1C', 0.82], ['#12060F', 0.88], '#FF5A46', { corner: '#FFC1A8', cut: 20 }),
	Button: frame(both, ['#1D4A6A', 0.92], ['#0A1830', 0.95], '#38CFC1', { cut: 22 }),
	ButtonOff: frame(both, ['#1B2738', 0.8], ['#0B1220', 0.85], '#4B6072', { cut: 22, corner: '#7D90A3' }),
	ButtonMain: frame(both, ['#1FA3B8', 0.96], ['#0B3F63', 0.98], '#FFC45C', { cut: 26, glow: true, corner: '#FFF0C4', width: 5 }),
	Tab: frame(cut, ['#12283F', 0.88], ['#081222', 0.92], '#3B7F93', { cut: 18, corner: '#7FC6D6', width: 2 }),
	TabOn: frame(cut, ['#1F7F97', 0.94], ['#0D3B57', 0.96], '#36E5F2', { cut: 18, glow: true }),
	Bar: svg(96, 40, `<path d="M9 3H93L87 37H3Z" fill="#050B1A" fill-opacity=".86" stroke="#4FA6C4" stroke-opacity=".8" stroke-width="2"/>`),
	BarFill: svg(96, 40, `<path d="M9 3H93L87 37H3Z" fill="url(#f)"/><path d="M9 3H93L91 14H7Z" fill="#fff" opacity=".35"/>`, fill('f', [[0, '#ffffff', 1], [1, '#B8C4CC', 1]])),
	Portrait: svg(160, 160, `<path d="${cut(160, 160, 24, 5)}" fill="none" stroke="#050B1A" stroke-width="10"/><path d="${cut(160, 160, 24, 5)}" fill="none" stroke="url(#metal)" stroke-width="6"/><path d="${cut(160, 160, 22, 11)}" fill="none" stroke="#36E5F2" stroke-width="2" filter="url(#glow)"/>`),
	NameTab: svg(200, 64, `<path d="M26 4H196L174 60H4Z" fill="#050B1A"/><path d="M27 8H190L171 56H9Z" fill="url(#metal)"/><path d="M27 8H190L187 16H24Z" fill="#fff" opacity=".7"/>`),
};

const ticks = (r0, r1, n, w, colour, skip = 1) => Array.from({ length: n }, (_, i) => i % skip === 0 ? `<path transform="rotate(${i * 360 / n} 128 128)" d="M128 ${128 - r1}V${128 - r0}" stroke="${colour}" stroke-width="${w}"/>` : '').join('');
const disc = (line, top, bottom, glow) => svg(256, 256, `
	<circle cx="128" cy="128" r="112" fill="url(#f)"/><circle cx="128" cy="128" r="117" fill="none" stroke="#050B1A" stroke-width="12"/>
	<circle cx="128" cy="128" r="117" fill="none" stroke="url(#metal)" stroke-width="5"/>
	<circle cx="128" cy="128" r="104" fill="none" stroke="${line}" stroke-width="${glow ? 6 : 3.5}" filter="url(#glow)"/>
	${ticks(107, 113, 48, 2, line)}
	${[45, 135, 225, 315].map(a => `<path transform="rotate(${a} 128 128)" d="M108 9A120 120 0 0 1 148 9L144 22A107 107 0 0 0 112 22Z" fill="url(#metal)" stroke="#050B1A" stroke-width="2"/>`).join('')}
	<path d="M52 92A84 84 0 0 1 204 92A150 110 0 0 0 52 92Z" fill="#fff" opacity=".07"/>`,
	`<radialGradient id="f"><stop offset="0" stop-color="${top}" stop-opacity=".78"/><stop offset="1" stop-color="${bottom}" stop-opacity=".86"/></radialGradient>`);

const round = {
	Round: disc('#38CFC1', '#1C4C68', '#0A1428'),
	RoundOn: disc('#8FF6FF', '#2FA9BE', '#12405E', true),
	RoundHot: disc('#FFC45C', '#7A4A1E', '#2A1420', true),
	Stick: svg(320, 320, `<circle cx="160" cy="160" r="146" fill="url(#f)"/><circle cx="160" cy="160" r="149" fill="none" stroke="#050B1A" stroke-width="10"/><circle cx="160" cy="160" r="149" fill="none" stroke="url(#metal)" stroke-width="4" opacity=".9"/><circle cx="160" cy="160" r="136" fill="none" stroke="#38CFC1" stroke-width="2.5" filter="url(#glow)"/><circle cx="160" cy="160" r="84" fill="none" stroke="#38CFC1" stroke-opacity=".45" stroke-width="2" stroke-dasharray="4 7"/>
		${[0, 90, 180, 270].map(a => `<g transform="rotate(${a} 160 160)"><path d="M160 32L176 54H144Z" fill="url(#energy)" filter="url(#glow)"/></g>`).join('')}`, `<radialGradient id="f"><stop offset="0" stop-color="#12304C" stop-opacity=".25"/><stop offset=".7" stop-color="#0A1C34" stop-opacity=".5"/><stop offset="1" stop-color="#123A54" stop-opacity=".7"/></radialGradient>`),
	Knob: svg(160, 160, `<circle cx="80" cy="80" r="66" fill="url(#f)" stroke="#050B1A" stroke-width="8"/><circle cx="80" cy="80" r="66" fill="none" stroke="url(#metal)" stroke-width="4"/><circle cx="80" cy="80" r="55" fill="none" stroke="#36E5F2" stroke-width="3" filter="url(#glow)"/><path d="M36 62A48 48 0 0 1 124 62A80 56 0 0 0 36 62Z" fill="#fff" opacity=".16"/>`, `<radialGradient id="f"><stop offset="0" stop-color="#2C7E98" stop-opacity=".85"/><stop offset="1" stop-color="#0F2F4B" stop-opacity=".92"/></radialGradient>`),
};

// The logo: metal letters over a broken ring, cut by a streak of light, as on the reference menu.
const logo = svg(1100, 330, `
	<g fill="none" stroke-linecap="butt"><path d="M392 214A170 120 0 0 1 705 110M720 150A170 120 0 0 1 420 255" stroke="#438CFF" stroke-width="7" filter="url(#glow)"/><path d="M365 214A196 142 0 0 1 700 74" stroke="#36E5F2" stroke-width="2.5" opacity=".8"/></g>
	<path d="M300 306L800 22L560 188Z" fill="#8FF6FF" opacity=".85" filter="url(#glow)"/>
	<g font-family="Orb" font-size="104" text-anchor="middle" letter-spacing="2"><text x="550" y="202" fill="#050B1A" stroke="#050B1A" stroke-width="18" stroke-linejoin="round">VOID BREAKER</text><text x="550" y="202" fill="url(#lg)" stroke="#D8FDFF" stroke-width="1.5">VOID BREAKER</text></g>
	<path d="M330 292L806 16L590 172Z" fill="#fff" opacity=".28"/>`,
	fill('lg', [[0, '#FFFFFF', 1], [0.42, '#BFE9FA', 1], [0.52, '#3FA4D8', 1], [0.75, '#7FE0F6', 1], [1, '#D8FDFF', 1]]));

// The comic banner from the reference bridge scene.
const star = (x, y, r, t) => `<path transform="translate(${x} ${y}) rotate(${t}) scale(${r})" d="M0-1L.27-.33L.98-.3L.42.13L.6.82L0 .42L-.6.82L-.42.13L-.98-.3L-.27-.33Z" fill="#FFC93C" stroke="#050B1A" stroke-width=".16" stroke-linejoin="round"/>`;
const banner = (text, a, b) => svg(1200, 250, `
	<g opacity=".9">${Array.from({ length: 13 }, (_, i) => `<path d="M${20 + (i * 37) % 90} ${60 + i * 11}H${1180 - (i * 53) % 110}" stroke="#36B8F2" stroke-width="${1 + i % 3}"/>`).join('')}</g>
	<path d="M116 46L1090 14L1050 204L84 226Z" fill="#050B1A"/><path d="M128 56L1076 25L1041 194L98 214Z" fill="#F7F8FA"/>
	<clipPath id="bn"><path d="M128 56L1076 25L1041 194L98 214Z"/></clipPath><g clip-path="url(#bn)">${Array.from({ length: 420 }, (_, i) => { const x = 110 + (i % 60) * 16.5, y = 30 + Math.floor(i / 60) * 28 + (i % 2) * 14, k = Math.abs(x - 580) / 470; return k > 0.45 ? `<circle cx="${x}" cy="${y}" r="${(k - 0.4) * 7}" fill="#B9C7D6"/>` : ''; }).join('')}</g>
	<g transform="rotate(-1.9 590 130)" font-family="Exo" font-size="112" text-anchor="middle"><text x="590" y="162" fill="#050B1A" stroke="#050B1A" stroke-width="20" stroke-linejoin="round" textLength="880" lengthAdjust="spacingAndGlyphs">${text}</text><text x="590" y="162" fill="url(#bg)" textLength="880" lengthAdjust="spacingAndGlyphs">${text}</text></g>
	${star(130, 46, 30, -12)}${star(1078, 34, 36, 14)}${star(1050, 200, 26, 8)}${star(100, 216, 22, -20)}`, fill('bg', [[0, a, 1], [0.35, a, 1], [1, b, 1]]));

const jobs = [];
for (const [name, body] of Object.entries(icons)) jobs.push(['Icon_' + name, svg(128, 128, body), 2]);
// Stretching frames are drawn at 3/4 size, which makes their corners 45 units on a 1080-high screen.
for (const [name, body] of Object.entries(frames)) jobs.push([name, body, 0.75]);
for (const [name, body] of Object.entries(round)) jobs.push([name, body, 1]);
jobs.push(['Logo', logo, 1], ['BannerWon', banner('MISSION ACCOMPLISHED', '#FFD65C', '#FF8A1E'), 1], ['BannerLost', banner('SHIP DESTROYED', '#FF8C7A', '#D2202C'), 1]);

(async () => {
	fs.mkdirSync(OUT, { recursive: true });
	const browser = await chromium.launch();
	const font = (family, file) => `@font-face{font-family:${family};src:url(data:font/ttf;base64,${fs.readFileSync(path.join(FONTS, file)).toString('base64')})}`;
	const css = font('Orb', 'Orbitron-Black.ttf') + font('Exo', 'Exo2-BlackItalic.ttf');
	for (const scale of [0.75, 1, 2]) {
		const page = await browser.newPage({ deviceScaleFactor: scale });
		for (const [name, body] of jobs.filter(j => j[2] === scale)) {
			await page.setContent(`<style>${css}body{margin:0;background:transparent}svg{display:block}</style>${body}`);
			await page.evaluate(() => document.fonts.ready);
			await page.locator('svg').screenshot({ path: path.join(OUT, name + '.png'), omitBackground: true });
		}
	}
	await browser.close();
	console.log(`${jobs.length} pictures written to ${OUT}`);
})();
