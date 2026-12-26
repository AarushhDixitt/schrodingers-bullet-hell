// Makes installer/game.ico (Windows) and mac/game.icns (Mac) from the web version's favicon.svg, in every size they ask for:
//   node tools/icon.mjs          only one of them: node tools/icon.mjs mac
// (needs Playwright, like the other tools that open a page)
import fs from 'fs'; import { createRequire } from 'module';
const { chromium } = createRequire(import.meta.url)('playwright'), here = new URL('..', import.meta.url).pathname, svg = fs.readFileSync(here + '../../../favicon.svg', 'utf8');
const browser = await chromium.launch(), page = await browser.newPage(), only = process.argv[2];
async function picture(n, drawing) {
  await page.setViewportSize({ width: n, height: n });
  await page.setContent(`<body style="margin:0;background:transparent">${drawing.replace('<svg ', `<svg width="${n}" height="${n}" style="display:block" `)}`);
  return page.screenshot({ omitBackground: true });
}

if (only !== 'mac') { // an .ico is a short list (how big, how long, where) followed by the pictures themselves
  const sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256], pictures = []; for (const n of sizes) pictures.push(await picture(n, svg));
  const list = Buffer.alloc(6 + 16 * sizes.length); list.writeUInt16LE(1, 2); list.writeUInt16LE(sizes.length, 4); let at = list.length;
  sizes.forEach((n, i) => { const p = 6 + 16 * i; list[p] = list[p + 1] = n % 256; list.writeUInt16LE(1, p + 4); list.writeUInt16LE(32, p + 6); list.writeUInt32LE(pictures[i].length, p + 8); list.writeUInt32LE(at, p + 12); at += pictures[i].length; });
  fs.writeFileSync(here + 'installer/game.ico', Buffer.concat([list, ...pictures])); console.log(`installer/game.ico, ${at} bytes`);
}
if (only !== 'windows') { // an .icns is one picture after another, each with four letters that say its size. A Mac's icons leave an edge free, for their shadow
  const small = svg.replace('viewBox="0 0 100 100"', 'viewBox="-12.14 -12.14 124.28 124.28"').replace(/<rect /, '<filter id="s" x="-20%" y="-20%" width="140%" height="140%"><feDropShadow dx="0" dy="1.2" stdDeviation="1.5" flood-opacity=".35"/></filter><rect filter="url(#s)" ').replace('rx="22"', 'rx="22.5"');
  const parts = []; for (const [name, n] of [['ic11', 32], ['ic12', 64], ['ic07', 128], ['ic13', 256], ['ic08', 256], ['ic14', 512], ['ic09', 512], ['ic10', 1024]]) { const p = await picture(n, small), head = Buffer.alloc(8); head.write(name); head.writeUInt32BE(p.length + 8, 4); parts.push(head, p); }
  const all = Buffer.concat([Buffer.alloc(8), ...parts]); all.write('icns'); all.writeUInt32BE(all.length, 4); fs.writeFileSync(here + 'mac/game.icns', all); console.log(`mac/game.icns, ${all.length} bytes`);
}
await browser.close();
