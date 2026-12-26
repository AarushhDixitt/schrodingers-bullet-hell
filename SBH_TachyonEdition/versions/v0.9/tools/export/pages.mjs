// The pages: v6's markup and style sheet, taken apart into one file per page, so that they are easy to read and change.
import fs from 'node:fs'; import path from 'node:path'; import { DATA, V6, save } from './page.mjs';
const OUT = ['edge', 'stage', 'probe'], WORDS = [ // what is different on a computer without a browser
  ['is saved in this browser.', 'is saved on this computer.'], ['are saved in this browser automatically. To move them to another device or browser,', 'are saved on this computer automatically. To move them to another device,'], [/ Runs played with \S+ access on are not recorded\./, ''],
  ['<svg id="map-svg" class="map-svg" role="group" aria-label="Rooms"></svg>', '<div class="map-box" id="map-box"></div>'],
  ['❚❚', '<svg class="ico" viewBox="0 0 24 24" style="fill:currentColor;stroke:none"><path d="M6 4h4v16H6zM14 4h4v16h-4z"/></svg>']];
// rules that only this version needs. .map-spot: the buttons over the rooms of the map, which are only a drawing
const OWN = `
.map-box{position:relative;flex:1;min-height:0}
.map-box .map-svg{position:absolute;inset:0;width:100%;height:100%}
.seg button:first-child{border-radius:999px 0 0 999px}
.seg button:last-child{border-radius:0 999px 999px 0}
.map-spot{position:absolute;border-radius:50%;background:none;border:0;padding:0;outline:none}
.mnode.over circle{fill:#1d1640;stroke-width:3.5}
.bench .lab-top{display:flex;align-items:center;justify-content:space-between;margin:0 0 6px}
`;
export async function pages(p) {
  const html = fs.readFileSync(path.join(V6, 'src/template.html'), 'utf8'); let css = [...html.matchAll(/<style>([\s\S]*?)<\/style>/g)].map(m => m[1]).join('\n');
  css = css.replace(/@font-face\s*{[^}]*}\n?/g, '').replace(/^\.preprint #b-cal-title.*\n/m, '').replace(/\bm\w+-note\b/g, 'odd-note').replace(/\n{3,}/g, '\n\n'); save('pages/style.css', css.trim() + '\n' + OWN);
  const icons = await p.evaluate(() => ICON_PATHS); delete icons.console; save('pages/icons.json', JSON.stringify(icons, null, 1));
  const list = await p.evaluate(src => { const d = new DOMParser().parseFromString(src, 'text/html'); d.querySelectorAll('script,style,#p-cal').forEach(e => e.remove()); return [...d.body.children].map(e => [e.id, e.outerHTML]); }, html.replace(/<style>[\s\S]*?<\/style>/g, '')); let order = [];
  for (let [id, h] of list) { if (!id || OUT.includes(id)) continue; for (const [a, b] of WORDS) h = h.replace(a, b); const name = id.replace(/^scr-/, ''); save(`pages/${name}.html`, h.replace(/\n\s*\n/g, '\n') + '\n'); order.push(name); }
  save('pages/order.txt', order.join('\n') + '\n');
}
