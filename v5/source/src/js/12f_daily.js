// ---------- the daily experiment: one seeded run a day, the same for everyone ----------
// Endless rules on Graduate, no grant-office upgrades. The waves, laws, drops, boss attacks, weather, discoveries and every
// measurement roll come from sequences seeded by the date (see Seeded in 00_util). The first attempt each day is the one that
// counts; later attempts are practice. A link with ?daily=YYYY-MM-DD opens that day's run, so friends can play yours.
const PAGES_URL = 'https://aarushhdixitt.github.io/schrodingers-bullet-hell/';
const MON = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
const Daily = {
  today() { const d = new Date(); return d.getFullYear() + '-' + String(d.getMonth() + 1).padStart(2, '0') + '-' + String(d.getDate()).padStart(2, '0'); },
  // a real date, not after tomorrow (a friend a timezone ahead may send tomorrow's)
  valid(s) {
    if (!/^\d{4}-\d{2}-\d{2}$/.test(s || '')) return false;
    const [y, m, d] = s.split('-').map(Number), t = new Date(y, m - 1, d);
    return t.getFullYear() === y && t.getMonth() === m - 1 && t.getDate() === d && y >= 2026 && t.getTime() <= Date.now() + 2 * 86400000;
  },
  label(s) { const [y, m, d] = s.split('-').map(Number); return d + ' ' + MON[m - 1] + ' ' + y; },
  short(s) { const [, m, d] = s.split('-').map(Number); return d + ' ' + MON[m - 1]; },
  all() { return Save.d.daily || (Save.d.daily = {}); },
  rec(s) { return this.all()[s] || null; },
  link(s) {
    const here = /github\.io$/.test(location.hostname) && /^https?:$/.test(location.protocol);
    return (here ? location.origin + location.pathname : PAGES_URL + 'v5/') + '?daily=' + s;
  },
  // the title-page button and the briefing
  refresh() {
    const b = $('b-daily'); if (!b) return;
    const r = this.rec(this.today());
    b.textContent = 'Daily · ' + (r ? (r.first.s < 1e6 ? fmtInt(r.first.s) : (r.first.s / 1e6).toFixed(1) + 'M') : this.short(this.today()));
    b.setAttribute('aria-label', 'Daily experiment, ' + this.short(this.today()) + (r ? ', your first attempt scored ' + fmtInt(r.first.s) : ''));
    if (typeof withIcon === 'function') withIcon(b, 'calendar');
  },
  open(s) {
    s = this.valid(s) ? s : this.today();
    this.pending = s;
    const r = this.rec(s), today = s === this.today();
    $('daily-d').textContent = this.label(s) + (today ? ' · today' : '');
    $('daily-h').textContent = 'Daily experiment';
    $('daily-p').textContent = (today ? 'Everyone gets the same run today' : 'Everyone who plays this date gets the same run') + ': the same laws, the same drops, the same boss attacks and the same luck when a bullet touches you. Graduate difficulty, no grant-office upgrades.';
    $('daily-r').textContent = r ? `Your first attempt: wave ${r.first.w}, ${fmtInt(r.first.s)} points. Anything more is practice${r.tries > 1 ? ' (best ' + fmtInt(r.best.s) + ' in ' + r.tries + ' tries)' : ''}.` : 'Your first attempt is the one that counts.';
    $('b-daily-go').textContent = r ? 'Practise' : 'Begin';
    $('b-daily-today').hidden = today;
    $('scr-daily').hidden = false; $('b-daily-go').focus();
  },
  close() { $('scr-daily').hidden = true; },
  go() {
    const s = this.pending || this.today(), old = !Calib.on && RunSave.load(), b = $('b-daily-go');
    if (old && !b.sure) { UI.sure('b-daily-go', () => {}, 'This ends your saved run (' + RunSave.where(old) + ', ' + RunSave.what(old) + ').', 'daily-r'); return; }
    if (old) { if (performance.now() - b.sure.t < 250) return; UI.unsure(b); }
    this.close(); UI.start(1, 'arcade', { variant: 'endless', diff: 'graduate', daily: s });
  },
  // the run is over: the first attempt is kept, the best is noted
  end(score, wave, time, maxCats) {
    const s = Game.daily; if (!s || !Save.d) return null;
    const A = this.all(), e = { s: score, w: wave, t: Math.round(time), c: maxCats, at: Date.now() };
    let r = A[s], first = false;
    if (!r) { r = A[s] = { first: e, best: e, tries: 0 }; first = true; }
    r.tries++; if (score > r.best.s) r.best = e;
    // keep the last 60 days
    const keys = Object.keys(A).sort(); while (keys.length > 60) delete A[keys.shift()];
    return { first, r };
  },
  shareText() {
    const s = Game.daily, r = this.rec(s), st = Game.stats, practice = r && r.tries > 1;
    return `Schrödinger’s Bullet Hell · Daily ${this.label(s)}${practice ? ' (practice)' : ''}: wave ${Game.wave}, ${fmtInt(Game.score)} points, ${st.maxBranches} cat${st.maxBranches === 1 ? '' : 's'} at once.\nPlay the same run: ${this.link(s)}`;
  },
  // ?daily or ?daily=2026-11-28 in the address: offer that run once the game has loaded
  fromUrl() {
    let q = null; try { q = new URLSearchParams(location.search).get('daily'); } catch (e) {}
    if (q === null) return false;
    this.open(q || this.today());
    try { history.replaceState(null, '', location.pathname + location.hash); } catch (e) {}
    return true;
  },
};
