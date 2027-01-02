import assert from 'node:assert/strict';
import { createServer } from 'node:http';
import { readFile, writeFile, mkdir, readdir, stat } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';
import { launchBrowser, observeHUD, enterTemple, press } from './browser.mjs';

const web = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const build = path.resolve(process.env.BUILD_PATH || path.join(web, '../build-web'));
const output = path.join(web, 'test-results');
await mkdir(output, { recursive: true });
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.wasm': 'application/wasm', '.jpg': 'image/jpeg', '.webm': 'video/webm', '.svg': 'image/svg+xml', '.json': 'application/json', '.woff': 'font/woff', '.woff2': 'font/woff2' };
// Serve under a project subpath to catch absolute-URL bugs before GitHub Pages.
const prefix = '/The-Dimensional-Containment-Breach/';
const server = createServer(async (req, res) => {
  try {
    const url = new URL(req.url, 'http://localhost');
    if (!url.pathname.startsWith(prefix)) { res.writeHead(404).end(); return; }
    const filename = path.resolve(build, decodeURIComponent(url.pathname.slice(prefix.length)) || 'index.html');
    if (!filename.startsWith(build + path.sep) && filename !== path.join(build, 'index.html')) { res.writeHead(403).end(); return; }
    const bytes = await readFile(filename); res.setHeader('Content-Type', types[path.extname(filename)] || 'application/octet-stream'); res.end(bytes);
  } catch { res.writeHead(404).end(); }
});
await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
const base = `http://127.0.0.1:${server.address().port}${prefix}`;
const checks = [];
const browsers = [];
const check = (name, condition) => { assert.ok(condition, name); checks.push(name); console.log(`PASS ${name}`); };
const hash = bytes => createHash('sha256').update(bytes).digest('hex');
try {
  const browser = await launchBrowser(); browsers.push(browser);
  const page = await browser.newPage({ viewport: { width: 1440, height: 960 }, reducedMotion: 'reduce' });
  const errors = [], failed = [], requests = [];
  page.on('pageerror', error => errors.push(error.message));
  page.on('response', response => { if (response.url().startsWith(base) && response.status() >= 400) failed.push(response.url()); });
  page.on('request', request => requests.push(request.url()));
  await page.goto(base);
  await page.waitForFunction(() => document.documentElement.classList.contains('webgl-ready'));
  await page.screenshot({ path: path.join(output, 'desktop-hero.png') });
  check('Desktop Three.js context and six chapters load', await page.locator('.chapter').count() === 6);
  check('Reduced motion starts paused', await page.locator('#motion-toggle').getAttribute('aria-pressed') === 'true');
  check('Showcase does not request the game payload', !requests.some(url => /demo\.(js|wasm|data)/.test(url)));
  await page.locator('#relic').scrollIntoViewIfNeeded();
  await page.locator('#rotate-right').click();
  check('Relic button updates accessible rotation', await page.locator('#relic-drag').getAttribute('aria-valuenow') !== '0');
  await page.locator('#reset-relic').click();
  await page.locator('#relic-drag').focus(); await page.keyboard.press('ArrowLeft');
  check('Relic supports keyboard inspection', Number(await page.locator('#relic-drag').getAttribute('aria-valuenow')) < 0);
  const bounds = await page.locator('#relic-drag').boundingBox();
  await page.mouse.move(bounds.x + bounds.width / 2, bounds.y + bounds.height / 2); await page.mouse.down(); await page.mouse.move(bounds.x + bounds.width / 2 + 100, bounds.y + bounds.height / 2, { steps: 8 }); await page.mouse.up();
  check('Relic supports pointer dragging', Number(await page.locator('#relic-drag').getAttribute('aria-valuenow')) > 0);
  await page.screenshot({ path: path.join(output, 'desktop-relic.png') });
  await page.locator('.engine-preview').scrollIntoViewIfNeeded(); await page.waitForTimeout(150);
  const previewBounds = await page.locator('.engine-preview').boundingBox();
  const geometryClip = { x: previewBounds.x + 20, y: previewBounds.y + 80, width: previewBounds.width - 40, height: previewBounds.height - 140 };
  const solid = await page.screenshot({ clip: geometryClip });
  await page.locator('#wire-mode').click(); await page.waitForTimeout(150);
  const wire = await page.screenshot({ clip: geometryClip });
  check('Wireframe visibly changes rendered geometry', hash(solid) !== hash(wire) && await page.locator('#wire-mode').getAttribute('aria-pressed') === 'true');
  await page.screenshot({ path: path.join(output, 'desktop-engine.png') });
  await page.getByText('Texture mapping', { exact: false }).first().click();
  check('Engine explanation expands', await page.locator('.engine-details details').nth(1).getAttribute('open') !== null);
  await page.locator('#play').scrollIntoViewIfNeeded();
  await page.locator('video').evaluate(video => { video.load(); });
  await page.waitForFunction(() => document.querySelector('video').readyState >= 1);
  check('Real gameplay trailer decodes without autoplay', await page.locator('video').evaluate(video => video.duration >= 14 && video.paused && !video.autoplay));
  await page.locator('video').evaluate(video => video.play()); await page.waitForTimeout(400);
  check('Trailer plays on request', await page.locator('video').evaluate(video => video.currentTime > 0));
  await page.locator('video').evaluate(video => video.pause());
  for (const width of [360, 390, 768]) {
    await page.setViewportSize({ width, height: 844 });
    await page.goto(base); await page.waitForFunction(() => document.documentElement.classList.contains('webgl-ready'));
    for (const chapter of ['entrance', 'relic', 'engine', 'play']) {
      await page.locator(`#${chapter}`).scrollIntoViewIfNeeded();
      check(`${width}px ${chapter} has no horizontal overflow`, await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
    }
    if (width === 390) {
      await page.goto(base); await page.waitForFunction(() => document.documentElement.classList.contains('webgl-ready')); await page.waitForTimeout(200);
      await page.screenshot({ path: path.join(output, 'mobile-hero.png') });
      await page.locator('#relic').evaluate(element => scrollTo({ top: element.offsetTop, behavior: 'instant' })); await page.waitForTimeout(250);
      await page.screenshot({ path: path.join(output, 'mobile-relic.png') });
    }
  }
  check('No showcase JS errors or missing local assets', !errors.length && !failed.length);
  const mobileContext = await browser.newContext({ viewport: { width: 390, height: 844 }, isMobile: true, hasTouch: true, reducedMotion: 'reduce' });
  const phone = await mobileContext.newPage();
  await phone.goto(base); await phone.waitForFunction(() => document.documentElement.classList.contains('webgl-ready'));
  await phone.locator('#relic').evaluate(element => scrollTo({ top: element.offsetTop, behavior: 'instant' })); await phone.waitForTimeout(200);
  await phone.locator('#rotate-right').tap();
  check('Touch device can inspect the relic using its controls', Number(await phone.locator('#relic-drag').getAttribute('aria-valuenow')) > 0);
  const touchBox = await phone.locator('#relic-drag').boundingBox();
  const touchClient = await mobileContext.newCDPSession(phone);
  const touchY = Math.min(760, touchBox.y + touchBox.height / 2), touchX = touchBox.x + 50;
  await touchClient.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x: touchX, y: touchY }] });
  for (let x = touchX; x <= touchX + 100; x += 20) await touchClient.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x, y: touchY }] });
  await touchClient.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  check('Touch device can drag the relic', Number(await phone.locator('#relic-drag').getAttribute('aria-valuenow')) > 30);
  await phone.locator('#play').evaluate(element => scrollTo({ top: element.offsetTop, behavior: 'instant' }));
  check('Mobile play section explains the keyboard requirement', await phone.locator('.mobile-note').isVisible());
  await mobileContext.close();
  const noGL = await launchBrowser(['--disable-webgl']); browsers.push(noGL);
  const fallbackPage = await noGL.newPage({ viewport: { width: 390, height: 844 } });
  await fallbackPage.goto(base); await fallbackPage.waitForFunction(() => document.documentElement.classList.contains('no-webgl'));
  await fallbackPage.screenshot({ path: path.join(output, 'webgl-unavailable.png') });
  check('WebGL failure exposes readable story and real capture', await fallbackPage.locator('#render-status').innerText().then(text => text.includes('UNAVAILABLE')) && await fallbackPage.locator('.world-fallback').evaluate(img => img.complete && img.naturalWidth > 0));
  await fallbackPage.locator('.gallery').scrollIntoViewIfNeeded();
  for (const image of await fallbackPage.locator('.gallery img').all()) {
    await image.scrollIntoViewIfNeeded();
    await image.evaluate(element => element.decode());
  }
  check('Fallback gallery loads all three gameplay screenshots', await fallbackPage.locator('.gallery img').evaluateAll(images => images.every(img => img.complete && img.naturalWidth > 0)));
  check('Unavailable 3D controls are disabled', await fallbackPage.locator('#wire-mode').isDisabled());
  await fallbackPage.goto(new URL('demo.html', base).href); await fallbackPage.waitForSelector('#fallback:not([hidden])', { timeout: 90000 });
  check('Game WebGL failure offers a working return to gallery', await fallbackPage.locator('#fallback a').getAttribute('href') === './index.html#gallery-title');
  const noJS = await browser.newContext({ javaScriptEnabled: false, viewport: { width: 390, height: 844 } });
  const staticPage = await noJS.newPage(); await staticPage.goto(base); await staticPage.locator('.gallery').scrollIntoViewIfNeeded();
  check('Story and gameplay gallery also work without JavaScript', await staticPage.locator('h1').isVisible() && await staticPage.locator('.gallery img').count() === 3);
  await noJS.close();
  await page.setViewportSize({ width: 1280, height: 900 }); await page.goto(base);
  await page.waitForFunction(() => document.documentElement.classList.contains('webgl-ready'));
  await page.locator('#showcase-canvas').evaluate(canvas => canvas.getContext('webgl2').getExtension('WEBGL_lose_context').loseContext());
  await page.waitForFunction(() => document.documentElement.classList.contains('no-webgl'));
  check('Lost graphics context switches to captured gameplay', await page.locator('#render-status').innerText().then(text => text.includes('context lost')));
  // Load and play the generated, unmodified C++ executable as a separate experience.
  const game = await browser.newPage({ viewport: { width: 998, height: 1040 } }); await observeHUD(game);
  const gameErrors = []; game.on('pageerror', error => gameErrors.push(error.message));
  await game.goto(new URL('demo.html', base).href);
  await game.waitForFunction(() => document.querySelector('#status').textContent.startsWith('Ready'), null, { timeout: 90000 });
  check('WASM runtime reaches Ready and renders the exterior HUD', await game.evaluate(() => window.__gameHUD.includes('Jungle approach')));
  check('Game retains its return-to-showcase link', await game.locator('.back').getAttribute('href') === './index.html#play');
  await game.waitForSelector('#loading[hidden]', { state: 'attached' });
  check('Ready game fills one screen without page scrolling', await game.evaluate(() => document.documentElement.scrollHeight === innerHeight && document.documentElement.scrollWidth === innerWidth));
  await game.locator('#pause').click();
  const frozenFrames = await game.evaluate(() => window.__gameFrames);
  await game.waitForTimeout(800);
  check('Pause stops the actual simulation loop', await game.evaluate(() => window.__gameFrames) === frozenFrames && await game.locator('#paused').isVisible());
  await game.locator('#resume').click();
  await game.waitForFunction(previous => window.__gameFrames > previous, frozenFrames);
  check('Play resumes rendering and keyboard focus', await game.locator('#canvas').evaluate(canvas => document.activeElement === canvas));
  await game.locator('#help').click();
  check('Controls can be reopened while paused', await game.locator('#control-details').getAttribute('open') !== null);
  await game.locator('#resume').click();
  await game.locator('#fullscreen').click();
  check('Fullscreen includes the game toolbar', await game.evaluate(() => document.fullscreenElement?.id === 'stage'));
  await game.locator('#fullscreen').click();
  check('Exit returns to the landing page', await game.locator('.toolbar a').getAttribute('href') === './index.html#play');
  await game.locator('#canvas').focus();
  const original = await game.locator('#stage').screenshot(); await press(game, 'Space'); await game.waitForTimeout(100); const wireGame = await game.locator('#stage').screenshot(); await press(game, 'Space');
  check('Original C++ wireframe control responds', hash(original) !== hash(wireGame));
  await enterTemple(game);
  check('Original movement, lock puzzle and temple transition work', await game.evaluate(() => window.__gameHUD.includes('Inner chamber')));
  await game.screenshot({ path: path.join(output, 'wasm-chamber.png') });
  await press(game, 'w', 12); await press(game, 'e');
  await game.waitForFunction(() => window.__gameHUD.includes('MASK ACQUIRED'), null, { timeout: 10000 });
  await game.waitForFunction(() => window.__gameHUD.includes('Doors locked'), null, { timeout: 15000 });
  check('Original mask collection starts the flood trap', await game.evaluate(() => window.__gameHUD.includes('Doors locked')));
  await game.screenshot({ path: path.join(output, 'wasm-trap.png') });
  await press(game, 'r'); await game.waitForFunction(() => window.__gameHUD.includes('Jungle approach'), null, { timeout: 15000 });
  check('Original restart returns to the jungle', true);
  check('No browser runtime errors during the gameplay smoke test', !gameErrors.length);
  const files = {};
  async function fingerprint(relative) {
    const filename = path.join(build, relative), info = await stat(filename);
    if (info.isDirectory()) for (const child of (await readdir(filename)).sort()) await fingerprint(`${relative}/${child}`);
    else files[relative] = hash(await readFile(filename));
  }
  for (const file of ['index.html', 'demo.html', 'demo.js', 'demo.wasm', 'demo.data', 'GL4ES-LICENSE.txt', 'THREE-LICENSE.txt', 'mark.svg', 'assets', 'media', 'textures', 'fonts']) await fingerprint(file);
  await writeFile(path.join(build, 'validation.json'), JSON.stringify({ status: 'passed', tested_utc: new Date().toISOString(), browser: await browser.version(), rendering: 'Chromium / SwiftShader WebGL; WebGL explicitly disabled in fallback run', checks, limitations: 'Gameplay smoke test covers entry, movement, lock submission, chamber, collection, flood start and restart; full escape and cross-browser playthrough not tested.', files }, null, 2));
  console.log(`Validated ${checks.length} checks; deployment hashes saved to build-web/validation.json.`);
} finally { await Promise.all(browsers.map(browser => browser.close())); server.close(); }
