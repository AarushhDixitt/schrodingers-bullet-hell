// ---------- a Laboratory setup as a short code: the same codes as in Tachyon Edition. L is src/data/lab.json ----------
// LAB1, then five bits a letter: 32 for the laws, 5 for the boss, 3 for the number of cats, 8 for the cheats, 6 for how many things,
// 11 for each thing (which one, how many), and two letters at the end that notice a mistake.
const LAB_LETTERS = '0123456789ABCDEFGHJKMNPQRSTVWXYZ';
const labSum = (v, n) => { let h = 7; for (let i = 0; i < n; i++) h = (h * 31 + v[i]) % 1021; return h; };
function writeLab(L, s) { // s: {laws: [], boss: '', cats: 0 or 5..8, cheats: [], things: [[id, n], ...]}
  const bits = [], put = (x, n) => { while (n--) bits.push(Math.floor(x / 2 ** n) % 2); };
  let laws = 0; for (const l of s.laws) { const k = L.laws.indexOf(l); if (k >= 0 && k < 32) laws += 2 ** (31 - k); } put(laws, 32); put(L.bosses.indexOf(s.boss) + 1, 5); put(s.cats >= 5 && s.cats <= 8 ? s.cats - 4 : 0, 3);
  let ch = 0; for (const q of s.cheats) { const k = L.cheats.indexOf(q); if (k >= 0 && k < 8) ch += 2 ** (7 - k); } put(ch, 8);
  const t = s.things.map(([id, n]) => [L.things.indexOf(id), Math.min(16, n)]).filter(([k, n]) => k >= 0 && k < 128 && n > 0).slice(0, 63); put(t.length, 6); for (const [k, n] of t) { put(k, 7); put(n - 1, 4); }
  while (bits.length % 5) bits.push(0); const v = []; for (let i = 0; i < bits.length; i += 5) v.push(parseInt(bits.slice(i, i + 5).join(''), 2)); const h = labSum(v, v.length); v.push(h >> 5, h % 32);
  return 'LAB1' + v.map((x, i) => (i % 5 ? '' : '-') + LAB_LETTERS[x]).join('');
}
function readLab(L, text) { // null: not a lab code, or one with a mistake in it
  const up = text.toUpperCase(), at = up.indexOf('LAB1-'); if (at < 0) return null; const v = [];
  for (let c of up.slice(at + 5)) { if (c === '-') continue; if (c === 'O') c = '0'; if (c === 'I' || c === 'L') c = '1'; const k = LAB_LETTERS.indexOf(c); if (k < 0) break; v.push(k); }
  if (v.length < 13) return null; const n = v.length - 2; if (labSum(v, n) !== v[n] * 32 + v[n + 1]) return null;
  let bit = 0, all = true; const get = k => { let x = 0; while (k--) { if (Math.floor(bit / 5) >= n) { all = false; return 0; } x = x * 2 + (v[Math.floor(bit / 5)] >> (4 - bit % 5) & 1); bit++; } return x; };
  const r = {laws: [], boss: '', cats: 0, cheats: [], things: []}, laws = get(32); L.laws.forEach((l, k) => { if (Math.floor(laws / 2 ** (31 - k)) % 2) r.laws.push(l); });
  const b = get(5); if (b > L.bosses.length) return null; if (b) r.boss = L.bosses[b - 1]; const q = get(3); if (q > 4) return null; r.cats = q ? q + 4 : 0;
  const ch = get(8); L.cheats.forEach((c, k) => { if (ch >> (7 - k) & 1) r.cheats.push(c); }); for (let k = get(6); k && all; k--) { const i = get(7), m = get(4); if (i >= L.things.length) return null; r.things.push([L.things[i], m + 1]); }
  return all ? r : null;
}
