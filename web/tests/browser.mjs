import { chromium } from '@playwright/test';
import { existsSync } from 'node:fs';

export async function launchBrowser(extraArgs = []) {
  const executablePath = process.env.BROWSER_PATH || [
    'C:/Program Files/Google/Chrome/Application/chrome.exe',
    'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
  ].find(existsSync);
  return chromium.launch({ executablePath, headless: true, args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', ...extraArgs] });
}

export async function observeHUD(page) {
  await page.addInitScript(() => {
    window.__gameHUD = '';
    window.__gameFrames = 0;
    const clear = CanvasRenderingContext2D.prototype.clearRect;
    const text = CanvasRenderingContext2D.prototype.fillText;
    CanvasRenderingContext2D.prototype.clearRect = function (...args) { if (this.canvas.id === 'text-overlay') { window.__gameHUD = ''; window.__gameFrames++; } return clear.apply(this, args); };
    CanvasRenderingContext2D.prototype.fillText = function (...args) { if (this.canvas.id === 'text-overlay') window.__gameHUD += args[0]; return text.apply(this, args); };
  });
}

export async function press(page, key, count = 1) {
  for (let i = 0; i < count; i++) await page.keyboard.press(key);
}

// Exercise the real input handlers, rather than modifying C++ memory or game state.
export async function enterTemple(page) {
  await page.locator('#canvas').focus();
  await press(page, 'w', 54);
  await press(page, 'd', 6);
  await press(page, 'e');
  await page.waitForFunction(() => window.__gameHUD.includes('Entrance lock') && window.__gameHUD.includes('WAVE'));
  await press(page, 'Space'); await press(page, 'ArrowRight'); await press(page, 'ArrowDown'); await press(page, 'Enter');
  await page.waitForFunction(() => window.__gameHUD.includes('seal is released'));
  await press(page, 'Backspace');
  await press(page, 'a', 6); await press(page, 'w', 4); await press(page, 'e');
  await page.waitForFunction(() => window.__gameHUD.includes('Inner chamber'), null, { timeout: 20000 });
  await page.waitForTimeout(1800);
}
