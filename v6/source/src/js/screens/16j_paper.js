// ---------- one page about the run that just ended, as a paper, and the obituary of a cat that didn't die ----------
// The words are in src/data/paper.json, the same file as in Tachyon Edition; its first line says how a line decides when it fits.
const Paper = {
  nums: {}, texts: {}, sheet: null,
  fits(when) { return when.split(' ').every(q => { const m = /^(\w+)([<>=])(.+)$/.exec(q); if (!m) return true; const a = this.nums[m[1]] || 0, b = +m[3]; return m[2] === '<' ? a < b : m[2] === '>' ? a > b : a === b; }); },
  filled(s) { return s.replace(/\{(\w+)(?::([^:}]+):([^}]+))?\}/g, (_, k, one, more) => { if (k in this.texts) return this.texts[k]; const n = this.nums[k] || 0; return fmtInt(n) + (more ? ' ' + (n === 1 ? one : more) : ''); }); },
  // the first `take` lines that fit. Those without a condition come last, in any order. general: at least so many of them
  some({ lines, take = 1, general = 0 }) {
    let sure = lines.filter(l => Array.isArray(l) && this.fits(l[0])).map(l => pick(l.slice(1))); const any = shuffle(lines.filter(l => !Array.isArray(l)));
    sure = sure.slice(0, Math.max(0, take - Math.min(general, any.length))); return [...sure, ...any].slice(0, take).map(s => this.filled(s));
  },
  write(won, title) {
    const S = Game.stats, L = S.lucky || { n: 0, p: 0 }, cat = won ? Player.name : S.deadName || Player.name, lost = [...new Set(S.lost.map(c => c.name).reverse())].filter(n => n && n !== cat), few = lost.slice(0, 3), c = L.cause || '';
    this.nums = { won: +won, cats: S.maxBranches, splits: S.splits, folds: S.folds, perfect: S.perfect, lost: lost.length, survived: S.survived, kills: S.kills, bosses: S.bossKills, wave: Game.wave, seconds: S.time, deaths: S.deaths, grazes: S.grazes, found: Mods.list().length, level: diffRank(Game.diffId), luck: L.n > 1 ? Math.round(L.p * 100) : 0, luckwave: L.wave, luckcats: L.n };
    const line = Math.floor(Math.abs(S.log10p * 1e5 + Game.score) % 0xffffff);
    this.texts = { cat, cause: causeLine(S.lastCause || 'bullet'), time: fmtTime(S.time), odds: fmtOddsLog(S.log10p), difficulty: DIFFS[Game.diffId].name, luckcause: c === 'bullet' ? 'a bullet' : !c || isBody(c) || /^the /i.test(c) ? c : 'the ' + c, names: few.length > 1 ? few.slice(0, -1).join(', ') + ' and ' + few[few.length - 1] : few[0] || '', timeline: '0x' + line.toString(16).toUpperCase().padStart(6, '0') };
    this.sheet = { won, title, no: '2611.' + String(line % 1e5).padStart(5, '0'), hue: Player.branches[0] ? Player.ci(Player.branches[0]) : 0, authors: [cat, ...few, ...(lost.length > 3 ? [lost.length - 3 + ' more'] : [])],
      parts: PAPER.parts.map(p => ({ id: p.id, h: p.h, text: this.some(p).join(' ') })), refs: PAPER.refs.map(r => this.filled(r)), comments: this.some(PAPER.comments), verdict: this.some({ lines: PAPER.verdicts })[0] };
  },
  alive() { return PAPER.alive.map(p => this.some(p).join(' ')).join('\n\n'); },
  open(from) {
    const P = this.sheet, A = P.authors, by = $('s1-by'), small = el('small'), left = $('s1-left'), right = $('s1-right'), sup = n => el('sup', '', n);
    $('s1-id').textContent = P.no; $('s1-title').textContent = P.title;
    by.textContent = ''; A.forEach((a, i) => { by.append((i ? i + 1 === A.length ? ' and ' : ', ' : '') + a); if (!i) by.append(sup('1')); }); if (A.length > 1) by.append(sup('2'));
    small.append(sup('1'), 'Inside the box'); if (A.length > 1) small.append(' ', sup('2'), PAPER.former); by.append(small);
    const st = $('s1-stamp'); st.textContent = P.verdict; st.classList.toggle('ok', P.won);
    left.textContent = right.textContent = '';
    for (const p of P.parts) { if (p.id === 'abstract') { $('s1-abs').textContent = ''; $('s1-abs').append(el('b', '', p.h), ' ' + p.text); continue; } (p.id === 'intro' || p.id === 'methods' ? left : right).append(el('h3', '', p.h), el('p', '', p.text)); }
    const fig = el('figure'), cv = el('canvas'); fig.append(cv, el('figcaption', '', PAPER.figure)); left.append(fig);
    const ol = el('ol', 's1-refs'); P.refs.forEach((r, i) => { const li = el('li'); li.append(el('span', '', `[${i + 1}] `)); r.split(/(\*\*.+?\*\*|\*.+?\*)/).forEach(s => li.append(/^\*\*/.test(s) ? el('b', '', s.slice(2, -2)) : /^\*/.test(s) ? el('i', '', s.slice(1, -1)) : s)); ol.append(li); }); right.append(el('h3', '', 'References'), ol);
    const rev = $('s1-rev'); rev.textContent = ''; for (const c of P.comments) rev.append(el('li', '', c)); handwrite(rev.children);
    Screens.open('scr-paper', from); this.figure(cv); $('b-paper-back').focus();
  },
  // the cat on squared paper with a ruler, as if that helped
  figure(cv) {
    const w = cv.clientWidth, h = cv.clientHeight, k = Math.min(3, devicePixelRatio || 1), c = cv.getContext('2d'), t0 = performance.now(); cv.width = w * k; cv.height = h * k;
    const paint = () => {
      if ($('scr-paper').hidden || !cv.isConnected) return;
      c.setTransform(k, 0, 0, k, 0, 0); c.clearRect(0, 0, w, h); c.strokeStyle = 'rgba(236,231,255,.08)'; c.lineWidth = 1; c.beginPath();
      for (let x = w / 2 - 112; x <= w / 2 + 112; x += 14) { c.moveTo(x, 4); c.lineTo(x, h - 14); } for (let y = 4; y < h - 12; y += 14) { c.moveTo(w / 2 - 112, y); c.lineTo(w / 2 + 112, y); } c.stroke();
      drawCat(c, this.sheet.hue, this.sheet.won ? 3 : 0, w / 2, h / 2 - 4, Math.min(76, h - 26), CALM ? null : (performance.now() - t0) / 1000, 1);
      c.strokeStyle = 'rgba(236,231,255,.55)'; c.beginPath(); c.moveTo(w / 2 - 56, h - 6); c.lineTo(w / 2 + 56, h - 6); for (const s of [-56, 56]) { c.moveTo(w / 2 + s, h - 10); c.lineTo(w / 2 + s, h - 2); } c.stroke();
      if (!CALM) requestAnimationFrame(paint);
    }; paint();
  },
};
