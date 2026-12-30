// The cabinet's mouse cursors as small SVG pictures (data/looks/cursors.json): two for each, at rest and over a button.
// Their colours are kept as names, because they come from the palette the player wears: {C} {P} {G} {V} are its four
// colours, {dk C .3} is a dark fill that goes with C, {hi G .72} at least that bright, {lo V .24} at most that bright.
import { fileURLToPath } from 'node:url';
import { openPage, save } from './page.mjs';

export async function cursors(p) {
  const all = await p.evaluate(() => {
    let src = cursorArt.toString(); const swap = (from, to) => { if (!from.test(src)) throw new Error('cursorArt has changed: ' + from); src = src.replace(from, to); };
    swap(/dk = \(c, f = 0\.15\) => \{.*?\};\n/, "name = c => { const m = /^\\{(.)\\}$/.exec(c); if (!m) throw new Error('not one of the four: ' + c); return m[1]; }, dk = (c, f = 0.15) => '{dk ' + name(c) + ' ' + f + '}';\n");
    swap(/const lum = .*?\n/, "const hi = (c, l = 0.72) => '{hi ' + name(c) + ' ' + l + '}', lo = (c, l = 0.24) => '{lo ' + name(c) + ' ' + l + '}';\n");
    swap(/pale = hexStr\(.*?0\.55\)\)/, "pale = '{pale C}'");
    return (0, eval)('(' + src + ')')(['{C}', '{P}', '{G}', '{V}']);
  });
  save('looks/cursors.json', '{\n' + Object.entries(all).map(([k, v]) => `"${k}": ${JSON.stringify(v).replaceAll('stroke-linecap=\\"round\\" style=\\"stroke-linecap:butt\\"', 'stroke-linecap=\\"butt\\"').replaceAll(/ +\/>/g, '/>')}`).join(',\n') + '\n}\n');
}
if (process.argv[1] === fileURLToPath(import.meta.url)) { const { b, p } = await openPage(); await cursors(p); await b.close(); }
