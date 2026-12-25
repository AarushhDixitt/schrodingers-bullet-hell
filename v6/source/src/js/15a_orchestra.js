// ---------- the orchestra: recorded instruments playing written scores that follow the fight ----------
// ORCH (orchestra/orchestra.json) lists the recordings: g loudness, a attack and r release (s), k how long a plucked note rings at least, u unpitched, and
// s: [MIDI note or variant, file, start, length, loop start, loop end, tuning in cents].
// The recordings themselves are the last thing on the page (#orch), after the game's script, so the game starts before they
// have arrived. Until a score's instruments are ready its old synthesised track plays.
const SEATS = { // where each one sits: [left to right, how much of the hall you hear]
  violins: [-0.45, 0.5], violas: [-0.12, 0.5], celli: [0.32, 0.45], basses: [0.45, 0.35], violinsPizz: [-0.4, 0.45], celliPizz: [0.28, 0.4], harp: [-0.6, 0.55],
  flute: [-0.12, 0.6], oboe: [0.12, 0.55], clarinet: [-0.2, 0.55], bassoon: [0.2, 0.5], horn: [-0.35, 0.75], trumpet: [0.3, 0.6], trombone: [0.48, 0.6], tuba: [0.55, 0.5],
  glockenspiel: [-0.55, 0.7], marimba: [0.5, 0.45], timpani: [0.08, 0.6], timpaniRoll: [0.08, 0.6], cymbal: [0.15, 0.5], bassdrum: [-0.05, 0.5], snare: [-0.15, 0.4], snareRoll: [-0.15, 0.45], triangle: [-0.3, 0.6], woodblock: [0.35, 0.45],
  piano: [-0.1, 0.45], choir: [0, 0.8], oohs: [0.1, 0.9], organ: [0, 0.7], celesta: [-0.35, 0.65], vibes: [0.35, 0.6], taiko: [0, 0.5], gong: [0.1, 0.6],
  harpsichord: [0.12, 0.45], upright: [0.15, 0.25], epiano: [-0.22, 0.45], musicbox: [-0.25, 0.75], tubular: [0.4, 0.8], tremolo: [-0.2, 0.6], muted: [0.25, 0.6], perc: [0.3, 0.35],
  blip: [0.4, 0.6], reply: [-0.5, 0.6], pulse: [-0.05, 0.25], tick: [-0.5, 0.35], theremin: [0.05, 0.85], relay: [0.3, 0.3], sonar: [-0.15, 0.7], acid: [0.1, 0.25], wobble: [0, 0.2], hum: [0, 0.3],
};
// the laboratory, made on the spot: a readout that blips and a second one that replies from the other side, a soft sequencer, a Geiger counter,
// a theremin, the relays of an old computer, a sonar, a synth bass with a squelch (acid) and one that swings once a beat (wobble), and
// the hum of a machine
const GADGETS = ['blip', 'reply', 'pulse', 'tick', 'theremin', 'relay', 'sonar', 'acid', 'wobble', 'hum'], ECHOES = ['blip', 'reply', 'sonar', 'celesta'];
const NOTE = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
const CHORDS = { '': [0, 4, 7], m: [0, 3, 7], dim: [0, 3, 6], sus4: [0, 5, 7], maj7: [0, 4, 7, 11], 7: [0, 4, 7, 10], m7: [0, 3, 7, 10], '7sus4': [0, 5, 7, 10], add9: [0, 4, 7, 14], m6: [0, 3, 7, 9], 6: [0, 4, 7, 9], 5: [0, 7], sus2: [0, 2, 7], aug: [0, 4, 8], dim7: [0, 3, 6, 9], m7b5: [0, 3, 6, 10], madd9: [0, 3, 7, 14] };
const pitchOf = s => { const m = /^([A-G])([#b]?)(-?\d)?$/.exec(s); if (!m) throw new Error('not a note: ' + s); return NOTE[m[1]] + (m[2] === '#' ? 1 : m[2] === 'b' ? -1 : 0) + (m[3] === undefined ? 0 : 12 * (+m[3] + 1)); };

// ----- scores -----
// A score is data: { bpm, div: steps in a beat, bar: steps in a bar, form: [section names], loop: where it goes back to,
// jump: { boss phase: section }, lift: { boss phase: semitones up }, sec: { name: { ch: chords, p: parts } } }.
// ch: bars split by |, a bar's chords share it evenly, % holds the last one.  A part is [kind, instruments, what, options]:
//   mel   notes, 'E5:6 r:2 G5+B5:8' (length in steps, ! for an accent). A bare number is a note of the score's scale, 1 its root; plus: -2 adds a voice
//         that many scale notes away, late: steps behind (a canon)
//   theme the title's tune in the score's own key and scale: o semitones up, second: its other voice, late: steps behind (a canon)
//   pad   the chords, held: 'violins:2 violas:1' says how many notes each takes; lo, hi the range
//   comp  the chords, struck together at every x, like pad otherwise
//   ost   chord tones by number, 0 the root, climbing through the octaves; lo the lowest root, n: 4 with the seventh too
//   bass  the chord's bass note wherever there is an x; = holds it to the next one
//   hit   unpitched: 'cymbal.crash', or k s h for the synthesised kick, snare and hat; x or 1 to 9 is how hard, for tick how likely
// swing: how much later (in steps) every second step comes
//   dice  a random one of six chord tones at every x
// options: x left out on phones, which get a smaller orchestra, v how hard (0 to 1), at / to the lowest and highest level it plays at, q cats in superposition needed, len, a attack
function compileScore(S) {
  if (S.ready) return S;
  const insts = new Set(), names = s => s.split(' ').map(x => { const [n, k] = x.split(':'); return [n, +k || 1]; });
  const tune = TRACKS.menu.mel, scale = S.scale && SCALES[S.scale], deg = d => S.root + scale[((d % 7) + 7) % 7] + 12 * Math.floor(d / 7);
  for (const [name, sec] of Object.entries(S.sec)) {
    const spans = [], where = 'score ' + S.name + ', ' + name;
    sec.ch.split('|').forEach((bar, b) => {
      const cs = bar.trim().split(/\s+/);
      cs.forEach((c, i) => {
        const len = S.bar / cs.length, at = b * S.bar + i * len;
        if (c === '%') { spans[spans.length - 1].len += len; return; }
        const m = /^([A-G][#b]?)(maj7|madd9|m7b5|m7|m6|7sus4|sus4|sus2|add9|aug|dim7|dim|m|7|6|5)?(?:\/([A-G][#b]?))?$/.exec(c); if (!m) throw new Error(where + ': chord ' + c);
        const r = pitchOf(m[1]); spans.push({ at, len, root: (r + 12) % 12, tones: CHORDS[m[2] || ''], bass: (pitchOf(m[3] || m[1]) + 12) % 12 });
      });
    });
    const len = sec.len = sec.ch.split('|').length * S.bar, at = sec.at = Array.from({ length: len }, () => []);
    const chordAt = k => spans.find(c => k >= c.at && k < c.at + c.len), up = (pc, lo) => lo + (((pc - lo) % 12) + 12) % 12;
    for (const [kind, who, what, o = {}] of sec.p) {
      const base = { v: o.v ?? 0.5, at: o.at || 1, to: o.to || 9, q: o.q || 0, a: o.a, cr: o.cr, x: o.x }, put = (k, i, m, l, x) => { if (k < len) at[k].push({ ...base, i, m, len: Math.min(l, len - k), ...x }); };
      const list = names(who); for (const [n] of list) { const i = n.split('.')[0]; if (ORCH[i]) insts.add(i); else if (!'ksh'.includes(i) && !GADGETS.includes(i)) throw new Error(where + ': no instrument ' + i); }
      if (kind === 'mel') {
        let k = 0, was = 0;
        for (const tok of what.trim().split(/\s+/)) {
          if (tok === '|') { if (k % S.bar) throw new Error(where + ', ' + who + ': bar ends at step ' + k); continue; }
          const m = /^([^:]+):(\d+)(!?)$/.exec(tok); if (!m) throw new Error(where + ': ' + tok);
          const ns = m[1] === 'r' ? [] : m[1].split('+').flatMap(n => /^-?\d+$/.test(n) ? [deg(n - 1), ...(o.plus ? [deg(n - 1 + o.plus)] : [])] : [pitchOf(n)]).map(n => n + (o.o || 0));
          for (const n of ns) for (const [i] of list) put(k + (o.late || 0), i, n, +m[2] * (o.len || 1), { from: was, ...(m[3] ? { v: Math.min(1, base.v * 1.25) } : {}) });
          was = ns[0] || 0; k += +m[2];
        }
        if (k % S.bar || k > len) throw new Error(where + ', ' + who + ': ' + k + ' steps');
      } else if (kind === 'theme') {
        for (const [k, d, l, gap] of tune) {
          let n = d; if (o.second) { if (!gap) continue; n += gap + (deg(d + gap) - deg(d) === 1 ? 1 : 0); } // the two voices are never a semitone apart
          for (const [i] of list) if (k + (o.late || 0) < len) put(k + (o.late || 0), i, deg(n) + (o.o || 0), l);
        }
      } else if (kind === 'pad' || kind === 'comp') {
        let last = null; const held = [], seats = list.flatMap(([n, k]) => Array(k).fill(n)), lo = o.lo || 48, hi = o.hi || 76;
        for (const c of spans) {
          // the voicing that moves least from the chord before, has every note of the chord, and isn't muddy at the bottom
          const pcs = c.tones.map(t => (c.root + t) % 12), cand = []; for (let m = lo; m <= hi; m++) if (pcs.includes(m % 12)) cand.push(m);
          let best = null, cost = 1e9;
          const go = (i, v) => {
            if (v.length === seats.length) {
              let x = pcs.filter(p => !v.some(m => m % 12 === p)).length * 9;
              for (let j = 1; j < v.length; j++) { const g = v[j] - v[j - 1]; if (g < 3 || v[j] < 55 && g < 5) x += 5; if (g > 12) x += 4; }
              if (c.tones.length > 3 && v[0] % 12 !== pcs[0] && v[0] % 12 === pcs[3]) x += 8; // a seventh at the bottom growls
              x += last ? v.reduce((s, m, j) => s + Math.abs(m - last[j]), 0) : Math.abs(v.reduce((s, m) => s + m, 0) / v.length - (lo + hi) / 2);
              if (x < cost) { cost = x; best = v; } return;
            }
            for (let j = i; j < cand.length; j++) go(j + 1, [...v, cand[j]]);
          };
          go(0, []); if (!best) throw new Error(where + ': no room for a chord in ' + who);
          last = best;
          if (kind === 'comp') { const p = what.replace(/[ |]/g, ''); for (let k = c.at; k < c.at + c.len; k++) { const ch = p[k % p.length]; if (ch !== '.') seats.forEach((n, j) => put(k, n, best[best.length - 1 - j], o.len || 1, { v: base.v * (ch === 'x' ? 1 : ch / 9) })); } continue; }
          seats.forEach((n, j) => {
            const m = best[best.length - 1 - j], h = held[j]; if (!o.len && h && h.m === m && h.len + c.len <= 2 * S.bar) { h.len += c.len; return; } // the same note goes on
            put(c.at, n, m, c.len * (o.len || 1)); held[j] = at[c.at][at[c.at].length - 1];
          });
        }
      } else if (kind === 'ost' || kind === 'bass' || kind === 'dice') {
        const p = what.replace(/[ |]/g, '');
        for (let k = 0; k < len; k++) {
          const ch = p[k % p.length]; if (ch === '.' || ch === undefined) continue;
          const c = chordAt(k); let l = o.len || (kind === 'bass' ? 3 : 1);
          if (ch === '=') { l = 1; while (l < c.at + c.len - k && p[(k + l) % p.length] === '.') l++; }
          l = Math.min(l, c.at + c.len - k + 0.5); // rings no further than its chord
          const N = Math.min(o.n || 3, c.tones.length), tone = n => up(c.root, o.lo || 48) + c.tones[n % N] + 12 * Math.floor(n / N), hard = kind === 'bass' && +ch ? { v: base.v * ch / 9 } : {};
          for (const [i] of list) put(k, i, kind === 'bass' ? up(c.bass, o.lo || 28) : kind === 'dice' ? 0 : tone(parseInt(ch, 36)), l, kind === 'dice' ? { six: [0, 1, 2, 3, 4, 5].map(tone) } : hard);
        }
      } else if (kind === 'hit') {
        const p = what.replace(/[ |]/g, '');
        for (let k = 0; k < len; k++) { const ch = p[k % p.length]; if (ch !== '.') for (const [i] of list) put(k, i, 0, 1, { v: base.v * (ch === 'x' ? 1 : ch / 9) }); }
      } else throw new Error(where + ': ' + kind);
    }
  }
  S.insts = [...insts]; S.ready = true; return S;
}

Object.assign(Audio2, {
  score: null, place: null, band: null, hall: null, desk: null, orchText: null,
  // the recordings, as text, once the whole page has arrived
  orchData() {
    if (this.orchText) return this.orchText;
    const el = document.readyState !== 'loading' && document.getElementById('orch'); if (!el) return null;
    this.orchText = {}; for (const l of el.textContent.trim().split('\n')) { const i = l.indexOf(' '); this.orchText[l.slice(0, i)] = l.slice(i + 1); }
    el.remove(); return this.orchText;
  },
  // decodes the instruments a score needs, once each. True when all of them can play
  tuneUp(S) {
    const data = this.orchData(); if (!data) return false;
    let ok = true;
    for (const n of S.insts) for (const s of ORCH[n].s) {
      if (s.buf) continue; ok = false; if (s.buf !== undefined || s.bad) continue; s.buf = null;
      const bytes = Uint8Array.from(atob(data[s[1]]), ch => ch.charCodeAt(0)).buffer; delete data[s[1]];
      const done = b => { s.buf = b; s.shift = b.duration - s[3] > 0.015 ? 1105 / b.sampleRate : 0; }, fail = () => { s.bad = true; S.broken = true; }; // some browsers leave the encoder's silence at the start
      let c = this.ctx; try { c = new (window.OfflineAudioContext || window.webkitOfflineAudioContext)(1, 1, ORCH[n].u ? 44100 : 32000); } catch (e) { /* decode at full rate */ } // a third less memory
      c.decodeAudioData(bytes, done, fail);
    }
    return ok;
  },
  makeBand() {
    const c = this.ctx, g = () => c.createGain();
    if (!this.hall || this.hall.context !== c) {
      // a concert hall: a short gap, a few first echoes off the walls, then a tail that darkens as it fades
      const sec = 2.8, r = c.sampleRate, n = Math.floor(sec * r), b = c.createBuffer(2, n, r);
      for (let ch = 0; ch < 2; ch++) {
        const d = b.getChannelData(ch); let y = 0;
        for (let i = 0; i < n; i++) { const t = i / r, k = Math.exp(-2 * Math.PI * (900 + 7000 * Math.exp(-t * 2.2)) / r); y = y * k + (Math.random() * 2 - 1) * (1 - k); d[i] = t < 0.016 ? 0 : y * Math.sqrt((1 + k) / (1 - k)) * Math.exp(-t * 2.9) * Math.min(1, (t - 0.016) / 0.03); }
        for (const [t, a] of [[0.019, 5], [0.027, -4], [0.036, 3.5], [0.049, 3], [0.063, -2.4]]) d[Math.floor((t + ch * 0.0037) * r)] += a;
      }
      this.hall = c.createConvolver(); this.hall.buffer = b;
    }
    if (!this.desk || this.desk.context !== c) { // the mixing desk: thirty instruments pile up around 200 Hz, so a little less there
      const d = this.desk = c.createBiquadFilter(); d.type = 'peaking'; d.frequency.value = 190; d.Q.value = 0.6; d.gain.value = -2.5;
      const lvl = g(); lvl.gain.value = 0.8; d.connect(lvl); lvl.connect(this.musicBus); this.hall.connect(d);
    }
    const out = g(), wet = g(), echo = c.createDelay(1), fb = g(), dull = c.createBiquadFilter(); out.connect(this.desk); wet.connect(this.hall);
    echo.delayTime.value = Math.min(0.9, 180 / this.score.bpm / (this.score.div || 4)); dull.type = 'lowpass'; dull.frequency.value = 2200; fb.gain.value = 0.4; echo.connect(dull); dull.connect(fb); fb.connect(echo); dull.connect(out); dull.connect(wet); // three steps later, and again, softer
    return { out, wet, echo, seats: {} };
  },
  seat(n) {
    const B = this.band; if (B.seats[n]) return B.seats[n];
    const c = this.ctx, [x, wet] = SEATS[n] || [0, 0.5], p = c.createStereoPanner ? c.createStereoPanner() : c.createGain(), s = c.createGain();
    if (p.pan) p.pan.value = x; s.gain.value = wet; p.connect(B.out); p.connect(s); s.connect(B.wet); if (ECHOES.includes(n)) p.connect(B.echo); return B.seats[n] = p;
  },
  // the piece that was playing fades from t on, together with its drum kit
  dropBand(t, tau = 0.5) {
    const B = this.band, L = this.loose; this.band = null; const out = [B && B.out, B && B.wet, L].filter(g => g && g.context === this.ctx);
    for (const g of out) this.sink(g.gain, t, tau);
    if (out.length) setTimeout(() => { for (const g of out) g.disconnect(); }, 8000);
  },
  voice(name, m, t, dur, v, o = {}) {
    const [n, variant] = name.split('.'), I = ORCH[n], c = this.ctx; let s;
    if (I.u) s = pick(I.s.filter(x => !variant || x[0] === variant)); else { s = I.s[0]; for (const x of I.s) if (Math.abs(x[0] - m) < Math.abs(s[0] - m)) s = x; }
    if (!s.buf) return;
    const src = c.createBufferSource(), g = c.createGain(), held = s[5] > 0, peak = I.g * Math.pow(v, 1.5) * (I.u ? 1 : 2 ** (-Math.max(0, m - 74) / 14)), // high notes cut through by themselves
      short = held && dur < 0.3;
    src.buffer = s.buf; src.playbackRate.value = I.u ? rand(0.97, 1.03) : 2 ** ((m - s[0] - s[6] / 100) / 12);
    t += rand(0, 0.012); const a = o.a ?? (short ? 0.006 : I.a || 0.012), from = s[2] + s.shift + (short ? 0.05 : 0); let end = 0; // short notes skip the slow start of the bow
    const soft = a > 0.05 && !o.cr; g.gain.value = 0; g.gain.setValueAtTime(0, t);
    if (soft) g.gain.setTargetAtTime(peak, t, a / 3); else { g.gain.linearRampToValueAtTime(o.cr ? peak * o.cr : peak, t + a); if (o.cr) g.gain.linearRampToValueAtTime(peak, t + dur); }
    if (held) { src.loop = true; src.loopStart = s[4] + s.shift; src.loopEnd = s[5] + s.shift; const r = short ? 0.09 : soft ? Math.max(I.r, a * 1.05) : I.r; if (soft) dur += a * 0.35; g.gain.setTargetAtTime(0, t + dur, r / 3); end = t + dur + r * 1.8; } // a slow note fades out while the next one fades in, so the chord never thins
    else if (!I.u) { dur = Math.max(dur, I.k || 0.45); if (dur < s[3] - 0.3) { g.gain.setTargetAtTime(0, t + dur, 0.13); end = t + dur + 0.6; } } // plucked: rings, then is damped
    let node = src;
    if (v < 0.8 && !I.u) { const f = c.createBiquadFilter(); f.type = 'lowpass'; f.Q.value = 0.3; f.frequency.value = Math.max(m ? mtof(m) * 3 : 0, 1500 * 2 ** (v * 3.4)); src.connect(f); node = f; } // played softer, an instrument is also darker
    node.connect(g); g.connect(this.seat(n)); src.start(t, from); if (end) src.stop(end);
  },
  gadget(n, m, t, dur, v, from) {
    const c = this.ctx, to = this.seat(n), f = m && mtof(m), p = Math.pow(v, 1.5);
    if (n === 'tick') { if (Math.random() < v) this.noiseBurst(t + rand(0, 0.05), 0.012, to, rand(0.05, 0.14), 'bandpass', rand(2200, 3400), null, 2.5); return; } // decays come when they come
    if (n === 'relay') { this.noiseBurst(t, 0.014, to, p * 0.42, 'bandpass', rand(1500, 1700), 900, 2.2); this.noiseBurst(t + 0.03, 0.01, to, p * 0.2, 'bandpass', rand(2300, 2600), null, 3); return; } // closes, then lets go
    const o = c.createOscillator(), g = c.createGain(); g.gain.value = 0; g.gain.setValueAtTime(0, t); let last = o, end;
    if (n === 'blip' || n === 'reply') { o.type = 'sine'; g.gain.linearRampToValueAtTime(p * 0.3, t + 0.004); g.gain.setTargetAtTime(0, t + 0.012, 0.055); end = t + 0.5; o.frequency.setValueAtTime(f * 1.5, t); o.frequency.exponentialRampToValueAtTime(f, t + 0.012); }
    else if (n === 'pulse') { const lp = c.createBiquadFilter(); lp.type = 'lowpass'; lp.Q.value = 2; lp.frequency.setValueAtTime(300 + 1500 * v, t); lp.frequency.exponentialRampToValueAtTime(260, t + 0.16); o.type = 'sawtooth'; o.frequency.value = f; o.connect(lp); last = lp; g.gain.linearRampToValueAtTime(p * 0.34, t + 0.006); g.gain.setTargetAtTime(0, t + Math.min(dur, 0.1), 0.05); end = t + Math.min(dur, 0.1) + 0.35; }
    else if (n === 'sonar') { o.type = 'sine'; o.frequency.setValueAtTime(f * 1.015, t); o.frequency.exponentialRampToValueAtTime(f, t + 0.25); g.gain.linearRampToValueAtTime(p * 0.3, t + 0.012); g.gain.setTargetAtTime(0, t + 0.03, 0.28); end = t + 1.6; }
    else if (n === 'acid') { const lp = c.createBiquadFilter(); lp.type = 'lowpass'; lp.Q.value = 9; lp.frequency.setValueAtTime(f * (2 + 9 * v), t); lp.frequency.exponentialRampToValueAtTime(f * 1.6, t + 0.2); o.type = 'sawtooth'; o.frequency.value = f; o.connect(lp); last = lp; g.gain.linearRampToValueAtTime(p * 0.26, t + 0.006); g.gain.setTargetAtTime(0, t + Math.min(dur, 0.5), 0.04); end = t + Math.min(dur, 0.5) + 0.3; }
    else if (n === 'wobble' || n === 'hum') { // two that are a little out of tune with each other, behind a filter that opens and closes
      const o2 = c.createOscillator(), lp = c.createBiquadFilter(), lfo = c.createOscillator(), d = c.createGain(), w = n === 'wobble'; o.type = o2.type = 'sawtooth'; o.frequency.value = o2.frequency.value = f; o.detune.value = -7; o2.detune.value = 7; lp.type = 'lowpass'; lp.Q.value = w ? 5 : 1;
      lp.frequency.value = f * (w ? 5 : 3.2); d.gain.value = f * (w ? 3.6 : 1.2); lfo.frequency.value = w ? this.bpm * this.bpmMul / 60 : 0.23; lfo.connect(d); d.connect(lp.frequency); o.connect(lp); o2.connect(lp); last = lp;
      const a = w ? 0.02 : Math.min(0.6, dur / 3), r = w ? 0.06 : 0.25; g.gain.linearRampToValueAtTime(p * (w ? 0.2 : 0.13), t + a); g.gain.setTargetAtTime(0, t + dur, r); end = t + dur + r * 5; for (const x of [o2, lfo]) { x.start(t); x.stop(end); }
    }
    else {
      const vib = c.createOscillator(), d = c.createGain(); o.type = 'triangle'; if (from) { o.frequency.setValueAtTime(mtof(from), t); o.frequency.setTargetAtTime(f, t + 0.02, 0.045); } else o.frequency.value = f;
      const lp = c.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = f * 1.6; o.connect(lp); last = lp; vib.frequency.value = 5.3; d.gain.setValueAtTime(0, t); d.gain.linearRampToValueAtTime(22, t + Math.min(0.5, dur)); vib.connect(d); d.connect(o.detune);
      g.gain.setTargetAtTime(p * 0.34, t, 0.045); g.gain.setTargetAtTime(0, t + dur, 0.06); end = t + dur + 0.4; vib.start(t); vib.stop(end);
    }
    last.connect(g); g.connect(to); o.start(t); o.stop(end);
  },
  // how much of the orchestra plays. Chapters: 1 calm, 2 a fight, 3 a crowded one. Bosses: their phase
  scoreLevel() {
    const st = Game.state;
    if (this.isBoss && Game.boss && !Game.boss.dead) return clamp(Game.boss.phase, 1, 3);
    if (st !== 'playing' || Game.mode === 'attract') return this.trackId === 'menu' ? 2 : 1 + this.place.pass % 3; // chosen in a menu: each time round is fuller
    return this.isBoss ? 1 : clamp(this.computeIntensity(), 1, 3);
  },
  startScore(t = this.ctx.currentTime) {
    const S = this.score, late = this.step > 0; // late: the stand-in track was already playing, so this comes in over it
    this.small = !!(window.matchMedia && matchMedia('(pointer: coarse)').matches); if (late) { this.dropBand(t + 0.2, 0.5); this.newLoose(t, 0.05); } this.band = this.makeBand(); for (const g of [this.band.out, this.band.wet]) this.rise(g.gain, t, late ? 0.6 : this.comeIn || 1); this.place = { i: 0, k: 0, pass: 0, lv: 1, low: 0, lift: 0, ph: 1 }; this.place.lv = this.scoreLevel(); this.bpm = S.bpm; this.div = S.div || 4;
    if (this.ctx.resume && !this.early) { this.early = true; setTimeout(() => this.tuneUp({ insts: Object.keys(ORCH) }), 3000); } // the rest of the orchestra gets ready early, so no later piece has to wait
  },
  playScore(t) {
    const S = this.score, P = this.place, spb = 60 / (this.bpm * this.bpmMul * this.phaseMul()) / (S.div || 4), nq = Game.state === 'playing' && Game.mode !== 'attract' ? Player.nq : 3;
    const hot = this.isBoss && Game.boss && !Game.boss.dead && Game.boss.phase, part = hot > P.ph && S.jump && S.jump[hot];
    if (part && !P.fill && P.k % S.bar) { // the boss just got angrier: a drum roll up to the bar line, where the harder part starts
      const left = (S.bar - P.k % S.bar) * spb; P.fill = true;
      if (left > 0.3) { this.voice('snareRoll.roll', 0, t, left, 0.42, { cr: 0.15 }); this.voice('timpaniRoll', 41 + (((S.root - 41) % 12) + 12) % 12, t, left, 0.6, { cr: 0.2 }); }
    } else if (P.fill && P.k % S.bar === 0) { P.fill = false; this.voice('cymbal.crash', 0, t, 2, 0.5); }
    if (P.k % S.bar === 0 && Game.state !== 'paused') {
      const lv = this.scoreLevel(), first = P.k === 0;
      if (lv >= P.lv) { P.lv = lv; P.low = 0; } else if (++P.low >= 2) { P.lv = lv; P.low = 0; } // grows at once, thins out after two bars
      if (this.isBoss && Game.boss && !Game.boss.dead) {
        const ph = Game.boss.phase; if (ph > P.ph) { P.ph = ph; if (S.jump && S.jump[ph]) { P.i = S.form.indexOf(S.jump[ph]); P.k = 0; } }
        if (first || !P.k) P.lift = (S.lift && S.lift[ph]) || 0;
      }
    }
    const sec = S.sec[S.form[P.i]]; if (S.swing && P.k % 2) t += spb * S.swing;
    for (const e of sec.at[P.k]) {
      if (P.lv < e.at || P.lv > e.to || nq < e.q || e.x && this.small) continue;
      const v = clamp(e.v * rand(0.92, 1.06), 0.02, 1);
      if (e.i === 'k') this.kick(t, v); else if (e.i === 's') this.snare(t, v); else if (e.i === 'h') this.hat(t, v * 1.8, false);
      else if (GADGETS.includes(e.i)) this.gadget(e.i, (e.six ? pick(e.six) : e.m) + (e.m || e.six ? P.lift : 0), t, spb * e.len, v, e.from && e.from + P.lift);
      else this.voice(e.i, (e.six ? pick(e.six) : e.m) + P.lift, t, spb * e.len * 0.98, v, { a: e.a && Math.min(0.9, spb * e.a), cr: e.cr });
    }
    if (++P.k >= sec.len) { P.k = 0; if (++P.i >= S.form.length) { P.i = S.loop || 0; P.pass++; } }
  },
});
