// The game's real rules, compiled from the same C++ as the Unreal project.
export async function createRules() {
	const m = await globalThis.VoidRules({ locateFile: name => name });
	const files = ['bosses', 'combat', 'dialogue', 'economy', 'enemies', 'missions', 'pickups', 'ships', 'upgrades', 'weapons'], data = {};
	const call = (name, back, types = [], values = []) => m.ccall('vb_' + name, back, types, values);
	await Promise.all(files.map(async name => {
		const text = await (await fetch(`Data/${name}.json`)).text();
		data[name] = JSON.parse(text);
		call('file', null, ['string', 'string'], [name + '.json', text]);
	}));
	const problem = call('boot', 'string');
	if (problem) throw new Error(problem);
	const json = (name, types, values) => JSON.parse(call(name, 'string', types, values));
	const tick = m.cwrap('vb_tick', null, ['number', 'number', 'number', 'number']);

	// ---- Saving: a new copy is written first, and the one before it is kept ----
	const store = globalThis.localStorage;
	for (const slot of ['save', 'backup']) {
		const text = store?.getItem(slot);
		if (text && call('load', 'number', ['string'], [text])) break;
	}
	function save() {
		try {
			const old = store.getItem('save');
			if (old) store.setItem('backup', old);
			store.setItem('save', call('save', 'string'));
		} catch (error) { console.error('Could not save', error); }
	}
	return {
		data, save, tick, call,
		fresh: !store?.getItem('save'),
		profile: () => json('profile'),
		// The phone's own choice of picture. Smooth is part of the saved game that both versions share, Ultra is only for this app.
		graphics(choice) {
			const smooth = !!json('profile').set.Smooth;
			if (!choice) return smooth ? 'smooth' : store?.getItem('ultra') === '1' ? 'ultra' : 'normal';
			if (smooth !== (choice === 'smooth')) { call('act', 'number', ['string', 'string'], ['Switch', 'Smooth']); save(); }
			try { store.setItem('ultra', choice === 'ultra' ? '1' : '0'); } catch (error) { console.error('Could not save', error); }
			return choice;
		},
		act(what, name) { const worked = !!call('act', 'number', ['string', 'string'], [what, name]); if (worked) save(); return worked; },
		start: (number, seed) => !!call('start', 'number', ['number', 'number'], [number, seed]),
		frame: () => json('frame'), next: () => call('next'), skip: () => call('skip'),
		finish() { const result = json('finish'); save(); return result; },
		film: time => json('film', ['number'], [time]), filmTimes: () => json('film_times'),
		model: index => call('model', 'string', ['number'], [index]),
		points(count) { const from = call('points', 'number') >> 2; return m.HEAPF32.subarray(from, from + count); },
	};
}
