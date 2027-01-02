import { defineConfig } from 'vite';

export default defineConfig({
  base: './',
  publicDir: 'public',
  build: { outDir: '../build-web/showcase', emptyOutDir: true, target: 'es2022' },
});
