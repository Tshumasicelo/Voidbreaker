// Opens the app with the test rules in a pretend phone, runs a test on it and closes everything.
const http = require('http'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg', '.wasm': 'application/wasm', '.ogg': 'audio/ogg', '.ttf': 'font/ttf' };
const root = path.join(__dirname, '..', 'www');
exports.serve = (test, viewport) => {
	const server = http.createServer((q, s) => {
		let file = path.join(root, q.url.split('?')[0].replace(/\/$/, '/index.html'));
		if (/rules\.(js|wasm)$/.test(file)) file = path.join(__dirname, 'build', path.basename(file));
		if (process.env.APP && file.endsWith('app.js')) file = process.env.APP;
		if (!fs.existsSync(file)) return s.writeHead(404).end();
		s.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
		fs.createReadStream(file).pipe(s);
	});
	server.listen(0, '127.0.0.1', async () => {
		const browser = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] });
		const page = await browser.newPage({ viewport, deviceScaleFactor: 1, hasTouch: true, isMobile: true });
		let bad = 0;
		page.on('pageerror', e => { bad++; console.log('PAGE ERROR', e.message); });
		page.on('console', m => { if (m.type() === 'error' && !/favicon|404/.test(m.text())) { bad++; console.log(m.text().slice(0, 600)); } });
		try { bad += await test(page, `http://127.0.0.1:${server.address().port}/index.html`); } catch (error) { bad++; console.log('FAILED', error.message); }
		console.log(bad ? `${bad} FAILED` : 'ALL PASSED');
		await browser.close(); server.close(); process.exit(bad ? 1 : 0);
	});
};
