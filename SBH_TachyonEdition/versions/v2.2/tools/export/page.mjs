// Opens the web version in a headless browser, with all of its names reachable, so that the exporters can simply ask it
// for its numbers, texts and drawings. Nothing is copied by hand, so nothing can be copied wrongly.
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module';
export const HERE = path.resolve(import.meta.dirname, '../..'), V6 = path.resolve(HERE, '../../../v6/source'), DATA = path.join(HERE, 'data');
function playwright() {
  for (const at of [path.join(HERE, 'tools/x.js'), '/opt/node-tools/node_modules/x.js']) try { return createRequire(at)('playwright'); } catch { /* next */ }
  throw new Error('playwright is needed: npm install playwright');
}
export async function openPage(size = { width: 1280, height: 720 }, opts = {}) {
  const read = f => fs.readFileSync(path.join(V6, f)), js = fs.readdirSync(path.join(V6, 'src/js'), { recursive: true }).filter(f => f.endsWith('.js')).sort((a, b) => path.basename(a) < path.basename(b) ? -1 : 1); // in folders since 30 Dec 2026, but still in the order of their numbers
  let html = read('src/template.html').toString();
  const font = { QTEXT_REGULAR: 'qtext-regular', QTEXT_ITALIC: 'qtext-italic', QTEXT_BOLD: 'qtext-bold', QTEXT_BOLDITALIC: 'qtext-bolditalic', QMATH: 'qmath', QMONO: 'martian-mono', HAND: 'hand', HAND_BOLD: 'hand-bold', SCRAWL: 'scrawl', HUD: 'hud', HUD_BOLD: 'hud-bold', TITLE: 'title' };
  for (const [k, f] of Object.entries(font)) html = html.split(`{{FONT_${k}}}`).join(read(`fonts/${f}.woff2`).toString('base64'));
  // the credits list is worked out while v6 is being built; take it from there
  const built = fs.readFileSync(path.join(V6, '../index.html'), 'utf8'), at = built.indexOf('https://freesound.org/people/'), from = built.lastIndexOf('[[', at), to = built.indexOf(']]', at) + 2;
  let code = 'const SOUND_CREDITS = ' + built.slice(from, to) + ';\nconst CLIPS = {};\nconst ORCH = ' + read('orchestra/orchestra.json') + ';\n';
  for (const f of js) code += `\n// ${f}\n` + read('src/js/' + f);
  html = html.split('{{SCRIPT}}').join(code).split('{{ORCH}}').join('');
  const { chromium } = playwright(), b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const ctx = await b.newContext({ viewport: size, deviceScaleFactor: 1, ...opts }), p = await ctx.newPage(); p.on('pageerror', e => console.log('v6 says:', e.message));
  await p.route('http://v6/', r => r.fulfill({ contentType: 'text/html', body: `<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><style>:root{color-scheme:light}body{margin:0;font:14px system-ui,sans-serif}img{max-width:100%}[hidden]{display:none!important}</style></head><body>${html}</body></html>` }));
  await p.addInitScript(() => { window.__QCAT_PRESERVE = true; });
  await p.goto('http://v6/'); await p.waitForTimeout(1200);
  return { b, p };
}
export const save = (name, text) => { const f = path.join(DATA, name); fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, text); console.log(name.padEnd(28), (Buffer.byteLength(text) / 1024).toFixed(1) + ' KB'); };
