// Looks for white flashes: plays each mission in Ultra and measures how bright the picture is. node test/glare.js <mission> [mission ...]
const { serve } = require('./serve.js');
serve(async (page, address) => {
	await page.addInitScript(() => { globalThis.HOLD = true; let n = 11; Math.random = () => (n = (n * 16807) % 2147483647) / 2147483647; });
	await page.goto(address + '?hangar');
	const mode = m => page.waitForFunction(n => globalThis.game?.mode === n, m, { timeout: 60000 });
	await mode('hangar');
	await page.evaluate(() => { game.rules.graphics('ultra'); game.applySettings(); game.rules.call('open_all', 'number'); });
	let bad = 0;
	for (const number of process.argv.slice(2).map(Number)) {
		await page.evaluate(n => { game.play(n); }, number);
		await mode('mission');
		const found = await page.evaluate(() => {
			const small = document.createElement('canvas'), W = small.width = 64, H = small.height = 32, pen = small.getContext('2d', { willReadFrequently: true });
			let most = 0, white = 0, at = 0, seen = 0, sum = 0;
			for (let i = 0; i < 70 && game.mode === 'mission'; i++) {
				game.rules.call('bot', null, ['number', 'number'], [1.7, 0]);
				if (game.rules.frame().st >= 6) break;
				for (let k = 0; k < 2; k++) game.advance(1 / 60);
				pen.drawImage(game.engine.renderer.domElement, 0, 0, W, H);
				const dots = pen.getImageData(0, 0, W, H).data;
				let light = 0, blown = 0;
				for (let k = 0; k < dots.length; k += 4) { const v = Math.min(dots[k], dots[k + 1], dots[k + 2]); light += v; if (v > 200) blown++; }
				light /= W * H * 255; blown /= W * H; seen++; sum += light;
				if (blown > white) { white = blown; at = i; }
				most = Math.max(most, light);
			}
			return { pictures: seen, average: +(sum / seen).toFixed(3), brightest: +most.toFixed(3), white: +white.toFixed(3), at };
		});
		// Large white areas hide enemies.
		const good = found.white < 0.05 && found.brightest < 0.3 && found.pictures > 20;
		if (!good) bad++;
		console.log(good ? 'ok    ' : 'FAILED', 'mission', number, JSON.stringify(found));
		await page.evaluate(() => game.openHangar()); await mode('hangar');
	}
	return bad;
}, { width: 600, height: 270 });
