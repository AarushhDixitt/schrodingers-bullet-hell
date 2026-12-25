// ---------- the announcer: one message in the middle of the screen at a time ----------
// Everything that used to stack up in the centre (wave cards, boss attacks, laws, space weather, deaths) goes through here.
// Priority: 5 death/ending · 4 boss · 3 new wave or experiment · 2 laws, weather, elites · 1 small news (wave clear, shapes).
// A message stays at least 2 s and fades in place. A higher priority cuts in once the current one has been readable for a moment;
// a cut wave card goes back in the queue. Low-priority messages that wait too long are dropped, so nothing arrives stale.
const CARD_FADE = 0.4; // a card's last moments: it fades and the run is already moving
const ANN_STALE = [0, 3, 5, 12, 12, 12];
const Announce = {
  cur: null, q: [],
  clear() { this.cur = null; this.q.length = 0; Game.card = null; },
  push(a) {
    if (Game.mode === 'attract') return;
    a.t = 0; a.age = 0; a.key = a.kind === 'card' ? 'card:' + (a.n || 0) : a.title;
    if (this.cur && this.cur.key === a.key) { if (a.kind !== 'card') { this.cur.sub = a.sub; this.cur.t = Math.min(this.cur.t, 0.4); } return; } // the same news again: keep it up
    const qi = this.q.findIndex(x => x.key === a.key); if (qi >= 0) this.q.splice(qi, 1);
    if (!this.cur) return this.show(a);
    const c = this.cur;
    if (a.prio >= 5 || (a.prio > c.prio && (c.t > 0.8 || c.prio <= 1))) {
      if (c.kind === 'card' && c.t < c.dur * 0.6 && a.prio < 5) { c.t = 0; this.q.unshift(c); }
      return this.show(a);
    }
    this.q.push(a); this.q.sort((x, y) => y.prio - x.prio);
    if (this.q.length > 6) this.q.length = 6;
  },
  show(a) { this.cur = a; Game.card = a.kind === 'card' ? a : null; if (a.kind === 'card') Game.howT = 0; },
  skip() { if (this.cur) this.cur.t = Math.max(this.cur.t, this.cur.dur - CARD_FADE); },
  tick(dt) {
    for (let i = this.q.length - 1; i >= 0; i--) { const a = this.q[i]; if ((a.age += dt) > ANN_STALE[a.prio]) this.q.splice(i, 1); }
    if (this.cur && (this.cur.t += dt) >= this.cur.dur) { this.cur = null; Game.card = null; }
    if (!this.cur && this.q.length) this.show(this.q.shift());
  },
};
// a card holds the run still, so any card can be skipped with a key, click or tap once it has been up for a moment
for (const ev of ['keydown', 'pointerdown']) window.addEventListener(ev, e => {
  const c = Announce.cur; if (!c || c.kind !== 'card' || Game.state !== 'playing' || c.t < (c.exp ? 0.8 : 0.5)) return;
  if (ev === 'keydown' && (e.code === 'Escape' || e.repeat)) return;
  Announce.skip();
}, true);
