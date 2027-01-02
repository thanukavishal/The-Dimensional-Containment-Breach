import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { access, cp, rm } from 'node:fs/promises';

const web = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const build = path.resolve(process.argv[2] || path.join(web, '../build-web'));
if ([web, path.dirname(web), path.parse(build).root].includes(build)) throw new Error('Choose a dedicated browser build directory.');
const showcase = path.join(build, 'showcase');
await access(path.join(showcase, 'index.html'));
for (const directory of ['assets', 'fonts', 'media', 'textures']) {
  const target = path.resolve(build, directory);
  // Resolve and verify the full deletion target: only generated children of the
  // explicitly selected build directory may be replaced. Native files are untouched.
  if (!target.startsWith(build + path.sep) || path.dirname(target) !== build) throw new Error('Unsafe build asset path.');
  await rm(target, { recursive: true, force: true });
  await cp(path.join(showcase, directory), target, { recursive: true });
}
for (const file of ['index.html', 'mark.svg']) await cp(path.join(showcase, file), path.join(build, file));
await cp(path.join(web, 'node_modules/three/LICENSE'), path.join(build, 'THREE-LICENSE.txt'));
await rm(path.join(build, 'validation.json'), { force: true });
