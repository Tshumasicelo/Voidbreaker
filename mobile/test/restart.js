// Leaves a mission at every kind of moment and starts one again. The player must always have either the controls or the talk on the screen.
const { serve } = require('./serve.js');
serve(async (page, address) => {
	await page.addInitScript(() => { globalThis.HOLD = true; });
	await page.goto(address + '?hangar');
	const mode = m => page.waitForFunction(n => globalThis.game?.mode === n, m, { timeout: 30000 });
	const click = what => page.evaluate(w => document.querySelector(`#over [data-do=${w}], #menu [data-do="${w}"]`).click(), what);
	await mode('hangar');
	await page.evaluate(() => { game.rules.call('open_all', 'number'); });
	const look = () => page.evaluate(() => {
		game.advance(1 / 60);
		const seen = id => { const box = document.getElementById(id); return !!box && box.getClientRects().length > 0; };
		return { talking: !!(lastFrame.l && lastFrame.l[0]), stage: lastFrame.st, talk: seen('talk'), next: seen('next'), stick: seen('stickzone'), buttons: seen('buttons'), pause: seen('pause'), hud: seen('hud') };
	});
	let bad = 0;
	const check = (name, s) => {
		const good = s.talking ? s.talk && s.next && !s.stick : s.stage >= 8 || (!s.talk && s.stick && s.buttons && s.pause);
		if (!good) bad++;
		console.log(good ? 'ok    ' : 'FAILED', name, good ? '' : JSON.stringify(s));
	};
	const begin = async () => { await page.evaluate(() => { game.play(1); }); await mode('mission'); };
	const until = { briefing: () => {}, fight: () => { game.rules.skip(); for (let i = 0; i < 30; i++) game.advance(1 / 60); }, 'boss talk': () => { game.rules.skip(); game.rules.call('bot', null, ['number', 'number'], [900, 1]); game.advance(1 / 60); }, result: () => { game.rules.call('bot', null, ['number', 'number'], [900, 0]); game.advance(1 / 60); } };
	for (const [moment, go] of Object.entries(until)) {
		for (const way of ['again', 'leave']) {
			await begin();
			await page.evaluate(`(${go})()`);
			check(`${moment}, before`, await look());
			await page.evaluate(() => { if (game.mode === 'mission') game.back(); });
			await click(way);
			if (way === 'leave') { await mode('hangar'); await begin(); } else { await page.waitForFunction(() => game.mode === 'mission', null, { timeout: 30000 }); }
			check(`${moment}, ${way === 'again' ? 'started again' : 'by way of the hangar'}`, await look());
			await page.evaluate(until.fight);
			check(`${moment}, then the fight`, await look());
			await page.evaluate(() => game.openHangar()); await mode('hangar');
		}
	}
	return bad;
}, { width: 600, height: 270 });
