// Save codes: every text comes back exactly, and a code that was changed, cut or made up is refused.
// "node test/codes.mjs write <folder>" also writes test codes for the C++ version.
import fs from 'node:fs'; import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname), Codes = new Function(fs.readFileSync(path.join(root, '../src/js/meta/01e_codes.js'), 'utf8') + '; return Codes;')();
let bad = 0; const check = (name, ok, v = '') => { if (!ok) bad++; console.log((ok ? 'ok   ' : 'FAIL ') + name, v); };
const back = t => { try { return Codes.unpack(Codes.pack(t)) === t; } catch (e) { return false; } }, refused = c => { try { Codes.unpack(c); return false; } catch (e) { return true; } };
let seed = 7; const rnd = n => (seed = Math.imul(seed, 1103515245) + 12345 >>> 0, (seed >>> 8) % n);
const save = JSON.stringify({ v: 4, cites: 12345, medals: 67, life: { runs: 40, time: 51234.5, tally: {} }, rec: Object.fromEntries(['campaign', 'endless', 'rush', 'programme', 'daily'].flatMap(v => ['highschool', 'undergrad', 'graduate', 'postdoc', 'reviewer2', 'nobel'].map((d, i) => [v + ':' + d, { score: 123456 * (i + 1), wave: 7 * i, runs: 3 + i, clears: i & 1, fastest: 900 + i, kills: 4000 + 17 * i }]))), hist: Array.from({ length: 30 }, (_, i) => ({ d: 1798000000000 + i * 777777, v: 'campaign', df: 'graduate', s: 51234 + i * 991, w: 4 + i, t: 300 + i, k: 200 + i, o: i % 3 ? 'bullet' : 'a proton' })), names: ['Schrödinger', 'Łukasz ħ', '🐈‍⬛', 'a"b\\c'] });
const list = { empty: '{}', short: '{"v":4,"cites":12,"medals":0}', repeats: JSON.stringify({ v: 4, x: 'cat'.repeat(300) }), letters: JSON.stringify({ v: 4, n: 'Schrödinger ħ ⟨ψ|φ⟩ 🐈‍⬛ – “x”' }), save };
for (const [k, t] of Object.entries(list)) check('comes back exactly: ' + k, back(t), t.length + ' letters, code ' + Codes.pack(t).length);
let ok = true; for (let n = 0; n < 300; n++) { let t = ''; const m = rnd(700), a = 1 + rnd(90); for (let i = 0; i < m; i++) t += String.fromCharCode(32 + rnd(a)); ok = ok && back(t); } check('300 random texts', ok);
ok = back('x'.repeat(200000)) && back(Array.from({ length: 90000 }, () => String.fromCharCode(32 + rnd(90))).join('') + save + save); check('very long texts, repeats far apart', ok);
const c = Codes.pack(list.save), hex = '0123456789ABCDEF';
ok = true; for (let i = 6; i < c.length; i++) ok = ok && refused(c.slice(0, i) + hex[(hex.indexOf(c[i]) + 1 + rnd(15)) % 16] + c.slice(i + 1)); check('any one digit changed is refused', ok, c.length - 6 + ' digits tried');
ok = true; for (let i = 6; i < c.length; i += 3) ok = ok && refused(c.slice(0, i)); check('cut short is refused', ok);
ok = true; for (let i = 0; i < 2000; i++) { let t = 'QCAT5-'; for (let k = 26 + 2 * rnd(60); k--;) t += hex[rnd(16)]; ok = ok && refused(t); } check('made-up codes are refused', ok);
check('small letters and line breaks are fine', Codes.unpack(c.toLowerCase().replace(/(.{60})/g, '$1\r\n ')) === list.save);
check('nothing readable in it', !Buffer.from(c.slice(6), 'hex').toString('latin1').includes('cites'));
if (process.argv[2] === 'write') { const out = Object.entries(list).map(([name, text]) => ({ name, text, code: Codes.pack(text) })); fs.writeFileSync(path.join(process.argv[3], 'test-codes.json'), JSON.stringify({ good: out, refused: [c.slice(0, -1), c.slice(0, -2), c.slice(0, 40) + (c[40] === 'A' ? 'B' : 'A') + c.slice(41), 'QCAT5-', 'QCAT5-00', 'QCAT4-eyJ2Ijo0fQ=='] }, null, 1)); }
console.log(bad ? bad + ' FAILED' : 'ALL PASSED'); process.exit(bad ? 1 : 0);
