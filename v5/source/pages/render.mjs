import { createRequire } from 'node:module'; const require = createRequire(import.meta.url);
const { chromium } = require('/opt/npm-tools/node_modules/playwright');
import fs from 'node:fs'; import path from 'node:path';
const dir = path.dirname(new URL(import.meta.url).pathname);
const b = await chromium.launch();
for (const [src, out, s] of [['favicon.svg', 'icons/icon-192.png', 192], ['favicon.svg', 'icons/icon-512.png', 512], ['icons/maskable.svg', 'icons/maskable-512.png', 512], ['icons/apple.svg', 'icons/apple-touch-icon.png', 180]]) {
  const p = await b.newPage({ viewport: { width: s, height: s } });
  await p.setContent(`<html><body style="margin:0;background:transparent">${fs.readFileSync(path.join(dir, src), 'utf8').replace('<svg ', `<svg width="${s}" height="${s}" `)}</body></html>`);
  await p.screenshot({ path: path.join(dir, out), omitBackground: true }); await p.close();
}
await b.close(); console.log('icons done');
