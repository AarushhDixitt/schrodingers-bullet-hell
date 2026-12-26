// Makes installer/game.ico from the web version's favicon.svg, in every size Windows asks for:  node tools/icon.mjs
// (needs Playwright, like the other tools that open a page)
import fs from 'fs'; import { createRequire } from 'module';
const { chromium } = createRequire(import.meta.url)('playwright'), here = new URL('..', import.meta.url).pathname, svg = fs.readFileSync(here + '../favicon.svg', 'utf8');
const sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256], browser = await chromium.launch(), page = await browser.newPage(), pictures = [];
for (const n of sizes) {
  await page.setViewportSize({ width: n, height: n });
  await page.setContent(`<body style="margin:0;background:transparent">${svg.replace('<svg ', `<svg width="${n}" height="${n}" style="display:block" `)}`);
  pictures.push(await page.screenshot({ omitBackground: true }));
}
await browser.close();
// an .ico is a short list (how big, how long, where) followed by the pictures themselves
const list = Buffer.alloc(6 + 16 * sizes.length); list.writeUInt16LE(1, 2); list.writeUInt16LE(sizes.length, 4); let at = list.length;
sizes.forEach((n, i) => { const p = 6 + 16 * i; list[p] = list[p + 1] = n % 256; list.writeUInt16LE(1, p + 4); list.writeUInt16LE(32, p + 6); list.writeUInt32LE(pictures[i].length, p + 8); list.writeUInt32LE(at, p + 12); at += pictures[i].length; });
fs.writeFileSync(here + 'installer/game.ico', Buffer.concat([list, ...pictures])); console.log(`installer/game.ico, ${at} bytes`);
