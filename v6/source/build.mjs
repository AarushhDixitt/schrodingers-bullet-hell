// Build: inline fonts + concatenate JS modules into one artifact page.
import fs from 'node:fs';
import path from 'node:path';

const root = path.dirname(new URL(import.meta.url).pathname);
const src = p => path.join(root, 'src', p);
const b64 = f => fs.readFileSync(path.join(root, 'fonts', f)).toString('base64');

let html = fs.readFileSync(src('template.html'), 'utf8');

// The Text size setting: write plain px sizes in template.html, and every one of them is made to follow --fs here, with
// --fmin as the smallest size on touch screens. The one-page paper sizes (in --u) follow --ft where the text wraps and --fl
// where it is a label on one line, so UI.fitPaper can take each back on its own; its title, stamp and round buttons keep their size.
html = html.replace(/<style>([\s\S]*?)<\/style>/, (m, css) => '<style>' + css.replace(/([^{};]*)\{([^{}]*)\}/g, (rule, sel, body) => {
  if (/@font-face/.test(sel)) return rule;
  const v = /abstract|pp-meta|figcaption|rp-refs|rp-hist p|rp-hist .on p/.test(sel) ? '--ft' : /h1|pp-bar|btn-primary|pp-side|pp-stamp|pp-mode|\.ket/.test(sel) ? '' : '--fl';
  return sel + '{' + body
    .replace(/(font-size:|font:[^;]*?)([\d.]+)px/g, (x, a, n) => a + (/var\(--u\)|clamp|min\(/.test(a) ? n + 'px' : `max(var(--fmin),calc(${n}px * var(--fs)))`))
    .replace(/font-size:calc\(([\d.]+)px \* var\(--k,1\)\)/g, 'font-size:calc($1px * var(--k,1) * var(--fs))') // notebook pages
    .replace(/font-size:calc\(([^;]*var\(--u\)[^;]*)\)(?=[;}]|$)/g, (x, e) => v ? `font-size:calc((${e}) * var(${v}))` : x) + '}';
}) + '</style>');

// The Credits tab: who recorded the sounds, read from the table in sounds/README.md. A sound without a row there, or with a
// licence other than CC0 or CC BY, stops the build, so nothing ships uncredited.
const sounds = path.join(root, 'sounds'), clips = fs.readdirSync(sounds).filter(f => f.endsWith('.mp3')).sort();
const credits = new Map();
const readRows = f => new Map(fs.readFileSync(f, 'utf8').split('\n').map(l => l.split('|').map(c => c.trim())).filter(c => /^`.+\.mp3`$/.test(c[1])).map(c => [c[1].slice(1, -1), c]));
const credit = (f, [, , , from = '', licence = ''] = []) => {
  const a = /^\[(.+)\]\((https:\/\/freesound\.org\/people\/([^/]+)\/sounds\/\d+\/)\) by [^,]+(?:, (.+))?$/.exec(from), b = /^\[(.+)\]\((https:\/\/creativecommons\.org\/(?:publicdomain\/zero|licenses\/by)\/.+)\)$/.exec(licence);
  if (!a || !b) throw new Error('the README needs a row with a Freesound link and a CC0 or CC BY licence for ' + f);
  const had = credits.get(a[2]), edit = [...new Set([...(had ? had[3].split(', ') : []), a[4] || ''])].filter(Boolean).join(', ');
  credits.set(a[2], [a[1], decodeURIComponent(a[3]), a[2], edit, b[1], b[2]]);
};
{ const rows = readRows(path.join(sounds, 'README.md')); for (const f of clips) credit(f, rows.get(f)); }
// the orchestra's own table names files by pattern (women-*.mp3), and its text the instruments that came as a set
const orchDir = path.join(root, 'orchestra'), ORCH = JSON.parse(fs.readFileSync(path.join(orchDir, 'orchestra.json'), 'utf8'));
{
  const about = fs.readFileSync(path.join(orchDir, 'README.md'), 'utf8'); for (const i of Object.keys(ORCH)) if (!new RegExp('\\b' + i + '\\b').test(about)) throw new Error('orchestra/README.md needs to say where ' + i + ' comes from');
  for (const [f, row] of readRows(path.join(orchDir, 'README.md'))) credit(f, row);
}
const creditsJS = 'const SOUND_CREDITS = ' + JSON.stringify([...credits.values()]) + ';\n';

// Texts and numbers that Tachyon Edition reads too: take these files over unchanged.
const data = f => JSON.stringify(JSON.parse(fs.readFileSync(src('data/' + f), 'utf8'))), dataJS = `const PAPER = ${data('paper.json')}, LAB_IDS = ${data('lab.json')};\n`;

// Every module, whatever folder it is in, in the order of the file names: the number in front decides who comes first.
const modules = fs.readdirSync(src('js'), { recursive: true }).filter(f => f.endsWith('.js')).map(f => path.join(src('js'), f)).sort((a, b) => path.basename(a) < path.basename(b) ? -1 : 1);

// Subset fonts to exactly the glyphs the game uses.
import { execFileSync } from 'node:child_process';
{
  const jsAll = modules.map(f => fs.readFileSync(f, 'utf8')).join('') + creditsJS + dataJS;
  const used = new Set([...(jsAll + html)].filter(ch => ch.codePointAt(0) > 126));
  let base = '';
  for (let c = 0x20; c < 0x7f; c++) base += String.fromCharCode(c);
  base += '–—‘’“”…•′″ψΨφπθωγΔαβλτσμνεκρηζξχΩΣΛΓΘΞΠ⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻ⁿ₀₁₂₃₄₅₆₇₈₉ℏ';
  const text = base + [...used].join('');
  const F = path.join(root, 'fonts');
  const sub = (inp, out) => execFileSync('pyftsubset', [path.join(F, inp), '--text=' + text, '--flavor=woff2', '--output-file=' + path.join(F, out), '--layout-features=kern,liga,lnum,tnum,ccmp,mark,mkmk', '--no-hinting']);
  if (process.env.SUBSET !== '0') {
    sub('STIXTwoText-Regular.input.ttf', 'qtext-regular.woff2');
    sub('STIXTwoText-Italic.input.ttf', 'qtext-italic.woff2');
    sub('STIXTwoText-Bold.input.ttf', 'qtext-bold.woff2');
    sub('STIXTwoText-BoldItalic.input.ttf', 'qtext-bolditalic.woff2');
    sub('martian-mono.input.woff2', 'martian-mono.woff2');
    // handwriting (Caveat for notes, Reenie Beanie for scrawled margins): Latin only, so subset to what they have
    const latin = [...text].filter(ch => ch.codePointAt(0) < 0x2000 || '‘’“”–—…•′″'.includes(ch)).join('');
    for (const [i, o] of [['hand.input.woff2', 'hand.woff2'], ['hand-bold.input.woff2', 'hand-bold.woff2'], ['scrawl.input.woff2', 'scrawl.woff2']]) execFileSync('pyftsubset', [path.join(F, i), '--text=' + latin, '--flavor=woff2', '--output-file=' + path.join(F, o), '--layout-features=kern,liga,calt', '--no-hinting']);
    // Chakra Petch for the words and numbers during a run, Playfair Display for the title and nothing else, so only its letters
    for (const [i, o] of [['hud.input.woff2', 'hud.woff2'], ['hud-bold.input.woff2', 'hud-bold.woff2']]) execFileSync('pyftsubset', [path.join(F, i), '--text=' + text, '--flavor=woff2', '--output-file=' + path.join(F, o), '--layout-features=kern,ccmp,mark,mkmk', '--no-hinting']);
    execFileSync('pyftsubset', [path.join(F, 'title.input.woff2'), '--text=Schrödinger’s Bullet Hell', '--flavor=woff2', '--output-file=' + path.join(F, 'title.woff2'), '--layout-features=kern,liga', '--no-hinting']);
    // all digits as wide as each other, or the score shakes while it counts; and neither subset may keep its font's reserved name
    execFileSync('python3', ['-c', `
import sys
from fontTools.ttLib import TTFont
for p in sys.argv[1:]:
    f = TTFont(p); name = 'Qtitle' if p.endswith('title.woff2') else 'Qhud'
    if name == 'Qhud':
        c, h, g = f.getBestCmap(), f['hmtx'], f['glyf']; w = max(h[c[d]][0] for d in range(48, 58))
        for d in range(48, 58):
            n = c[d]; a, l = h[n]; dx = (w - a) // 2; g[n].coordinates.translate((dx, 0)); g[n].recalcBounds(g); h[n] = (w, l + dx)
        for t in ('GPOS',):
            if t in f: del f[t]
    for r in f['name'].names:
        if r.nameID in (1, 3, 4, 6, 16): r.string = name
    f.flavor = 'woff2'; f.save(p)
`, path.join(F, 'hud.woff2'), path.join(F, 'hud-bold.woff2'), path.join(F, 'title.woff2')]);
    // the math face is only a fallback: keep just the glyphs the text or mono faces lack
    const missing = execFileSync('python3', ['-c', `
import sys
from fontTools.ttLib import TTFont
a = TTFont(sys.argv[1]).getBestCmap(); b = TTFont(sys.argv[2]).getBestCmap()
print(''.join(ch for ch in sys.argv[3] if ord(ch) not in a or ord(ch) not in b))
`, path.join(F, 'qtext-regular.woff2'), path.join(F, 'martian-mono.woff2'), text]).toString().trim();
    execFileSync('pyftsubset', [path.join(F, 'STIXTwoMath.input.ttf'), '--text=' + missing + '⟩⟨√ℏ', '--flavor=woff2', '--output-file=' + path.join(F, 'qmath.woff2'), '--layout-features=kern,ccmp,mark,mkmk', '--no-hinting']);
  }
  // STIX Two Math ships huge Windows metrics (winAscent 2200 / winDescent 1700) so stacked
  // math never clips. Browsers on Windows use those for line boxes, which made every line
  // with a ⟩ or √ four times taller. Normalise them to the text face and prefer typo metrics.
  execFileSync('python3', ['-c', `
import sys
from fontTools.ttLib import TTFont
for p in sys.argv[1:]:
    f = TTFont(p)
    o, h = f['OS/2'], f['hhea']
    o.usWinAscent, o.usWinDescent = 1047, 441
    o.sTypoAscender, o.sTypoDescender, o.sTypoLineGap = 762, -238, 0
    h.ascent, h.descent, h.lineGap = 762, -238, 0
    o.fsSelection |= (1 << 7)
    f.flavor = 'woff2'
    f.save(p)
`, path.join(F, 'qmath.woff2')]);
}
const fonts = {
  FONT_QTEXT_REGULAR: b64('qtext-regular.woff2'),
  FONT_QTEXT_ITALIC: b64('qtext-italic.woff2'),
  FONT_QTEXT_BOLD: b64('qtext-bold.woff2'),
  FONT_QTEXT_BOLDITALIC: b64('qtext-bolditalic.woff2'),
  FONT_QMATH: b64('qmath.woff2'),
  FONT_QMONO: b64('martian-mono.woff2'),
  FONT_HAND: b64('hand.woff2'),
  FONT_HAND_BOLD: b64('hand-bold.woff2'),
  FONT_SCRAWL: b64('scrawl.woff2'),
  FONT_HUD: b64('hud.woff2'),
  FONT_HUD_BOLD: b64('hud-bold.woff2'),
  FONT_TITLE: b64('title.woff2'),
};
for (const [k, v] of Object.entries(fonts)) html = html.split('{{' + k + '}}').join(v);

let js = '(function(){\n"use strict";\n';
// the recordings in sounds/, packed in as base64: CLIPS['meow-happy-1']
js += creditsJS + dataJS;
js += 'const CLIPS = ' + JSON.stringify(Object.fromEntries(clips.map(f => [f.slice(0, -4), fs.readFileSync(path.join(sounds, f)).toString('base64')]))) + ';\n';
// the orchestra: which recordings there are goes into the script; the recordings go last on the page, one 'name base64' line each
js += 'const ORCH = ' + JSON.stringify(ORCH) + ';\n';
const orch = Object.values(ORCH).flatMap(i => i.s.map(s => s[1] + ' ' + fs.readFileSync(path.join(orchDir, s[1] + '.mp3')).toString('base64'))).join('\n');
for (const f of modules) js += `\n// ===== ${path.basename(f)} =====\n` + fs.readFileSync(f, 'utf8') + '\n';
js += '\n})();\n';
if (js.includes('</script')) throw new Error('JS contains </script');
// minify the shipped page (MIN=0 keeps it readable for debugging)
const srcBytes = js.length;
if (process.env.MIN !== '0') {
  const esbuild = (await import('esbuild')).default;
  js = esbuild.transformSync(js, { minify: true, target: 'es2020', legalComments: 'none' }).code;
  html = html.replace(/<style>([\s\S]*?)<\/style>/, (m, css) => '<style>' + esbuild.transformSync(css, { loader: 'css', minify: true }).code + '</style>');
}
html = html.split('{{SCRIPT}}').join(js).split('{{ORCH}}').join(orch).replace('<script type="text/plain" id="orch">', m => '<!-- Some of the recordings below:\n' + fs.readFileSync(path.join(orchDir, 'LICENSE-Fluid.txt'), 'utf8') + '-->\n' + m); // the MIT licence wants its text to travel along

fs.mkdirSync(path.join(root, 'dist'), { recursive: true });
fs.writeFileSync(path.join(root, 'dist', 'schrodinger.html'), html);

// Local harness that mimics the artifact skeleton for testing.
const harness = `<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><style>:root{color-scheme:light;padding-top:env(safe-area-inset-top,0px);padding-bottom:env(safe-area-inset-bottom,0px)}body{margin:0;font:14px system-ui,sans-serif}img{max-width:100%}[hidden]{display:none!important}</style></head><body>${html}</body></html>`;
fs.mkdirSync(path.join(root, 'test'), { recursive: true });
fs.writeFileSync(path.join(root, 'test', 'harness.html'), harness);
// Also a plain JS file for syntax checks
fs.writeFileSync(path.join(root, 'test', 'bundle.js'), js);
console.log('built', (html.length / 1024).toFixed(1) + 'KB', 'js source', (srcBytes / 1024).toFixed(1) + 'KB', 'shipped', (js.length / 1024).toFixed(1) + 'KB', modules.length, 'modules');
