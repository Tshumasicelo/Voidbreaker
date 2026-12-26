#!/usr/bin/env node
// Takes screenshots of chosen moments in a browser game. Needs Playwright with Chromium.
//
// node capture.js <folder> <page.html> <output folder> <moment> [moment ...]
//
// The page must set window.ready = true once loaded and offer window.frame(n), which draws moment n.
// Being able to draw any moment again is what makes "before" and "after" pictures comparable.
const http = require('http'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');

const [folder, page, out, ...moments] = process.argv.slice(2);
if (!moments.length) {
	console.error('Usage: node capture.js <folder> <page.html> <output folder> <moment> [moment ...]');
	process.exit(2);
}
const root = path.resolve(folder);
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg', '.wasm': 'application/wasm' };
const server = http.createServer((request, response) => {
	const file = path.join(root, decodeURIComponent(request.url.split('?')[0]));
	if (!file.startsWith(root + path.sep) || !fs.existsSync(file) || !fs.statSync(file).isFile()) {
		response.writeHead(404).end();
		return;
	}
	response.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
	fs.createReadStream(file).pipe(response);
});

server.listen(0, '127.0.0.1', async () => {
	let failed = false;
	const browser = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] });
	try {
		const view = await browser.newPage({ viewport: { width: 1280, height: 720 } });
		view.on('pageerror', error => { failed = true; console.error('Page error:', error.message); });
		view.on('console', message => message.type() === 'error' && console.error('Console:', message.text().slice(0, 500)));
		await view.goto(`http://127.0.0.1:${server.address().port}/${page}`);
		await view.waitForFunction('window.ready', undefined, { timeout: 60000 });
		fs.mkdirSync(out, { recursive: true });
		for (const moment of moments) {
			await view.evaluate(n => window.frame(n), Number(moment));
			const file = path.join(out, `moment_${String(moment).padStart(5, '0')}.png`);
			await view.screenshot({ path: file });
			console.log('wrote', file);
		}
	} catch (error) {
		failed = true;
		console.error(error.message);
	}
	await browser.close();
	server.close();
	process.exit(failed ? 1 : 0);
});
