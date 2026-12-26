// Plays with real finger touches, several at once. node test/touch.js <output folder>
const http = require('http'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');
const out = process.argv[2], root = path.join(__dirname, '..', 'www');
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg', '.wasm': 'application/wasm', '.ogg': 'audio/ogg', '.ttf': 'font/ttf' };
const server = http.createServer((q, s) => { let f = path.join(root, q.url.split('?')[0].replace(/\/$/, '/index.html')); if (/rules\.(js|wasm)$/.test(f)) f = path.join(__dirname, 'build', path.basename(f)); if (!fs.existsSync(f)) return s.writeHead(404).end(); s.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream' }); fs.createReadStream(f).pipe(s); });
let bad = 0;
const check = (name, good, note = '') => { if (!good) bad++; console.log(good ? 'ok    ' : 'FAILED', name, note); };
server.listen(0, '127.0.0.1', async () => {
	const browser = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] });
	fs.mkdirSync(out, { recursive: true });
	for (const [name, width, height] of [['phone', 915, 412], ['tablet', 1024, 768]].filter(([n]) => !process.argv[3] || n === process.argv[3])) {
		const page = await browser.newPage({ viewport: { width, height }, deviceScaleFactor: 2.6, hasTouch: true, isMobile: true });
		page.on('pageerror', e => check(name + ' page error', false, e.message));
		await page.addInitScript(() => { globalThis.HOLD = true; });
		await page.goto(`http://127.0.0.1:${server.address().port}/index.html?hangar`);
		const mode = m => page.waitForFunction(n => globalThis.game?.mode === n, m, { timeout: 60000 });
		await mode('hangar');
		await page.evaluate(() => game.advance(0.02));
		await page.waitForTimeout(700);
		const fingers = await page.context().newCDPSession(page);
		const touch = (type, points) => fingers.send('Input.dispatchTouchEvent', { type, touchPoints: points.map(([x, y, id]) => ({ x, y, id })) });
		const middle = async selector => { const b = await page.locator(selector).boundingBox(); return [b.x + b.width / 2, b.y + b.height / 2]; };
		const tap = async selector => { const [x, y] = await middle(selector); await touch('touchStart', [[x, y, 1]]); await touch('touchEnd', []); await page.waitForTimeout(80); };

		await page.screenshot({ path: `${out}/${name}_hangar.png` });
		await tap('[data-do="tab:SETTINGS"]');
		check(name + ' settings open', await page.locator('text=GRAPHICS').isVisible());
		await tap('[data-do="tab:HANGAR"]');
		await tap('[data-do="play:1"]');
		await mode('mission');
		await page.evaluate(() => { game.advance(0.02); });
		await page.waitForTimeout(700);
		await page.screenshot({ path: `${out}/${name}_talk.png` });
		const first = await page.evaluate(() => lastFrame.l[2]);
		await tap('#next');
		await page.evaluate(() => game.advance(0.02));
		check(name + ' tap goes to the next line', await page.evaluate(t => lastFrame.l[2] !== t, first));
		await tap('#skip');
		await page.evaluate(() => { for (let i = 0; i < 40; i++) game.advance(1 / 60); });
		check(name + ' skip starts the fight', await page.evaluate(() => lastFrame.st === 1));

		// Left thumb pushes right, right thumb holds the roll button at the same time.
		const left = [width * 0.2, height * 0.7], [bx, by] = await middle('#buttons .rd:nth-child(5)'), [fx, fy] = await middle('#buttons .rd:nth-child(1)');
		await touch('touchStart', [[...left, 1]]);
		await touch('touchMove', [[left[0] + 60, left[1], 1]]);
		await touch('touchStart', [[left[0] + 60, left[1], 1], [bx, by, 2]]);
		const input = await page.evaluate(() => game.hud.input());
		check(name + ' two thumbs together', input[0] > 0.9 && Math.abs(input[1]) < 0.2 && input[2] === 16, JSON.stringify(input));
		const from = await page.evaluate(() => lastFrame.p[0]);
		await page.evaluate(() => { for (let i = 0; i < 12; i++) game.advance(1 / 60); });
		await page.screenshot({ path: `${out}/${name}_roll.png` });
		const now = await page.evaluate(() => [lastFrame.p[0], lastFrame.rl]);
		check(name + ' ship rolls to the right', now[0] - from > 60 && now[1] > 0, JSON.stringify([from, ...now]));
		// The browser's touch tool can only lift all fingers at once, so this one release is sent straight to the button.
		await page.evaluate(() => { const b = document.querySelector('#buttons .rd:nth-child(5)'); b.dispatchEvent(new PointerEvent('pointerup', { pointerId: 999, bubbles: true })); });
		check(name + ' lifting one thumb keeps the other', await page.evaluate(() => { const i = game.hud.input(); return i[2] === 0 && i[0] > 0.9; }));
		await touch('touchStart', [[left[0] + 60, left[1], 1], [fx, fy, 3]]);
		check(name + ' swaps to fire without letting go of the stick', await page.evaluate(() => { const i = game.hud.input(); return i[2] === 1 && i[0] > 0.9; }));
		await touch('touchEnd', []);
		check(name + ' everything lets go', await page.evaluate(() => game.hud.input().every(v => v === 0)), JSON.stringify(await page.evaluate(() => game.hud.input())));

		await tap('#pause');
		check(name + ' pause', await page.evaluate(() => game.mode === 'paused'));
		await page.screenshot({ path: `${out}/${name}_pause.png` });
		await tap('[data-do=resume]');
		check(name + ' resume', await page.evaluate(() => game.mode === 'mission'));
		check(name + ' back button pauses', await page.evaluate(() => game.back() && game.mode === 'paused' && game.back() && game.mode === 'mission'));

		await page.evaluate(() => { game.rules.call('bot', null, ['number', 'number'], [900, 0]); game.advance(0.02); });
		check(name + ' result screen', await page.evaluate(() => game.mode === 'over'));
		await page.waitForTimeout(100);
		await page.screenshot({ path: `${out}/${name}_result.png` });
		const saved = await page.evaluate(() => game.rules.profile());
		check(name + ' points and progress', saved.points > 5000 && saved.cleared === 1, `${saved.points} points`);
		await tap('[data-do=leave]');
		await mode('hangar');
		await tap('[data-do="tab:UPGRADES"]');
		await tap('[data-do="BuyUpgrade:LaserDamage"]');
		check(name + ' upgrade bought', await page.evaluate(() => game.rules.profile().upgrades[0].level === 1));
		await tap('[data-do="tab:SETTINGS"]'); await tap('[data-do="Switch:LeftHanded"]'); await tap('[data-do="graphics:smooth"]'); await tap('[data-do="graphics:ultra"]');
		await page.reload();
		await mode('hangar');
		check(name + ' everything is still there after a restart', await page.evaluate(([points]) => { const p = game.rules.profile(); return p.points === points - 800 && p.cleared === 1 && p.upgrades[0].level === 1 && p.set.LeftHanded === 1 && p.set.Smooth === 0 && game.engine.ultra; }, [saved.points]));
		// A phone that is too slow: Ultra gets softer step by step, then gives up its smooth edges. A fast one keeps everything.
		const steps = await page.evaluate(() => {
			const { engine } = game, seen = [];
			const note = () => { const line = engine.report.split(',')[1].trim() + (engine.edges ? ' smooth edges' : ''); if (seen[seen.length - 1] !== line) seen.push(line); };
			for (let i = 0; i < 1200; i++) { engine.pace(8.3); note(); }
			const fast = seen.length;
			for (let i = 0; i < 1200; i++) { engine.pace(40); note(); }
			return { fast, seen };
		});
		check(name + ' Ultra steps down on a slow phone only', steps.fast === 1 && steps.seen[0].includes('smooth edges') && steps.seen.length >= 3 && !steps.seen[steps.seen.length - 1].includes('edges'), steps.seen.join(' > '));
		await page.evaluate(() => { for (const n of ['normal', 'ultra', 'smooth', 'ultra']) { game.rules.graphics(n); game.applySettings(); game.advance(0.02); } });
		await page.evaluate(() => { game.play(2); }); await mode('mission');
		await page.evaluate(() => { game.rules.skip(); for (let i = 0; i < 30; i++) game.advance(1 / 60); });
		await page.waitForTimeout(700);
		await touch('touchStart', [[width * 0.8, height * 0.7, 1]]); await touch('touchMove', [[width * 0.8 + 60, height * 0.7, 1]]);
		check(name + ' left-handed stick', await page.evaluate(() => game.hud.input()[0] > 0.9), JSON.stringify(await page.evaluate(() => game.hud.input())));
		await page.screenshot({ path: `${out}/${name}_lefthanded.png` });
		await touch('touchEnd', []);
		await page.close();
	}
	console.log(bad ? `${bad} FAILED` : 'ALL PASSED');
	await browser.close(); server.close(); process.exit(bad ? 1 : 0);
});
