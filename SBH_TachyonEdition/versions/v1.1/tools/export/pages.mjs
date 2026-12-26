// The pages: v6's markup and style sheet, taken apart into one file per page, so that they are easy to read and change.
import fs from 'node:fs'; import path from 'node:path'; import { DATA, V6, save } from './page.mjs';
const OUT = ['edge', 'stage', 'probe'], WORDS = [ // what is different on a computer without a browser
  ['is saved in this browser.', 'is saved on this computer.'], ['are saved in this browser automatically. To move them to another device or browser,', 'are saved on this computer automatically. To move them to another device,'], [/ Runs played with \S+ access on are not recorded\./, ''],
  ['<svg id="map-svg" class="map-svg" role="group" aria-label="Rooms"></svg>', '<div class="map-box" id="map-box"></div>'],
  ['❚❚', '<svg class="ico" viewBox="0 0 24 24" style="fill:currentColor;stroke:none"><path d="M6 4h4v16H6zM14 4h4v16h-4z"/></svg>'],
  ['<button class="pp-gear" id="b-settings" aria-label="Settings" data-ico="dial"><span>Settings</span></button>', "<button class=\"pp-gear\" id=\"b-settings\" aria-label=\"Settings\" data-ico=\"dial\"><span>Settings</span></button>\n      <div class=\"pp-exit\"><button id=\"b-min\" aria-label=\"Minimise\"><svg class=\"ico\" viewBox=\"0 0 24 24\"><path d=\"M5 18h14\"/></svg></button><button id=\"b-close\" aria-label=\"Close the game\"><svg class=\"ico\" viewBox=\"0 0 24 24\"><path d=\"M6 6l12 12M18 6L6 18\"/></svg></button></div>"],
  ['Bullet Hell</span></h1>\n', "Bullet Hell</span></h1>\n      <p class=\"pp-ed\"><span class=\"el\"><i>v&gt;c</i><b>C<sup>++</sup></b></span><span class=\"tx\"><b>Tachyon Edition</b><small>written in C++</small></span></p>\n"],
  [/(<div class="rp-hist" id="rp-hist">)[\s\S]*?\n    <\/div>/, '$1</div>'], ['<small>[v6]</small>', '<small id="rh-now"></small>']];   // the revision history is this edition's own: data/text/history.json. Its own rules: data/pages/own.css
export async function pages(p) {
  const html = fs.readFileSync(path.join(V6, 'src/template.html'), 'utf8'); let css = [...html.matchAll(/<style>([\s\S]*?)<\/style>/g)].map(m => m[1]).join('\n');
  css = css.replace(/@font-face\s*{[^}]*}\n?/g, '').replace(/^\.preprint #b-cal-title.*\n/m, '').replace(/\bm\w+-note\b/g, 'odd-note').replace(/\n{3,}/g, '\n\n'); save('pages/style.css', css.trim() + '\n');
  const icons = await p.evaluate(() => ICON_PATHS); delete icons.console; save('pages/icons.json', JSON.stringify(icons, null, 1));
  const list = await p.evaluate(src => { const d = new DOMParser().parseFromString(src, 'text/html'); d.querySelectorAll('script,style,#p-cal').forEach(e => e.remove()); return [...d.body.children].map(e => [e.id, e.outerHTML]); }, html.replace(/<style>[\s\S]*?<\/style>/g, '')); let order = [];
  for (let [id, h] of list) { if (!id || OUT.includes(id)) continue; for (const [a, b] of WORDS) h = h.replace(a, b); const name = id.replace(/^scr-/, ''); save(`pages/${name}.html`, h.replace(/\n\s*\n/g, '\n') + '\n'); order.push(name); }
  save('pages/order.txt', order.join('\n') + '\n');
}
