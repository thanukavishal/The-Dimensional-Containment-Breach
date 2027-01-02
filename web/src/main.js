const root = document.documentElement;
const status = document.querySelector('#render-status');
const motionButton = document.querySelector('#motion-toggle');
const reducedMotion = matchMedia('(prefers-reduced-motion: reduce)');
let paused = reducedMotion.matches;
let showcase;
let failed = false;
let angle = 0;
const motionAllowed = () => !paused;
const updateMotionButton = () => {
  root.classList.toggle('motion-paused', paused);
  motionButton.setAttribute('aria-pressed', String(paused));
  motionButton.innerHTML = paused ? 'Resume motion <span>▷</span>' : 'Pause motion <span>Ⅱ</span>';
};
updateMotionButton();
motionButton.addEventListener('click', () => { paused = !paused; updateMotionButton(); });
reducedMotion.addEventListener('change', event => { paused = event.matches; updateMotionButton(); });
const fallback = (message = 'WEBGL UNAVAILABLE · REAL GAMEPLAY GALLERY BELOW') => {
  failed = true; root.classList.remove('webgl-ready'); root.classList.add('no-webgl');
  status.textContent = message;
  document.querySelector('#geometry-caption').textContent = 'Original C++ gameplay capture · Interactive rendering unavailable';
  document.querySelector('.preview-label').textContent = 'ORIGINAL GAMEPLAY CAPTURE';
  document.querySelector('.inspection-hint').textContent = 'Interactive model unavailable · See the real relic in the gallery below';
  document.querySelector('#relic-drag').removeAttribute('tabindex');
  for (const id of ['solid-mode', 'wire-mode', 'rotate-left', 'rotate-right', 'reset-relic', 'motion-toggle']) document.getElementById(id).disabled = true;
};
const stops = [...document.querySelectorAll('#entrance, #approach, #temple, #relic, #breach')];
const chapters = [...document.querySelectorAll('.chapter')];
const links = [...document.querySelectorAll('.chapter-rail a')];
const fallbackImage = document.querySelector('.world-fallback');
let lastImage = 'approach';
let scheduled = false;
function updateScroll() {
  scheduled = false;
  const y = scrollY;
  let progress = 0;
  for (let i = 0; i < stops.length - 1; i++) {
    const start = stops[i].offsetTop, end = stops[i + 1].offsetTop;
    if (y >= start) progress = i + Math.min(1, (y - start) / (end - start));
  }
  showcase?.setProgress(progress);
  const engineBounds = document.querySelector('.engine-preview').getBoundingClientRect();
  root.classList.toggle('engine-view', engineBounds.bottom > 0 && engineBounds.top < innerHeight);
  let active = -1;
  chapters.forEach((section, i) => { if (section.getBoundingClientRect().top < innerHeight * .55) active = i; });
  root.classList.toggle('relic-view', active === 2);
  links.forEach((link, i) => { link.classList.toggle('active', i === active); if (i === active) link.setAttribute('aria-current', 'step'); else link.removeAttribute('aria-current'); });
  if (failed) {
    const image = active === 1 ? 'chamber' : active >= 2 && active <= 4 ? 'relic' : 'approach';
    if (image !== lastImage) { fallbackImage.src = new URL(`media/${image}.jpg`, document.baseURI).href; lastImage = image; }
  }
}
const scheduleScroll = () => { if (!scheduled) { scheduled = true; requestAnimationFrame(updateScroll); } };
addEventListener('scroll', scheduleScroll, { passive: true });
addEventListener('resize', scheduleScroll, { passive: true });
// Enhancement is optional: the HTML story, links and captured gameplay load first.
try {
  const { createShowcase } = await import('./scene.js');
  showcase = createShowcase(document.querySelector('#showcase-canvas'), fallback, motionAllowed);
  root.classList.add('webgl-ready');
  status.textContent = 'THREE.JS SHOWCASE RECREATION · ORIGINAL GAMEPLAY BELOW';
} catch (error) { console.info('Using captured gameplay fallback:', error.message); fallback(); }
updateScroll();

const slider = document.querySelector('#relic-drag');
function setAngle(value) {
  angle = ((value + Math.PI * 3) % (Math.PI * 2)) - Math.PI;
  showcase?.setAngle(angle);
  const degrees = Math.round(angle * 180 / Math.PI);
  slider.setAttribute('aria-valuenow', degrees); slider.setAttribute('aria-valuetext', `${degrees} degrees`);
}
let pointerStart = null;
slider.addEventListener('pointerdown', event => { if (failed) return; pointerStart = { x: event.clientX, angle }; slider.setPointerCapture(event.pointerId); });
slider.addEventListener('pointermove', event => { if (pointerStart) setAngle(pointerStart.angle + (event.clientX - pointerStart.x) * .009); });
slider.addEventListener('pointerup', () => { pointerStart = null; });
slider.addEventListener('pointercancel', () => { pointerStart = null; });
slider.addEventListener('keydown', event => { if (event.key === 'ArrowLeft' || event.key === 'ArrowRight') { event.preventDefault(); setAngle(angle + (event.key === 'ArrowRight' ? .2 : -.2)); } if (event.key === 'Home') setAngle(0); });
document.querySelector('#rotate-left').addEventListener('click', () => setAngle(angle - .3));
document.querySelector('#rotate-right').addEventListener('click', () => setAngle(angle + .3));
document.querySelector('#reset-relic').addEventListener('click', () => setAngle(0));
for (const [id, wireframe] of [['solid-mode', false], ['wire-mode', true]]) {
  document.getElementById(id).addEventListener('click', () => {
    showcase?.setWireframe(wireframe);
    for (const button of document.querySelectorAll('.mode-switch button')) { const selected = button.id === id; button.classList.toggle('selected', selected); button.setAttribute('aria-pressed', selected); }
    document.querySelector('#geometry-caption').textContent = wireframe ? 'Wireframe · The mesh beneath the materials' : 'Procedural mask + dual-axis astrolabe rings';
  });
}
