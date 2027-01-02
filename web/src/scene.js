import * as THREE from 'three';

// This is a visual interpretation, independent of the C++ gameplay and puzzle state.
export function createShowcase(canvas, onFailure, motionAllowed) {
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: true, powerPreference: 'low-power' });
  renderer.setPixelRatio(Math.min(devicePixelRatio, innerWidth < 700 ? 1.25 : 1.6));
  renderer.setSize(innerWidth, innerHeight);
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = 1.45;
  const scene = new THREE.Scene();
  scene.background = new THREE.Color('#10291c');
  scene.fog = new THREE.FogExp2('#163729', .025);
  const camera = new THREE.PerspectiveCamera(46, innerWidth / innerHeight, .1, 130);
  const engineCamera = new THREE.PerspectiveCamera(38, 1, .1, 30);
  const engineScene = new THREE.Scene();
  engineScene.add(new THREE.HemisphereLight('#b5e4d2', '#1b281b', 3));
  const engineLight = new THREE.DirectionalLight('#ebd9a2', 4);
  engineLight.position.set(3, 4, 5); engineScene.add(engineLight);
  scene.add(new THREE.HemisphereLight('#adccb0', '#172514', 2.1));
  const sun = new THREE.DirectionalLight('#f4dca0', 3.5); sun.position.set(-9, 16, 9); scene.add(sun);
  const fill = new THREE.DirectionalLight('#6ab6a1', 1.3); fill.position.set(10, 7, 4); scene.add(fill);
  const jungle = new THREE.Group(); scene.add(jungle);
  const chamber = new THREE.Group(); scene.add(chamber);
  let seed = 187;
  const random = () => { seed = (seed * 16807) % 2147483647; return (seed - 1) / 2147483646; };
  const loader = new THREE.TextureLoader();
  // publicDir URLs remain relative so the same build works under a GitHub Pages project path.
  const stoneTexture = loader.load(new URL('textures/wall.jpg', document.baseURI).href);
  stoneTexture.colorSpace = THREE.SRGBColorSpace; stoneTexture.wrapS = stoneTexture.wrapT = THREE.RepeatWrapping;
  const jadeTexture = loader.load(new URL('textures/relic.jpg', document.baseURI).href);
  jadeTexture.colorSpace = THREE.SRGBColorSpace;
  const stone = new THREE.MeshStandardMaterial({ color: '#8a8d6d', map: stoneTexture, roughness: .95 });
  const paleStone = new THREE.MeshStandardMaterial({ color: '#9f9d79', map: stoneTexture, roughness: 1 });
  const darkStone = new THREE.MeshStandardMaterial({ color: '#3b4937', map: stoneTexture, roughness: 1 });
  const groundMat = new THREE.MeshStandardMaterial({ color: '#263d25', roughness: 1 });
  const bronze = new THREE.MeshStandardMaterial({ color: '#b09857', metalness: .7, roughness: .42 });
  const jade = new THREE.MeshStandardMaterial({ color: '#2d9d7a', map: jadeTexture, metalness: .16, roughness: .42 });
  const cyan = new THREE.MeshStandardMaterial({ color: '#63efe3', emissive: '#1ddfcf', emissiveIntensity: 2.5, roughness: .4 });
  const black = new THREE.MeshStandardMaterial({ color: '#071c15', roughness: .8 });
  const boxGeometry = new THREE.BoxGeometry(1, 1, 1);
  const mesh = (geometry, material, parent, x, y, z, sx = 1, sy = sx, sz = sx) => {
    const object = new THREE.Mesh(geometry, material); object.position.set(x, y, z); object.scale.set(sx, sy, sz); parent.add(object); return object;
  };
  const box = (parent, material, x, y, z, sx, sy, sz) => mesh(boxGeometry, material, parent, x, y, z, sx, sy, sz);
  const cylinder = new THREE.CylinderGeometry(1, 1, 1, 12);
  box(jungle, groundMat, 0, -.4, 5, 90, .6, 90);
  for (let i = 0; i < 17; i++) {
    for (let side = -1; side <= 1; side += 2) {
      const paving = box(jungle, i % 3 ? stone : darkStone, side * .82 + (random() - .5) * .16, -.03, 2 + i * 1.6, 1.5, .16, 1.35);
      paving.rotation.y = (random() - .5) * .09;
    }
  }
  // Stepped facade, lintels, inset doorway and repeated masonry courses.
  for (let tier = 0; tier < 6; tier++) {
    const width = 22 - tier * 1.7;
    box(jungle, tier % 2 ? stone : paleStone, 0, .3 + tier * 1.18, -.75, width, .42, 5.2 - tier * .27);
    for (const side of [-1, 1]) box(jungle, stone, side * (width / 4 + 1.1), .92 + tier * 1.18, -.8, width / 2 - 2.2, .85, 4.5 - tier * .28);
  }
  box(jungle, darkStone, 0, 3.3, -1, 4.2, 6.4, .4);
  for (const side of [-1, 1]) {
    box(jungle, paleStone, side * 2.5, 3.2, 1.1, .8, 6.5, 1.4);
    for (let y = 0; y < 5; y++) box(jungle, darkStone, side * 2.5, .8 + y * 1.2, 1.84, .64, .12, .05);
    box(jungle, bronze, side * 1.15, 2.9, -.76, .07, 4.5, .08);
    const stela = box(jungle, stone, side * 5.2, 1, 5.2, 1.1, 2, .75); stela.rotation.y = side * -.2;
    for (let k = 0; k < 3; k++) box(jungle, bronze, side * 5.2, .6 + k * .4, 5.62, .5, .08, .035);
  }
  box(jungle, paleStone, 0, 6.5, 1, 6.8, .7, 1.5);
  box(jungle, darkStone, 0, 7.05, .65, 5.8, .3, 1.1);
  mesh(new THREE.OctahedronGeometry(.42), bronze, jungle, 0, 7.7, .7);
  // Leaves are repeated low-poly geometries instanced in one draw call per material.
  const leafGeometry = new THREE.SphereGeometry(1, 5, 3);
  const leafMat = new THREE.MeshStandardMaterial({ color: '#294c2e', roughness: 1, flatShading: true });
  const leaves = new THREE.InstancedMesh(leafGeometry, leafMat, 1000);
  const trunks = new THREE.InstancedMesh(new THREE.CylinderGeometry(.25, .55, 1, 7), new THREE.MeshStandardMaterial({ color: '#3a3926', roughness: 1 }), 80);
  const dummy = new THREE.Object3D(); let leafIndex = 0;
  for (let i = 0; i < 80; i++) {
    const side = i % 2 ? 1 : -1;
    let x = side * (7 + random() * 25);
    const z = -22 + random() * 63, h = 8 + random() * 11;
    // Keep foreground trunks and canopy out of the entrance camera's sightline.
    if (Math.hypot(x - 13, z - 25) < 11) x += side * 14;
    dummy.position.set(x, h / 2, z); dummy.rotation.set(0, 0, (random() - .5) * .15); dummy.scale.set(1, h, 1); dummy.updateMatrix(); trunks.setMatrixAt(i, dummy.matrix);
    for (let j = 0; j < 9; j++) {
      dummy.position.set(x + (random() - .5) * 6, h - 2 + random() * 5, z + (random() - .5) * 5);
      dummy.scale.set(2 + random() * 3.2, .8 + random() * 1.7, 2 + random() * 2); dummy.rotation.set(random(), random(), random()); dummy.updateMatrix(); leaves.setMatrixAt(leafIndex++, dummy.matrix);
    }
  }
  for (; leafIndex < 1000; leafIndex++) {
    const side = leafIndex % 2 ? 1 : -1;
    dummy.position.set(side * (2.8 + random() * 18), random() * .6, -4 + random() * 34);
    dummy.rotation.set(random() * .7, random() * 6, side * random()); dummy.scale.set(.15 + random() * .35, .1 + random() * .35, .65 + random()); dummy.updateMatrix(); leaves.setMatrixAt(leafIndex, dummy.matrix);
  }
  jungle.add(trunks, leaves);
  const rockGeometry = new THREE.DodecahedronGeometry(1, 0);
  for (let i = 0; i < 35; i++) {
    const rock = mesh(rockGeometry, darkStone, jungle, (i % 2 ? 1 : -1) * (4 + random() * 17), 0, random() * 34 - 5, .6 + random() * 2, .7 + random(), .8 + random());
    rock.rotation.set(random(), random(), random());
  }
  // Delicate hanging vines over the architecture.
  for (let i = 0; i < 30; i++) {
    const x = (random() - .5) * 20, length = .8 + random() * 3;
    const vine = mesh(cylinder, leafMat, jungle, x, 6.1 - length / 2, 1.85, .03, length, .03); vine.rotation.z = (random() - .5) * .25;
    for (let j = 0; j < 4; j++) mesh(leafGeometry, leafMat, jungle, x + (j % 2 ? .12 : -.12), 6.1 - j * length / 4, 1.88, .2, .12, .08);
  }
  // Interior chamber shares the physical axis with the doorway.
  box(chamber, darkStone, 0, -.2, -13, 24, .3, 25);
  box(chamber, stone, 0, 4, -25, 24, 8, .6);
  for (const side of [-1, 1]) {
    box(chamber, stone, side * 12, 4, -13, .6, 8, 24);
    for (const z of [-5, -12, -20]) {
      mesh(cylinder, paleStone, chamber, side * 7, 3.5, z, .65, 6.5, .65);
      box(chamber, stone, side * 7, .3, z, 1.9, .6, 1.9);
      box(chamber, paleStone, side * 7, 6.9, z, 1.7, .6, 1.7);
      for (let y = 1; y < 7; y++) mesh(cylinder, darkStone, chamber, side * 7, y, z, .69, .08, .69);
    }
    for (const z of [-7, -19]) {
      box(chamber, bronze, side * 11.3, 3, z, .7, .2, .4);
      mesh(new THREE.ConeGeometry(.18, .7, 5), new THREE.MeshBasicMaterial({ color: '#ffc36b' }), chamber, side * 11.1, 3.5, z);
      const torch = new THREE.PointLight('#ffc271', 35, 17, 2); torch.position.set(side * 10, 4, z); chamber.add(torch);
    }
  }
  for (let i = 0; i < 4; i++) mesh(cylinder, i % 2 ? paleStone : darkStone, chamber, 0, .13 + i * .23, -13, 3.7 - i * .6, .25, 3.7 - i * .6);
  box(chamber, paleStone, 0, 1.1, -13, 1.6, 1.3, 1.6);
  const relic = new THREE.Group(); relic.position.set(0, 3.7, -13); chamber.add(relic);
  const mask = new THREE.Group(); relic.add(mask);
  const face = mesh(new THREE.CylinderGeometry(.65, .43, 1.1, 6), jade, mask, 0, 0, 0, 1, 1, .36); face.rotation.y = Math.PI / 6;
  box(mask, jade, 0, .28, .22, 1.05, .19, .17);
  box(mask, bronze, 0, .03, .3, .14, .44, .18);
  box(mask, black, 0, -.31, .22, .62, .18, .08);
  box(mask, jade, 0, -.52, .08, .54, .23, .28);
  box(mask, jade, 0, .73, -.02, .28, .58, .24);
  box(mask, bronze, 0, .74, .12, .1, .42, .06);
  mesh(new THREE.OctahedronGeometry(.11), cyan, mask, 0, 1.03, .14);
  for (const side of [-1, 1]) {
    box(mask, black, side * .28, .09, .24, .3, .16, .1);
    const eye = box(mask, cyan, side * .28, .1, .31, .18, .045, .03); eye.rotation.z = side * .12;
    box(mask, jade, side * .65, -.02, -.03, .21, .7, .24);
    mesh(new THREE.TorusGeometry(.12, .035, 6, 16), bronze, mask, side * .65, -.22, .16);
    box(mask, bronze, side * .47, -.13, .24, .045, .35, .035);
  }
  for (let i = 0; i < 5; i++) box(mask, bronze, -.22 + i * .11, -.29, .28, .06, .13, .06);
  const rings = [];
  for (let i = 0; i < 2; i++) {
    const group = new THREE.Group(); relic.add(group); rings.push(group);
    mesh(new THREE.TorusGeometry(1.5 + i * .65, .055, 8, 80), bronze, group, 0, 0, 0);
    mesh(new THREE.TorusGeometry(1.43 + i * .65, .012, 5, 80), cyan, group, 0, 0, 0);
    mesh(new THREE.TorusGeometry(1.57 + i * .65, .014, 5, 80), bronze, group, 0, 0, 0);
    for (let j = 0; j < 40; j++) {
      const a = j / 40 * Math.PI * 2;
      const tick = box(group, j % 5 === 0 ? cyan : bronze, Math.cos(a) * (1.5 + i * .65), Math.sin(a) * (1.5 + i * .65), .05, .025, j % 5 === 0 ? .12 : .06, .025); tick.rotation.z = a - Math.PI / 2;
    }
  }
  const coreLight = new THREE.PointLight('#31dfcb', 32, 16, 2); coreLight.position.set(0, 4, -11); chamber.add(coreLight);
  const water = mesh(new THREE.PlaneGeometry(24, 25, 16, 16), new THREE.MeshStandardMaterial({ color: '#1a8196', transparent: true, opacity: .72, metalness: .55, roughness: .19, side: THREE.DoubleSide }), chamber, 0, -.5, -13); water.rotation.x = -Math.PI / 2;
  // Soft low mist uses a small procedural alpha map, never a full-screen loader.
  const mistCanvas = document.createElement('canvas'); mistCanvas.width = mistCanvas.height = 64;
  const ctx = mistCanvas.getContext('2d');
  const gradient = ctx.createRadialGradient(32, 32, 0, 32, 32, 32); gradient.addColorStop(0, 'rgba(193,220,191,.26)'); gradient.addColorStop(.5, 'rgba(139,177,150,.1)'); gradient.addColorStop(1, 'rgba(139,177,150,0)'); ctx.fillStyle = gradient; ctx.fillRect(0, 0, 64, 64);
  const fogMaterial = new THREE.SpriteMaterial({ map: new THREE.CanvasTexture(mistCanvas), transparent: true, opacity: .6, depthWrite: false });
  const wisps = [];
  for (let i = 0; i < 22; i++) { const sprite = new THREE.Sprite(fogMaterial); sprite.position.set((random() - .5) * 42, .5 + random(), -2 + random() * 30); sprite.userData.baseX = sprite.position.x; sprite.scale.set(16, 2.5, 1); jungle.add(sprite); wisps.push(sprite); }
  const engineRelic = relic.clone(true); engineRelic.position.set(0, 0, 0); engineRelic.scale.setScalar(.85); engineScene.add(engineRelic);
  engineRelic.traverse(object => { if (object.isMesh) object.material = object.material.clone(); });
  engineCamera.position.set(0, .2, 7.6); engineCamera.lookAt(0, 0, 0);
  const stops = [
    { p: [13, 6.8, 25], t: [-5, 3.2, 0] },
    { p: [5.2, 3.6, 10], t: [-2.5, 3, 0] },
    { p: [9.5, 5, -2], t: [-4, 3, -14] },
    { p: [3.4, 4, -5.2], t: [-2.7, 3.7, -13] },
    { p: [9, 5.5, -2], t: [-3, 2.5, -14] },
  ];
  const mobileStops = [
    { p: [9, 6, 23], t: [0, 4, 0] }, { p: [2, 3, 12], t: [0, 3, 0] },
    { p: [7, 5, -1], t: [0, 4, -13] }, { p: [0, 4, -1.5], t: [0, 6.3, -13] },
    { p: [5, 5, -1], t: [0, 4, -13] },
  ];
  const position = new THREE.Vector3(), target = new THREE.Vector3();
  const aPosition = new THREE.Vector3(), bPosition = new THREE.Vector3(), aTarget = new THREE.Vector3(), bTarget = new THREE.Vector3();
  let angle = 0, time = 0, frameId, previousTime = 0, disposed = false;
  let currentProgress = 0;
  let engineRect = null;
  let progress = 0;
  const engineElement = document.querySelector('.engine-preview');
  const updateLayout = () => { renderer.setSize(innerWidth, innerHeight); camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix(); };
  const onLost = event => { event.preventDefault(); dispose(); onFailure('Graphics context lost — real gameplay gallery available below'); };
  canvas.addEventListener('webglcontextlost', onLost);
  window.addEventListener('resize', updateLayout);
  const update = timestamp => {
    if (disposed) return;
    frameId = requestAnimationFrame(update);
    // Limit GPU work on mobile and avoid rendering in background tabs.
    if (document.hidden || timestamp - previousTime < 32) return;
    const dt = Math.min((timestamp - previousTime) / 1000, .08); previousTime = timestamp;
    if (motionAllowed()) time += dt;
    currentProgress = motionAllowed() ? THREE.MathUtils.damp(currentProgress, progress, 6, dt) : progress;
    const index = Math.min(3, Math.floor(currentProgress));
    const part = THREE.MathUtils.smoothstep(currentProgress - index, 0, 1);
    const points = innerWidth < 681 ? mobileStops : stops;
    aPosition.fromArray(points[index].p); bPosition.fromArray(points[index + 1].p); aTarget.fromArray(points[index].t); bTarget.fromArray(points[index + 1].t);
    position.lerpVectors(aPosition, bPosition, part); target.lerpVectors(aTarget, bTarget, part);
    camera.position.copy(position); camera.lookAt(target);
    jungle.visible = currentProgress < 1.72; chamber.visible = currentProgress > 1.22;
    const flood = THREE.MathUtils.clamp(currentProgress - 3, 0, 1);
    water.position.y = -.5 + flood * 3.2; water.visible = flood > .01;
    fill.color.set(flood > .1 ? '#379bbd' : '#6ab6a1');
    scene.background.set(currentProgress > 1.6 ? '#071513' : '#163125');
    scene.fog.color.copy(scene.background); scene.fog.density = currentProgress > 1.6 ? .018 : .025;
    relic.rotation.y = angle; relic.position.y = 3.7 + Math.sin(time * .7) * .1;
    rings[0].rotation.set(.5 + Math.sin(time * .25) * .18, time * .16, .25);
    rings[1].rotation.set(.9, -time * .12, .7);
    wisps.forEach((wisp, i) => { wisp.position.x = wisp.userData.baseX + Math.sin(time * .2 + i) * .7; });
    renderer.setScissorTest(false); renderer.setViewport(0, 0, innerWidth, innerHeight); renderer.clear();
    const engineActive = engineRect && engineRect.bottom > 0 && engineRect.top < innerHeight;
    if (engineActive) {
      engineRelic.rotation.y = angle + Math.sin(time * .16) * .2;
      engineRelic.children[1].rotation.copy(rings[0].rotation); engineRelic.children[2].rotation.copy(rings[1].rotation);
      engineCamera.aspect = engineRect.width / engineRect.height; engineCamera.updateProjectionMatrix();
      renderer.setScissorTest(true);
      const y = innerHeight - engineRect.bottom;
      renderer.setScissor(engineRect.left, Math.max(0, y), engineRect.width, Math.min(engineRect.bottom, innerHeight) - Math.max(0, engineRect.top));
      renderer.setViewport(engineRect.left, y, engineRect.width, engineRect.height);
      renderer.setClearColor('#0b1c15', 1); renderer.clear(); renderer.render(engineScene, engineCamera);
    } else if (document.querySelector('#engine').getBoundingClientRect().top > innerHeight * .3) renderer.render(scene, camera);
  };
  frameId = requestAnimationFrame(update);
  function dispose() { if (disposed) return; disposed = true; cancelAnimationFrame(frameId); window.removeEventListener('resize', updateLayout); canvas.removeEventListener('webglcontextlost', onLost); renderer.dispose(); }
  return {
    setProgress(value) { progress = THREE.MathUtils.clamp(value, 0, 4); engineRect = engineElement.getBoundingClientRect(); },
    setAngle(value) { angle = value; },
    setWireframe(enabled) { engineRelic.traverse(object => { if (object.isMesh) object.material.wireframe = enabled; }); },
    dispose,
  };
}
