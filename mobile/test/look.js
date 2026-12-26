// Opens the phone app in a pretend phone and takes pictures. node test/look.js <output folder> <scene> [scene ...]
// Scenes: film:<second>, hangar, tab:<NAME>, graphics:<smooth, normal or ultra>, mission:<number>:<seconds, talk, mini or boss>. Needs the test build: bash test/build.sh
const http = require('http'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');
const [out, ...scenes] = process.argv.slice(2), root = path.join(__dirname, '..', 'www');
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg', '.wasm': 'application/wasm', '.ogg': 'audio/ogg', '.ttf': 'font/ttf' };
const server = http.createServer((q, s) => { let f = path.join(root, decodeURIComponent(q.url.split('?')[0]).replace(/\/$/, '/index.html')); if (/rules\.(js|wasm)$/.test(f)) f = path.join(__dirname, 'build', path.basename(f)); if (!fs.existsSync(f)) return s.writeHead(404).end(); s.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream' }); fs.createReadStream(f).pipe(s); });
server.listen(0, '127.0.0.1', async () => {
	const browser = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--autoplay-policy=no-user-gesture-required'] });
	const page = await browser.newPage({ viewport: { width: 915, height: 412 }, deviceScaleFactor: +process.env.SHARP || 1.5, hasTouch: true, isMobile: true });
	let bad = 0, opened = 0;
	page.on('pageerror', e => { bad++; console.log('PAGE ERROR', e.message.slice(0, 400)); });
	page.on('console', m => { if (['error', 'warning'].includes(m.type()) && !/GPU stall|AudioContext|swiftshader|parallel_shader/i.test(m.text())) { if (bad++ < 6) console.log(m.type(), m.text().slice(0, 700)); } });
	await page.addInitScript(() => { globalThis.HOLD = true; let n = 7; Math.random = () => (n = (n * 16807) % 2147483647) / 2147483647; }); // The same luck every time, so that pictures can be compared.
	fs.mkdirSync(out, { recursive: true });
	const needsFilm = scenes.some(s => s.startsWith('film'));
	await page.goto(`http://127.0.0.1:${server.address().port}/index.html${needsFilm ? '' : '?hangar'}`);
	const mode = name => page.waitForFunction(n => globalThis.game?.mode === n, name, { timeout: 90000 });
	try {
		await mode(needsFilm ? 'film' : 'hangar');
		for (const scene of scenes) {
			const [kind, a, b, cheat] = scene.split(':');
			if (kind === 'film') await page.evaluate(t => { game.filmTime = t; game.advance(0.001); }, +a);
			else if (kind === 'hangar') { if (needsFilm) { await page.evaluate(() => { game.filmTime = 1e9; game.advance(0.01); }); await mode('hangar'); } await page.evaluate(() => { for (let i = 0; i < 3; i++) game.advance(0.05); }); }
			else if (kind === 'tab') { await page.evaluate(n => { document.querySelector(`[data-do="tab:${n}"]`).click(); game.advance(0.02); }, a); }
			else if (kind === 'graphics') { await page.evaluate(n => { game.rules.graphics(n); game.applySettings(); }, a); console.log(await page.evaluate(() => game.engine.report)); continue; }
			else if (kind === 'mission') {
				if (+a > 1 && !opened) opened = await page.evaluate(() => { const n = game.rules.call('open_all', 'number'); game.rules.save(); return n; });
				await page.evaluate(n => { game.play(n); }, +a);
				await mode('mission');
				// Ends in the waves after some seconds, or at a boss: talk, mini or boss.
				const stop = { talk: 1, mini: 2, boss: 3 }[b] || 0;
				console.log(scene, await page.evaluate(([seconds, stop]) => {
					game.rules.call('bot', null, ['number', 'number'], [seconds, stop]);
					let most = 0;
					for (let i = 0; i < 24; i++) { if (!stop || stop > 1) game.rules.call('bot', null, ['number', 'number'], [1 / 60, 0]); const t = performance.now(); game.advance(1 / 60); most = Math.max(most, performance.now() - t); }
					const info = game.engine.renderer.info; info.autoReset = false; info.reset(); game.advance(1 / 60); const { calls, triangles } = info.render; info.autoReset = true;
					return JSON.stringify({ calls, triangles, textures: info.memory.textures, geometries: info.memory.geometries, stage: lastFrame.st, wave: lastFrame.w, enemies: lastFrame.e.length, shots: lastFrame.s.length, boss: lastFrame.b?.n });
				}, [stop ? 900 : +b, stop]));
			}
			await page.waitForTimeout(250);
			const file = path.join(out, scene.replace(/[:.]/g, '_') + '.png');
			await page.screenshot({ path: file });
			console.log('wrote', file);
		}
	} catch (error) { bad++; console.log('FAILED', error.message.slice(0, 600), await page.evaluate(() => document.getElementById('note')?.textContent).catch(() => '')); await page.screenshot({ path: path.join(out, 'failed.png') }); }
	await browser.close(); server.close(); process.exit(bad ? 1 : 0);
});
