import { mkdir, writeFile, readFile } from 'node:fs/promises';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { launchBrowser, observeHUD, enterTemple, press } from './browser.mjs';

const base = process.env.TEST_URL || 'http://127.0.0.1:8080/';
const browser = await launchBrowser();
const page = await browser.newPage({ viewport: { width: 998, height: 1040 }, deviceScaleFactor: 1 });
await observeHUD(page);
await mkdir(new URL('../public/media/', import.meta.url), { recursive: true });
const destination = new URL('../public/media/', import.meta.url);
try {
  await page.goto(new URL('demo.html', base).href);
  await page.waitForFunction(() => document.querySelector('#status').textContent.startsWith('Ready'), null, { timeout: 90000 });
  await page.waitForTimeout(1500);
  await page.locator('#stage').screenshot({ path: fileURLToPath(new URL('approach.jpg', destination)), type: 'jpeg', quality: 90 });
  await enterTemple(page);
  await page.locator('#stage').screenshot({ path: fileURLToPath(new URL('chamber.jpg', destination)), type: 'jpeg', quality: 90 });
  await page.evaluate(() => {
    const stream = document.querySelector('#canvas').captureStream(24);
    const recorder = new MediaRecorder(stream, { mimeType: 'video/webm;codecs=vp9', videoBitsPerSecond: 1800000 });
    const chunks = [];
    window.__recording = new Promise(resolve => { recorder.ondataavailable = event => chunks.push(event.data); recorder.onstop = async () => { stream.getTracks().forEach(track => track.stop()); resolve(Array.from(new Uint8Array(await new Blob(chunks).arrayBuffer()))); }; });
    recorder.start(); setTimeout(() => recorder.stop(), 18000);
  });
  for (let i = 0; i < 12; i++) { await press(page, 'w'); await page.waitForTimeout(160); }
  await page.waitForTimeout(1800);
  await page.locator('#stage').screenshot({ path: fileURLToPath(new URL('relic.jpg', destination)), type: 'jpeg', quality: 90 });
  await page.waitForTimeout(4000);
  await press(page, 'ArrowLeft', 3); await page.waitForTimeout(2200); await press(page, 'ArrowRight', 6);
  const recording = await page.evaluate(() => window.__recording);
  await writeFile(new URL('expedition.webm', destination), Buffer.from(recording));
  const duration = await page.evaluate(bytes => new Promise(resolve => {
    const clip = document.createElement('video');
    const url = URL.createObjectURL(new Blob([new Uint8Array(bytes)], { type: 'video/webm' }));
    clip.onloadedmetadata = () => { const duration = clip.duration; URL.revokeObjectURL(url); resolve(Number.isFinite(duration) ? duration : null); };
    clip.src = url;
  }), recording);
  if (duration) {
    const index = new URL('../index.html', import.meta.url);
    const html = await readFile(index, 'utf8');
    await writeFile(index, html.replace(/FIELD RECORDING \/ \d\d:\d\d/, `FIELD RECORDING / 00:${String(Math.floor(duration)).padStart(2, '0')}`));
  }
  await writeFile(new URL('provenance.json', destination), JSON.stringify({ captured_utc: new Date().toISOString(), source_commit: execFileSync('git', ['rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(), source: 'Original Emscripten C++ / GL4ES browser executable; screenshots include HUD, silent video captures the game canvas.', method: 'Normal keyboard movement and entrance interaction via Playwright; no game state modification.', recording_window_seconds: 18, duration_seconds: duration }, null, 2));
  console.log('Captured three real gameplay stills and a silent gameplay clip.');
} finally { await browser.close(); }
