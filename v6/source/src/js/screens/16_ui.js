// ---------- DOM screens ----------
const CAUSE_TEXT = {
  bullet: 'measured by a passing bullet', laser: 'observed by a laser', spaghettified: 'spaghettified by a black hole',
  annihilation: 'annihilated by stray antimatter', poison: 'poisoned, exactly as Schrödinger described',
  'The Observer': 'stared at by The Observer for too long', 'Laplace’s Demon': 'predicted, precisely, by Laplace’s Demon',
  'The Celestial Die': 'rolled over by The Celestial Die', 'Maxwell’s Demon': 'sorted into the wrong chamber by Maxwell’s Demon',
  'The Double Slit': 'caught in a bright fringe of The Double Slit', 'The Three-Body Problem': 'lost in the chaos of The Three-Body Problem',
  'The Harmonic Oscillator': 'brought back around by The Harmonic Oscillator', 'The Cyclotron': 'accelerated to death by The Cyclotron',
  'The Apparatus': 'flattened by the hammer of The Apparatus', 'The Local Realist': 'caught in a correlation by The Local Realist', 'polar jet': 'cut in half by a relativistic jet', 'gravitational wave': 'stretched and squeezed by a gravitational wave',
  verdict: 'judged, and found wanting, by The Apparatus', 'solar flare': 'caught out in a solar flare', 'cosmic ray': 'struck by a cosmic ray', pulsar: 'swept by a pulsar beam', 'quasar jet': 'vaporised by a quasar', 'vacuum decay': 'caught in their own vacuum decay',
};
// the phone's own share menu: only on touch devices (desktop share dialogs are less useful than the clipboard)
function canShareNative() { try { return !!navigator.share && matchMedia('(pointer: coarse)').matches; } catch (e) { return false; } }
const onPhone = () => matchMedia('(max-width:560px), (max-height:520px) and (pointer:coarse)').matches;
const OVERLAYS = ['scr-guide', 'scr-settings', 'scr-notebook', 'scr-grants', 'scr-setup', 'scr-cabinet', 'scr-refs', 'scr-paper'];
const RUN_SCREENS = ['scr-map', 'scr-room'];
const ONE_PAGE = ['scr-setup', 'scr-pause', 'scr-choice', 'scr-room', 'scr-daily', 'scr-tutoffer', 'scr-over', 'scr-win']; // these fit a phone without scrolling
const UI = {
  sample: null, toastT: 0, toastQ: [], toastOn: false, lastCfg: { wave: 1, mode: 'arcade', opts: {} },
  init() {
    // flickering ket
    setInterval(() => {
      if (Game.state !== 'title') return;
      const a = $('ket-a'), b = $('ket-b'); const alive = Math.random() < 0.5;
      a.style.color = alive ? 'var(--psi-0)' : ''; b.style.color = alive ? '' : 'var(--psi-2)';
    }, 900);
    const on = (id, fn) => { const el = $(id); if (el) el.addEventListener('click', fn); };
    on('b-start', () => {
      const S = Save.d;
      if (!S.tut && !S.tutAsked && !(S.life.runs > 0)) { S.tutAsked = 1; Save.write(); $('scr-tutoffer').hidden = false; $('b-tut-yes').focus(); return; }
      this.openSetup('campaign');
    });
    on('b-daily', () => Daily.open(Daily.today()));
    on('b-daily-go', () => Daily.go());
    on('b-daily-back', () => Daily.close());
    on('b-daily-today', () => Daily.open(Daily.today()));
    on('b-tut-yes', () => { $('scr-tutoffer').hidden = true; this.start(1, 'tutorial'); });
    on('b-tut-skip', () => { $('scr-tutoffer').hidden = true; this.openSetup('campaign'); });
    on('b-over-tut', () => { $('scr-over').hidden = true; this.start(1, 'tutorial'); });
    on('b-endless', () => this.openSetup('endless'));
    on('b-programme', () => this.openSetup('programme'));
    // icons beside the words
    withIcon('b-start', 'gate'); withIcon('b-programme', 'flow'); withIcon('b-endless', 'infinity');
    for (const g of document.querySelectorAll('.preprint [data-ico]')) g.prepend(icon(g.dataset.ico));
    for (const [id, ic] of [['cites-bal', 'cite'], ['medal-bal', 'medal']]) { const b = $(id); if (b && b.previousElementSibling) withIcon(b.previousElementSibling, ic); }
    withIcon('p-photo', 'camera'); withIcon('b-restart', 'restart'); withIcon('b-quit', 'exit'); withIcon('b-resume', 'play');
    withIcon('p-guide', 'book'); withIcon('p-notes', 'notes'); withIcon('p-settings', 'dial');
    // the reviewers take turns
    this.reviewK = 0; setInterval(() => this.nextReview(), 9000);
    on('b-guide', () => Guide.show('scr-title'));
    on('b-tutorial', () => this.start(1, 'tutorial'));
    on('tut-next', () => Tutorial.press()); on('tut-again', () => Tutorial.repeat());
    for (const id of ['tut-next', 'tut-again']) $(id).addEventListener('pointerdown', e => e.preventDefault()); // never keeps the focus: Space is for splitting
    on('b-cabinet', () => Screens.cabinet('scr-title'));
    on('p-cal', () => Calib.panel(true));
    on('b-grants', () => Screens.grants('scr-title'));
    on('b-notebook', () => Screens.notebook('scr-title'));
    on('b-settings', () => Screens.settings('scr-title'));
    on('b-refs', () => Screens.refs('scr-title'));
    on('b-lab', () => this.start(0, 'lab'));
    on('b-resume', () => this.resume());
    // in a run, both take a second press: one ends it, the other leaves the wave you are in
    on('b-restart', () => this.sure('b-restart', () => this.restart(), 'Restart ends this run and starts a new one.'));
    on('b-quit', () => this.toTitle());
    on('b-continue', () => this.continueRun());
    on('p-guide', () => Guide.show('scr-pause'));
    on('p-notes', () => LabNotes.open('scr-pause'));
    on('b-map-notes', () => LabNotes.open('scr-map'));
    on('b-map-quit', () => { $('scr-map').hidden = true; this.toTitle(); });
    on('room-leave', () => Programme.leave());
    on('p-settings', () => Screens.settings('scr-pause'));
    on('b-again', () => this.restart());
    on('b-title', () => this.toTitle());
    on('b-over-grants', () => Screens.grants('scr-over'));
    on('b-obit', () => this.claudeObit());
    on('b-copy', () => this.copyResult());
    on('b-win-title', () => this.toTitle());
    on('b-win-copy', () => this.copyResult(true)); this.shareLabels();
    on('b-win-endless', () => { this.toTitle(); this.openSetup('endless'); });
    // quick setting chips (title + pause share state)
    for (const k of ['sound', 'music', 'voice', 'aim']) for (const pre of ['s-', 'p-']) on(pre + k, () => this.toggleSetting(k === 'aim' ? 'autoAim' : k));
    on('s-full', () => this.fullscreen());
    if (!document.documentElement.requestFullscreen && !document.documentElement.webkitRequestFullscreen) $('s-full').hidden = true;
    document.addEventListener('fullscreenchange', () => { const k = navigator.keyboard; if (!k || !k.lock) return; if (document.fullscreenElement) k.lock(['Escape']).catch(() => {}); else k.unlock(); });
    this.syncSettings();
    this.buildLab();
    Screens.init();
    // keyboard in menus
    window.addEventListener('keydown', e => {
      if (e.repeat) return;
      if (!$('scr-choice').hidden) { const k = { Digit1: 0, Digit2: 1, Digit3: 2, Digit4: 3, Numpad1: 0, Numpad2: 1, Numpad3: 2, Numpad4: 3 }[e.code]; if (k !== undefined) { e.preventDefault(); Screens.pickIndex(k); } return; }
      if (e.code === 'Escape' && !$('scr-daily').hidden) { e.preventDefault(); Daily.close(); return; }
      if (e.code === 'Escape' && !$('scr-tutoffer').hidden) { e.preventDefault(); $('scr-tutoffer').hidden = true; return; }
      if (e.code === 'Escape') { const top = OVERLAYS.find(id => !$(id).hidden); if (top) { e.preventDefault(); if (top === 'scr-guide') Guide.hide(); else Screens.close(top); return; } }
      if (e.code === 'Enter' && Game.mode === 'tutorial' && Game.state === 'playing') { e.preventDefault(); Tutorial.press(); return; }
      if (!$('scr-setup').hidden && e.code === 'Enter' && document.activeElement === document.body) { e.preventDefault(); Screens.begin(); return; }
      if (Game.state === 'paused' && (e.code === 'Escape' || e.code === 'KeyP') && OVERLAYS.every(id => $(id).hidden)) { e.preventDefault(); this.resume(); }
      else if (Game.state === 'title' && e.code === 'Enter' && !$('scr-title').hidden && document.activeElement === document.body && !Input.flurry()) { if (RunSave.load()) this.continueRun(); else this.openSetup('campaign'); }
    });
    document.addEventListener('visibilitychange', () => { if (document.hidden && Game.state === 'playing' && Game.mode !== 'attract') this.pause(); });
    window.addEventListener('blur', () => { if (Game.state === 'playing' && Game.mode === 'arcade') this.pause(); });
    // Claude obituary capability (only inside a Claude viewer)
    try {
      if (window.claude && typeof window.claude.use === 'function') window.claude.use('sample').then(s => { this.sample = s || null; }).catch(() => {});
    } catch (e) { /* not in a viewer */ }
    document.body.classList.toggle('lefty', !!Settings.lefty);
    TouchLayout.init();
    this.refreshTitle();
  },
  // peer review as tips: Reviewer 1 is helpful, Reviewer 2 has read your run history
  reviews() {
    const S = Save.d, L = S.life, H = S.hist, out = TIPS.map(t => ['Reviewer 1', t]);
    const deaths = H.slice(0, 10).filter(h => h.o !== 'win' && h.o !== 'quit');
    if (deaths.length >= 3) { const c = {}; for (const h of deaths) c[h.o] = (c[h.o] || 0) + 1; const [top, n] = Object.entries(c).sort((a, b) => b[1] - a[1])[0]; if (n >= 2) out.push(['Reviewer 2', `The cat was ${causeLine(top)} in ${n} of the last ${deaths.length} failed runs. The authors should address this before resubmitting.`]); }
    if (L.splits > 30 && L.folds < L.splits * 0.15) out.push(['Reviewer 2', 'The authors split far more often than they fold. Coherence does not grow on trees.']);
    if (L.runs > 3 && !L.perfect) out.push(['Reviewer 2', 'Not a single perfect fold. I am not convinced the authors have read the methods.']);
    const ob = Notes.stats(['enemy:', 'boss:', 'law:', 'event:', 'hole:']);
    if (L.runs > 2 && ob.seen < 15) out.push(['Reviewer 2', `Only ${ob.seen} of ${ob.all} subjects observed. The results section is thin.`]);
    if (ob.done >= 20) out.push(['Reviewer 1', `${ob.done} conclusions, each with sources. A thorough piece of work.`]);
    if (!S.tut) out.push(['Reviewer 2', 'The introduction (§1) is skipped by most readers. The authors might begin there.']);
    if (L.runs > 5 && !S.cleared.graduate && !S.cleared.postdoc && Save.maxReached() >= 5) out.push(['Reviewer 2', 'Halfway through the experiments, and yet the box remains closed.']);
    return out;
  },
  nextReview() {
    if (Game.state !== 'title' || $('scr-title').hidden) return;
    const el = $('review-t'), who = $('review-who'), tp = document.querySelector('#scr-title .preprint'), play = document.querySelector('.pp-play'); if (!el.offsetParent) return; // phones have no room for reviewers
    let R; try { R = this.reviews(); } catch (e) { R = TIPS.map(t => ['Reviewer 1', t]); }
    el.style.opacity = 0;
    setTimeout(() => {
      // the next one short enough for the space above the buttons
      for (let k = 0; k < R.length; k++) {
        const [w, t] = R[(this.reviewK = (this.reviewK + 1 + (k ? 0 : randi(0, 2))) % R.length)] || ['Reviewer 2', 'The authors should split earlier.'];
        who.textContent = w + ':'; el.textContent = t || '';
        if (el.getBoundingClientRect().bottom <= play.getBoundingClientRect().top - 4 && tp.scrollHeight <= tp.clientHeight + 1) break;
      }
      el.style.opacity = 1;
    }, 450);
  },
  fitTitle() { this.fitScreens(); },
  // the title and the references are laid out in units of the window (see .preprint), so they fit as they are; if a font or a long
  // word still pushes something out, make the unit a little smaller
  fitPaper(p) {
    for (const v of ['--tk', '--ft', '--fl']) p.style.removeProperty(v);
    const wide = '.pp-tog,.pp-gear,.pp-back,.pp-dates,h1>span,.ket,.toc-i,.toc-i .tx,.pp-mode,.pp-link,.pp-go .ct,.pp-new>span,.rp-tabs button,.rp-nav b,.rp-nav span', tall = '.abstract,.pp-meta,.pp-play,.toc,.pp-foot,.rp-refs,.rp-hist';
    const over = () => {
      const b = p.getBoundingClientRect(), cs = getComputedStyle(p), x = b.right - parseFloat(cs.paddingRight) + 1;
      return p.scrollHeight > p.clientHeight + 1 || [...p.querySelectorAll(wide)].some(e => e.offsetParent && (e.scrollWidth > e.clientWidth + 1 && getComputedStyle(e).display !== 'inline-block' || e.getBoundingClientRect().right + Math.min(0, parseFloat(getComputedStyle(e).marginRight)) > x))
        || [...p.querySelectorAll(tall)].some(e => e.offsetParent && (e.scrollHeight > e.clientHeight + 2 || e.getBoundingClientRect().bottom > b.bottom + 1));
    };
    // bigger text first takes the room that is there: the labels on one line, then the text that wraps. If the plain size does not fit, all of it shrinks
    const top = parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--fb') || 1) * textScale(), set = (v, k) => p.style.setProperty(v, k.toFixed(3));
    const base = Math.min(1, top); set('--ft', base); set('--fl', base);
    for (let k = 0.98; k > 0.7 && over(); k -= 0.02) set('--tk', k);
    for (const v of ['--fl', '--ft']) for (let k = top; k > base; k -= 0.02) { set(v, k); if (!over()) break; set(v, base); }
    this.fig = null;
  },
  // where Figure 1 is, in scene pixels from the middle of the screen: the camera keeps the cats in the middle of it
  figView() {
    if ($('scr-title').hidden) return null;
    if (!this.fig) { const r = $('fig-win').getBoundingClientRect(), k = R.sw / innerWidth; this.fig = { x: (r.left + r.width / 2 - innerWidth / 2) * k, y: (r.top + r.height / 2 - innerHeight / 2) * k, hw: r.width * k / 2, hh: r.height * k / 2 }; }
    return this.fig;
  },
  // every menu fits the window: if one would scroll, scale its panel down a little (to a point) until it does not
  fitScreens() {
    for (const sc of document.querySelectorAll('.screen:not([hidden])')) {
      const p = sc.firstElementChild; if (!p) continue;
      if (p.classList.contains('preprint')) { this.fitPaper(p); continue; }
      p.style.zoom = ''; p.style.removeProperty('--fz');
      const phone = onPhone();
      if (phone && !ONE_PAGE.includes(sc.id) || sc.id === 'scr-notebook' || p.classList.contains('guide')) continue; // on phones the long lists (settings, grants, the cabinet) scroll inside the box; notebooks fit themselves
      const over = () => p.scrollHeight > p.clientHeight + 1 || sc.scrollHeight > sc.clientHeight + 1;
      if (!over()) continue;
      // the largest size that fits: text re-wraps as it shrinks, so try sizes instead of working it out
      const set = z => { p.style.zoom = z.toFixed(3); p.style.setProperty('--fz', z.toFixed(3)); };
      let lo = 0.62, hi = 1;
      for (let k = 0; k < 7; k++) { const z = (lo + hi) / 2; set(z); if (over()) hi = z; else lo = z; }
      set(lo);
    }
  },
  // a run left unfinished: Continue takes the big button's place, and a new run moves beside it
  refreshContinue() {
    const s = RunSave.load(), b = $('b-continue'), n = $('b-start');
    b.hidden = !s; $('pp-go').classList.toggle('two', !!s); b.classList.toggle('btn-primary', !!s); n.classList.toggle('btn-primary', !s); n.classList.toggle('pp-new', !!s);
    n.replaceChildren(s ? el('span', '', 'New run') : 'Open the box'); if (!s) withIcon(n, 'gate'); // in a span, so fitPaper measures the words and not the ring around them
    if (!s) return;
    const t = el('span', 'ct'); t.append(el('b', '', 'Continue · ' + RunSave.where(s)), el('small', '', RunSave.what(s)));
    b.replaceChildren(t); withIcon(b, 'play'); b.setAttribute('aria-label', 'Continue your run: ' + VARIANT_NAME[s.variant] + ', ' + DIFFS[s.diff].name + ', ' + RunSave.where(s) + ', ' + s.lives + (s.lives === 1 ? ' life' : ' lives'));
  },
  continueRun() {
    const s = RunSave.load(); if (!s) { this.refreshTitle(); return; }
    const opts = { variant: s.variant, diff: s.diff }; if (s.daily) opts.daily = s.daily;
    Audio2.init(); Audio2.applySettings(); this.hideAll();
    if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
    this.lastCfg = { wave: s.stats.startWave || 1, mode: 'arcade', opts }; // Restart goes back to where this run began
    Game.newRun('arcade', s.stats.startWave || 1, Object.assign({ saved: s }, opts));
  },
  // a button that asks for a second press: it says so on itself, and `why` says what will happen
  sure(id, go, why, note = 'pause-sub') {
    const b = $(id), now = performance.now();
    if (Game.mode !== 'arcade' && note === 'pause-sub') { go(); return; } // nothing to lose in the laboratory or the tutorial
    if (b.sure) { if (now - b.sure.t < 250) return; this.unsure(b); go(); return; }
    for (const x of document.querySelectorAll('.sure')) this.unsure(x);
    const n = $(note);
    b.sure = { t: now, kids: [...b.childNodes], note: n, kept: [...n.childNodes], timer: setTimeout(() => this.unsure(b), 4000) };
    b.style.minWidth = b.offsetWidth + 'px'; b.classList.add('sure'); b.replaceChildren('Press again'); n.replaceChildren(why); n.classList.add('ask'); this.fitScreens();
  },
  // the same for a button without a line of text next to it: the words on the button say it all
  twice(b, words, go) {
    const now = performance.now(); if (b.armed) { if (now - b.armed < 250) return; b.disarm(); go(); return; }
    const was = b.textContent; b.armed = now; b.classList.add('sure'); b.textContent = words;
    const id = setTimeout(() => b.disarm(), 4000); b.disarm = () => { clearTimeout(id); b.armed = 0; b.classList.remove('sure'); b.textContent = was; };
  },
  unsure(b) { const s = b.sure; if (!s) return; clearTimeout(s.timer); b.sure = null; b.style.minWidth = ''; b.classList.remove('sure'); b.replaceChildren(...s.kids); s.note.replaceChildren(...s.kept); s.note.classList.remove('ask'); this.fitScreens(); },
  refreshTitle() {
    Daily.refresh(); this.refreshContinue();
    const S = Save.d, best = Save.bestScore(), el = $('best');
    const ch = Save.maxReached(), cleared = Object.keys(S.cleared).length > 0, done = cleared ? CHAPTERS.length : ch - 1;
    // the paper itself reports progress: version, status, best result, citations
    $('best-h').hidden = el.hidden = !(best || ch > 1);
    el.innerHTML = '<b>' + fmtInt(best) + '</b>, ' + (cleared ? 'box <b>opened</b>' : 'chapter <b>' + ROMAN[ch] + '</b>') + ', ' + Save.achCount() + ' of ' + ACH.length + ' publications';
    $('pp-comments').innerHTML = CHAPTERS.length + ' experiments, ' + CAMPAIGN.length + ' waves' + (done ? ', <b class="y">' + done + ' of ' + CHAPTERS.length + '</b> done' : '');
    const ver = 'v' + Math.min(CHAPTERS.length, ch), d = new Date(), today = d.getDate() + ' ' + MON[d.getMonth()] + ' ' + d.getFullYear();
    $('pp-dates').innerHTML = ch > 1 ? '[Submitted 28 Nov 2026 (v1), last revised ' + today + ' (this version, <b>' + ver + '</b>)]' : '[Submitted 28 Nov 2026 (this version, <b>v1</b>)]';
    $('stamp').textContent = 'arXiv:2611.20415' + ver + '  [quant-ph]  ' + (ch > 1 ? today : '28 Nov 2026');
    const st = $('paper-status'); st.className = 'pp-stamp ' + (cleared ? 'ok' : done ? '' : 'new');
    st.innerHTML = cleared ? '<b>ACCEPTED</b><span>Phys. Rev. Cats ' + d.getFullYear() + '</span>' : done ? '<b>UNDER REVIEW</b><span>' + done + ' of ' + CHAPTERS.length + ' experiments</span>' : '<b>PREPRINT</b><span>not peer reviewed</span>';
    $('cited').textContent = S.life.citesEarned > 0 ? 'Cited by ' + fmtInt(S.life.citesEarned) : '';
    for (const [id, name, ic, v] of [['b-endless', 'Endless', 'infinity', 'endless'], ['b-programme', 'Research', 'flow', 'programme']]) { const b = $(id), open = Save.unlocked(v); b.classList.toggle('locked', !open); b.textContent = name; b.setAttribute('aria-label', (v === 'programme' ? 'Research programme' : name) + (open ? '' : ', locked')); withIcon(b, open ? ic : 'lock'); }
    const pill = (id, n) => { $(id).textContent = n >= 1e4 ? Math.floor(n / 1000) + 'k' : n > 0 ? fmtInt(n) : ''; }; // the grant office has the exact number
    pill('cites-pill', S.cites); pill('medal-pill', S.medals);
    $('b-tutorial').classList.toggle('fresh', !S.tut);
    Calib.titleButton();
    requestAnimationFrame(() => this.fitTitle());
  },
  syncSettings() {
    const map = { sound: 'sound', music: 'music', voice: 'voice', aim: 'autoAim' };
    for (const [k, s] of Object.entries(map)) for (const pre of ['s-', 'p-']) { const el = $(pre + k); if (el) el.setAttribute('aria-pressed', String(!!Settings[s])); }
  },
  toggleSetting(k) {
    Settings[k] = !Settings[k]; saveSettings(); this.syncSettings();
    if (k === 'sound' || k === 'music' || k === 'voice') { Audio2.init(); Audio2.applySettings(); }
    if (k === 'sound') this.toast(Settings.sound ? 'Sound on' : 'Sound off');
  },
  hideAll() { for (const id of ['scr-title', 'scr-pause', 'scr-over', 'scr-win', 'scr-choice', 'scr-tutoffer', 'scr-daily', ...OVERLAYS, ...RUN_SCREENS]) $(id).hidden = true; Calib.panel(false); },
  renderStats(el, rows) {
    el.innerHTML = '';
    for (const [k, v, big] of rows) {
      const row = document.createElement('div'); row.className = 'st' + (big ? ' big' : '');
      const a = document.createElement('span'); a.textContent = k; const b = document.createElement('b'); b.textContent = v;
      row.append(a, b); el.append(row);
    }
  },
  openSetup(variant) { Screens.setup(variant, 'scr-title'); },
  // gamepad in menus: D-pad or stick moves focus, A presses, B goes back
  padNav() {
    const E = Input.edges, any = ['padA', 'padB', 'padUp', 'padDown', 'padLeft', 'padRight', 'padStart'].some(k => E.has(k));
    if (!any || Input.flurry() && ['padA', 'padB', 'padStart'].some(k => E.has(k))) return;
    const scr = [...document.querySelectorAll('.screen')].reverse().find(s => !s.hidden);
    if (!scr) return;
    if (scr.id === 'scr-pause' && E.has('padStart') && !E.has('padA')) { this.resume(); return; }
    if (E.has('padB')) { if (scr.id === 'scr-guide') Guide.hide(); else if (OVERLAYS.includes(scr.id)) Screens.close(scr.id); else if (scr.id === 'scr-pause') this.resume(); return; }
    const items = [...scr.querySelectorAll('button:not([disabled]), input, select')].filter(b => b.offsetParent !== null);
    if (!items.length) return;
    let i = items.indexOf(document.activeElement);
    if (E.has('padA')) { if (i >= 0) { Haptics.pad = true; try { items[i].click(); } finally { Haptics.pad = false; } } else items[0].focus(); return; }
    i = i < 0 ? 0 : (i + (E.has('padDown') || E.has('padRight') ? 1 : -1) + items.length) % items.length;
    items[i].focus(); if (items[i].scrollIntoView) items[i].scrollIntoView({ block: 'nearest' });
  },
  start(wave, mode = 'arcade', opts = {}) {
    Audio2.init(); Audio2.applySettings();
    this.hideAll();
    if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
    if (mode !== 'attract') this.lastCfg = { wave: wave || 1, mode, opts };
    Game.newRun(mode, wave || 1, opts);
  },
  restart() { const c = this.lastCfg; this.hideAll(); this.start(c.wave, c.mode, c.opts); },
  onRunStart(mode) {
    const playing = mode !== 'attract';
    document.body.classList.toggle('playing', playing);
    Input.capture = playing;
    $('lab').hidden = mode !== 'lab';
    if (mode === 'lab') this.labReset(); this.syncLab();
    const coarse = window.matchMedia && matchMedia('(pointer: coarse)').matches;
    if (coarse && playing) Input.touchMode = true;
    const touchUI = playing && (Input.touchMode || coarse);
    $('touch').hidden = !touchUI;
    document.body.classList.toggle('touchplay', touchUI);
    Game.touchHintT = touchUI && mode === 'arcade' && Game.wave <= 1 ? 6 : 0;
    if (mode === 'lab') { const small = R.cssW < 760 || R.cssH < 560; this.labMin(small); this.placeLab(); }
    if (!playing) { $('scr-title').hidden = false; Audio2.music('title', 1); this.refreshTitle(); }
  },
  onTouchDetected() {
    if (Game.state !== 'playing' || Game.mode === 'attract' || !$('touch').hidden) return;
    $('touch').hidden = false; document.body.classList.add('touchplay');
    if (Game.mode === 'arcade' && Game.wave <= 1) Game.touchHintT = 5;
  },
  pause(why) {
    if (Game.state !== 'playing' || Game.mode === 'attract') return;
    Game.countT = 0; RunSave.mark(); for (const b of document.querySelectorAll('.sure')) this.unsure(b);
    Game.state = 'paused'; Input.capture = false; Audio2.setPaused(true); Input.recent.length = 0; Notes.flush(); this.hushToasts(true);
    $('p-cal').hidden = !Calib.on;
    try { speechSynthesis.cancel(); } catch (e) {}
    const st = Game.stats, d = Director.def;
    const rows = [['Score', fmtInt(Game.score)], ['Wave', String(Game.wave) + (Game.variant === 'campaign' && d ? ' · chapter ' + ROMAN[d.chapter || 1] : '')], ['Measurements survived', String(st.survived)], ['Odds of this timeline', fmtOddsLog(st.log10p)]];
    if (Game.mode === 'arcade') rows.push(['Difficulty', DIFFS[Game.diffId].name + (Game.daily ? ' · Daily ' + Daily.short(Game.daily) : Game.variant === 'endless' ? ' · Endless' : Game.variant === 'rush' ? ' · Boss rush' : '')]);
    this.renderStats($('pause-stats'), rows);
    this.pauseNow();
    const pl = $('pause-perks'); pl.innerHTML = '';
    for (const { p, n } of Mods.list()) { const s = document.createElement('span'); const i = document.createElement('i'); i.textContent = p.icon; s.append(i, document.createTextNode(p.name + (n > 1 ? ' ×' + n : ''))); s.title = p.desc; if (p.price) { s.className = 'priced'; s.append(el('em', '', 'Price: ' + p.price)); } pl.append(s); }
    pl.closest('.panel').classList.toggle('solo', !pl.childElementCount && !$('pause-now').childElementCount); // nothing to list: a phone on its side needs no second column
    $('pause-sub').classList.toggle('ask', !!why);
    $('pause-sub').textContent = why || pick(['The wavefunction is holding its breath.', 'Time is frozen. Mostly.', 'The cat is in a superposition of paused and unpaused.', 'Nobody is looking. Anything could happen.']);
    $('scr-pause').hidden = false;
    $('b-resume').focus();
  },
  // what is going on right now, in one place: laws, the boss's current attack, power-ups, space weather, interpretation
  pauseNow() {
    const box = $('pause-now'); box.innerHTML = '';
    const row = (cls, icon, name, line) => { const d = document.createElement('div'); d.className = 'pn ' + cls; const i = document.createElement('i'); i.textContent = icon; const t = document.createElement('div'); const b = document.createElement('b'); b.textContent = name; t.append(b); if (line) { const s = document.createElement('span'); s.textContent = ' · ' + line; t.append(s); } d.append(i, t); box.append(d); };
    if (Game.mode !== 'arcade' && Game.mode !== 'tutorial') return;
    const b = Game.boss && !Game.boss.dead ? Game.boss : null;
    if (b) {
      // only what the player has seen and written down: the attack in front of them, and their own notes on this boss
      const D = BOSS_DEFS[b.type] || {}, id = 'boss:' + b.type, N = NOTES[id] || {}, r = Notes.get(id) || { o: {} }, ob = k => r.o && r.o[k] && N.obs && N.obs[k] ? (N.obs[k].t || N.obs[k][0] || '') : '';
      row('boss', '☠', (D.name || 'Boss') + (b.atkName ? ' · now: ' + b.atkName : ''), ob(String(b.atk)) || b.atkLine || '');
      const st = LabNotes.state(id), seen = N.obs ? Object.keys(N.obs).filter(k => r.o && r.o[k]).length : 0;
      const note = st === 3 ? N.concl : ob('window') || (st === 2 ? 'Hypothesis: ' + N.hyp : '');
      row('boss', '✎', 'Your notes' + (N.obs ? ' · ' + seen + ' of ' + Object.keys(N.obs).length + ' observed' : ''), note || 'Not enough data yet. Keep observing.');
    }
    for (const id of Anom.ids()) row('law', LAW_GLYPH[id] || '∅', LAWS[id].name, LAWS[id].short || LAWS[id].how);
    for (const v of Events.list) row('law', '☼', v.def.name, (v.def.line || '') + ' · ' + Math.ceil(v.dur - v.t) + 's left');
    const P = Player;
    for (const T of TRAY) if (P[T.k] > 0 && P[T.k] < 1e6) row('pow', T.glyph, ({ boost: 'Ĥ⁺ booster', pierce: 'T gate', fridge: 'Dilution fridge', echo: 'Spin echo' })[T.k], T.name() + ' · ' + Math.ceil(P[T.k]) + 's left');
    if (Mods.school && SCHOOLS[Mods.school]) { const S = SCHOOLS[Mods.school]; row('sch', S.icon, S.name, S.sig); }
    if (Mods.spec) { const S = SPECS[Mods.spec]; row('sch', S.icon, S.name, S.good + ' ' + S.bad); }
    const vets = P.branches.filter(b => b.trait).slice(0, VETS_MAX + 1);
    if (vets.length) row('sch', '✶', vets.length === 1 ? 'A veteran is with you' : vets.length + ' veterans are with you', vets.map(b => b.name + ' (' + TRAIT[b.trait].name + ': ' + TRAIT[b.trait].desc + ')').join(', '));
    if (box.childElementCount) { const h = document.createElement('h3'); h.textContent = "What's happening"; box.prepend(h); }
  },
  resume() {
    if (Game.state !== 'paused') return;
    for (const id of OVERLAYS) $(id).hidden = true;
    $('scr-pause').hidden = true; Game.state = 'playing'; Input.capture = true; clearEdges(); Audio2.setPaused(false); Calib.panel(false);
    // a card on screen already holds the run still, so there is nothing to count down to
    if (Settings.countdown && !Bot.on && !Game.card) { Game.countT = 3 * COUNT_BEAT; Audio2.sfx('tick'); }
    if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
  },
  toTitle() {
    this.hideAll(); Audio2.setPaused(false); $('lab').hidden = true; $('touch').hidden = true; document.body.classList.remove('touchplay');
    Game.newRun('attract');
    this.refreshTitle();
    $('scr-title').hidden = false;
  },
  earnLine(el, res) {
    el.innerHTML = '';
    if (!res) { el.hidden = true; return; }
    el.hidden = false;
    const add = (txt, tag) => { const n = document.createElement(tag || 'span'); n.textContent = txt; el.append(n); };
    el.append(icon('cite')); add('+' + fmtInt(res.cites), 'b'); add(' citations. You have ' + fmtInt(Save.d.cites) + ' to spend in the grant office.');
    if (res.daily) { add(' '); add(res.daily.first ? 'First attempt at the ' + Daily.short(Game.daily) + ' daily: this is your score for the day.' : 'Practice run: your ' + Daily.short(Game.daily) + ' score stays ' + fmtInt(res.daily.r.first.s) + '.', 'em'); }
    else if (res.isBest) { add(' '); add('New best score for ' + DIFFS[Game.diffId].name + (Game.variant !== 'campaign' ? ' ' + (Game.variant === 'endless' ? 'Endless' : 'Boss rush') : '') + '.', 'em'); }
  },
  // the post-run report: what killed you most, your best combo, the records you beat
  report(box, res, outcome) {
    const st = Game.stats, rows = [];
    box.innerHTML = '';
    const top = Object.entries(st.causes).sort((a, b) => b[1] - a[1])[0];
    rows.push(['Paper', '“' + (st.paperTitle || (st.paperTitle = Flavour.title(st, outcome, Game.wave, st.lastCause))) + '”']);
    if (top) rows.push(['Most common death', causeLine(top[0]) + (top[1] > 1 ? ' (' + top[1] + '×)' : '')]);
    const combo = Mods.list().sort((a, b) => b.n - a.n).slice(0, 3).map(o => o.p.name + (o.n > 1 ? ' ×' + o.n : ''));
    if (Mods.school || combo.length) rows.push(['Best combination', [Mods.school ? SCHOOLS[Mods.school].name : null, ...combo].filter(Boolean).join(' + ')]);
    if (st.perfect) rows.push(['Perfect folds', String(st.perfect)]);
    if (st.eliteKills) rows.push(['Elites defeated', String(st.eliteKills)]);
    if (st.events) rows.push(['Space weather survived', String(st.events)]);
    if (st.medals) rows.push(['Medals earned', String(st.medals)]);
    if (st.pubs && st.pubs.length) rows.push(['Published', st.pubs.slice(0, 5).join(' · ') + (st.pubs.length > 5 ? ' and ' + (st.pubs.length - 5) + ' more' : '')]); // the ones from the last wave had no calm moment left
    if (res && res.records && res.records.length) rows.push(['Records beaten', res.records.join(' · ')]);
    for (const [k, v] of rows) { const d = el('div'); d.append(el('span', '', k), el('b', '', v)); box.append(d); }
    Paper.write(outcome === 'win', st.paperTitle); // the page says more
    const b = el('button', 'btn', 'Read it'); b.id = outcome === 'win' ? 'b-win-paper' : 'b-over-paper'; b.addEventListener('click', () => Paper.open(outcome === 'win' ? 'scr-win' : 'scr-over')); box.firstChild.append(b);
  },
  endScreen(res) { document.body.classList.remove('playing', 'touchplay'); Input.capture = false; $('touch').hidden = true; Audio2.setPaused(false); },
  showGameOver(res) {
    this.hushToasts(); this.endScreen(res);
    const st = Game.stats, d = Director.def, V = Game.variant;
    // two early deaths without a single fold: suggest the tutorial again (once)
    let nudge = false;
    if (Game.mode === 'arcade' && Save.d && !Save.d.tut && !Save.d.tutNudged && Game.wave <= 3 && !st.folds) {
      Save.d.earlyNoFold = (Save.d.earlyNoFold || 0) + 1;
      if (Save.d.earlyNoFold >= 2) { nudge = true; Save.d.tutNudged = 1; }
      Save.write();
    }
    $('over-tut').hidden = !nudge; if (nudge) $('over-tut-key').textContent = actCap('fold');
    $('over-sub').textContent = Game.mode !== 'arcade' || !d ? '(in this timeline)' : V === 'campaign' ? `(in this timeline) · Experiment ${ROMAN[d.chapter || 1]}, ${CHAPTERS[(d.chapter || 1) - 1].title}: inconclusive.` : V === 'programme' ? `(in this timeline) · ${Programme.label()}: funding withdrawn.` : `(in this timeline) · ${VARIANT_NAME[V]}, wave ${Game.wave}: data lost.`;
    if (Game.daily) $('over-sub').textContent = `(in this timeline) · Daily experiment, ${Daily.label(Game.daily)}: wave ${Game.wave}.`;
    const rows = [
      ['Score', fmtInt(Game.score), true], ['Wave reached', String(Game.wave)], ['Time in the box', fmtTime(st.time)],
      ['Kills', fmtInt(st.kills)], ['Measurements survived', String(st.survived)], ['Most cats at once', String(st.maxBranches)],
      ['Bosses defeated', String(st.bossKills)], ['Cats lost', String(st.catsLost)], ['Grazes', fmtInt(st.grazes)],
    ];
    this.renderStats($('over-stats'), rows);
    this.earnLine($('over-earn'), res);
    $('over-odds').innerHTML = '';
    $('over-odds').append(document.createTextNode('The probability of this exact timeline was '), el('b', '', fmtOddsLog(st.log10p)), document.createTextNode('. Every other version of you is somewhere else, doing better or worse.'));
    this.report($('over-report'), res, 'dead');
    $('obit').textContent = this.obituary();
    $('obit-row').hidden = !this.sample; $('obit-note').textContent = this.sample ? 'Uses your Claude usage.' : '';
    $('b-obit').disabled = false; $('share-text').hidden = true;
    $('b-over-grants').hidden = !res;
    $('scr-over').hidden = false;
    $('b-again').focus();
  },
  showVictory(res) {
    this.hushToasts();
    this.endScreen(res);
    const st = Game.stats, prog = Game.variant === 'programme';
    $('win-h').textContent = prog ? 'Published.' : 'The box is open.';
    $('win-sub').textContent = prog ? `${Programme.rooms} rooms, ${st.bossKills} bosses, and the paper is out. The cat is alive.` : 'The cat is alive. In this timeline, at least.';
    this.renderStats($('win-stats'), [
      ['Score', fmtInt(Game.score), true], ['Difficulty', DIFFS[Game.diffId].name], ['Time in the box', fmtTime(st.time)],
      ['Kills', fmtInt(st.kills)], ['Bosses defeated', String(st.bossKills)], ['Measurements survived', String(st.survived)], ['Most cats at once', String(st.maxBranches)],
    ]);
    this.earnLine($('win-earn'), res);
    const w = $('win-odds'); w.innerHTML = '';
    w.append(document.createTextNode(`${Player.name} is alive. Out of every timeline that opened this box, yours had odds of `), el('b', '', fmtOddsLog(st.log10p)), document.createTextNode(Save.unlocked('endless') ? '. Endless and Boss rush are open.' : '. Beat three different bosses, or finish on Undergrad or harder, to open Endless and Boss rush.'));
    this.report($('win-report'), res, 'win'); $('win-obit').textContent = Paper.alive();
    $('scr-win').hidden = false; $('b-win-endless').focus();
  },
  causeText(c = Game.stats.lastCause || 'bullet') { return causeLine(c); },
  // a few short paragraphs, built from what actually happened
  obituary() {
    const st = Game.stats, d = Director.def, name = st.deadName || Player.name;
    const tl = '0x' + Math.floor(Math.abs(st.log10p * 1e5 + Game.score) % 0xffffff).toString(16).toUpperCase().padStart(6, '0');
    const waveName = d ? (d.boss ? BOSS_DEFS[d.boss].name : d.name) : 'the laboratory', P = [];
    P.push(`${name} (timeline ${tl}) died in wave ${Game.wave}, ${waveName}, after ${fmtTime(st.time)} in the box. They were ${this.causeText()}.`);
    const lost = st.lost.filter(c => c.name !== name);
    if (lost.length) {
      const few = lost.slice(-4).reverse().map(c => `${c.name} (${this.causeText(c.cause).replace(/^measured by /, '')}, wave ${c.wave})`);
      P.push(`${name} was predeceased by ${lost.length} of their own branches: ${few.join(', ')}${lost.length > 4 ? ', and ' + (lost.length > 5 ? lost.length - 4 + ' others whose names' : '1 other whose name') + ' the universe did not keep' : ''}. They are survived by ${st.maxBranches > 1 ? st.maxBranches - 1 : 'no'} versions of themselves in neighbouring timelines, none of whom return calls.`);
    } else P.push(st.maxBranches > 1 ? `${name} split into as many as ${st.maxBranches} cats and lost none of them, which the committee finds suspicious.` : `${name} never once entered superposition, which the committee finds baffling.`);
    if (st.lucky) P.push(`Their luckiest moment came in wave ${st.lucky.wave}: ${st.lucky.cause === 'bullet' ? 'a bullet' : isBody(st.lucky.cause) || /^the /i.test(st.lucky.cause) ? st.lucky.cause : 'the ' + st.lucky.cause} touched them while they were ${st.lucky.n} cats, with a ${Math.round(st.lucky.p * 100)}% chance of death, and they walked away.`);
    const disc = Mods.list().map(o => o.p.name), paper = st.papers[st.papers.length - 1];
    const school = Mods.school ? `A committed ${{ cph: 'Copenhagenist', mw: 'Many-Worlder', pw: 'Bohmian', qb: 'QBist', sd: 'Superdeterminist' }[Mods.school]}` : 'Never one to pick an interpretation';
    P.push(`${school}, ${name} ${disc.length ? 'made ' + disc.length + ' discover' + (disc.length === 1 ? 'y' : 'ies') + ' (' + disc.slice(0, 4).join(', ') + (disc.length > 4 ? ', …' : '') + ')' : 'made no discoveries'}${paper ? ` and is best remembered for a paper in ${paper.journal} on ${BOSS_DEFS[paper.boss].name}` : ''}.`);
    P.push(pick(['In lieu of flowers, please do not open the box.', 'The family asks that you stop observing them.', 'A memorial will be held in every timeline except this one.', 'They are not dead, merely very improbable.', 'Their final words were a superposition of two different sentences.']));
    return P.join('\n\n');
  },
  async claudeObit() {
    if (!this.sample) return;
    const btn = $('b-obit'), out = $('obit'), note = $('obit-note');
    btn.disabled = true; note.textContent = 'Thinking…';
    const st = Game.stats, d = Director.def;
    const facts = {
      catName: st.deadName || Player.name, wave: Game.wave, waveName: d ? (d.boss ? BOSS_DEFS[d.boss].name : d.name) : 'the laboratory', difficulty: DIFFS[Game.diffId].name, score: Game.score, timeInBox: fmtTime(st.time),
      kills: st.kills, bossesDefeated: st.bosses.map(k => BOSS_DEFS[k].name), measurementsSurvived: st.survived, oddsOfThisTimeline: fmtOddsLog(st.log10p), mostCatsAtOnce: st.maxBranches,
      causeOfDeath: this.causeText(), interpretation: Mods.school ? SCHOOLS[Mods.school].name : 'none', discoveries: Mods.list().map(o => o.p.name),
      branchesLost: st.catsLost, someLostBranches: st.lost.slice(-8).map(c => ({ name: c.name, wave: c.wave, takenBy: this.causeText(c.cause) })),
      luckiestMoment: st.lucky ? { wave: st.lucky.wave, chanceOfDeath: Math.round(st.lucky.p * 100) + '%', catsAtTheTime: st.lucky.n, cause: st.lucky.cause } : null,
      papersPublished: st.papers.map(p => ({ journal: p.journal, abstract: p.text })), perfectFolds: st.perfect, elitesDefeated: st.eliteKills,
    };
    const prompt = 'Write a funny obituary (130 to 180 words, plain text in two or three short paragraphs, no title, no markdown) for a cat from a quantum bullet-hell game about Schrödinger’s cat. Write it in the voice of a deadpan physics journal publishing a retraction notice that slowly turns into a eulogy. Mention the cat by name, a few of the lost branches by name, and the luckiest moment. Use these facts exactly and invent nothing that contradicts them:\n' + JSON.stringify(facts, null, 1);
    try {
      const { text } = await this.sample(prompt, { onText: ({ text }) => { out.textContent = text; note.textContent = ''; } });
      out.textContent = text; note.textContent = 'Written by Claude.';
    } catch (e) {
      const code = e && e.code;
      if (code === 'not_granted' || code === 'sampling_disabled' || code === 'not_declared' || code === 'capability_disabled' || code === 'capability_removed') { $('obit-row').hidden = true; this.sample = null; return; }
      if (e && e.text) out.textContent = e.text;
      note.textContent = code === 'rate_limited' ? 'Claude is busy. Try again in a bit.' : code === 'refused' ? 'Claude declined that one.' : 'Could not reach Claude. Try again.';
      btn.disabled = false;
    }
  },
  // in fullscreen a tap of Escape belongs to the game (close a menu, pause) and holding it leaves. Safari and Firefox take that as an
  // option here; Chrome and Edge want the key asked for once fullscreen is on, and refuse inside a frame such as the claude.ai viewer
  fullscreen() {
    const d = document, el = d.documentElement;
    try {
      if (d.fullscreenElement || d.webkitFullscreenElement) (d.exitFullscreen || d.webkitExitFullscreen).call(d);
      else { const p = (el.requestFullscreen || el.webkitRequestFullscreen).call(el, { keyboardLock: 'browser' }); if (p && p.catch) p.catch(() => this.toast('Fullscreen is not available here.')); }
    } catch (e) { this.toast('Fullscreen is not available here.'); }
  },
  copyResult(win) {
    const st = Game.stats, D = DIFFS[Game.diffId].name;
    const text = Game.daily ? Daily.shareText() : win
      ? `Schrödinger’s Bullet Hell: ${Player.name} opened the box on ${D}. ${fmtInt(Game.score)} points in ${fmtTime(st.time)}, every boss down, ${st.survived} measurements survived, and the odds of my timeline were ${fmtOddsLog(st.log10p)}. The cat is alive.`
      : `Schrödinger’s Bullet Hell (${D}${Game.variant !== 'campaign' ? ', ' + (Game.variant === 'endless' ? 'Endless' : 'Boss rush') : ''}): ${st.deadName || Player.name} reached wave ${Game.wave} with ${fmtInt(Game.score)} points. Survived ${st.survived} measurement${st.survived === 1 ? '' : 's'}, ${st.maxBranches > 1 ? 'was ' + st.maxBranches + ' cats at once' : 'never split'}, and the odds of my timeline were ${fmtOddsLog(st.log10p)}. The cat is dead (in this timeline).`;
    const done = () => this.toast('Result copied');
    const copy = () => { try { navigator.clipboard.writeText(text).then(done, () => this.copyFallback(text)); } catch (e) { this.copyFallback(text); } };
    // on a phone, the share menu (WhatsApp, Instagram…) is where a result wants to go
    if (canShareNative()) navigator.share({ text }).catch(e => { if (!e || e.name !== 'AbortError') copy(); });
    else copy();
  },
  shareLabels() { if (canShareNative()) for (const id of ['b-copy', 'b-win-copy']) { const b = $(id); if (b) b.textContent = 'Share result'; } },
  copyFallback(text) {
    const o = $('share-text'); o.textContent = text; o.hidden = false;
    const r = document.createRange(); r.selectNodeContents(o); const sel = getSelection(); sel.removeAllRanges(); sel.addRange(r);
    this.toast('Selected. Copy it with your keyboard or the share menu.');
  },
  // immediate feedback (replaces whatever is showing)
  toast(msg, ms = 2400) { this.showToast({ title: '', desc: msg, ms }); },
  // menus own the screen: a hint toast left over from play would sit on top of their buttons
  // (a pause only hides it: what was still waiting comes back afterwards)
  hushToasts(keep) {
    if (!keep) this.toastQ.length = 0;
    clearTimeout(this.toastT); const t = $('toast'); if (t) t.classList.remove('on'); this.toastOn = false;
    if (keep) this.toastT = setTimeout(() => this.nextToast(), 400);
  },
  // explanations queue up behind each other, and during a run they wait for a calm moment (Game.calm).
  // o: now = can't wait, sfx = the sound it comes with, pub = { name, cites, medals } for a publication, so several can share one note
  note(title, desc, ms = 5200, o = {}) {
    const q = this.toastQ, it = { title, desc, ms, ...o }; if (it.now) q.unshift(it); else q.push(it);
    if (q.length > 12) q.splice(Math.max(0, q.findIndex(x => !x.pub && !x.now)), 1);
    if (!this.toastOn) { clearTimeout(this.toastT); this.toastT = setTimeout(() => this.nextToast(), 80); } // so that what comes in the same moment can share it
  },
  // what to say next: every publication that is waiting in one line, then up to three other notes together (sideways phone two, upright phone one at a time: there the box reaches the cats)
  gather() {
    const q = this.toastQ, pubs = q.filter(x => x.pub), max = !onPhone() ? 3 : innerWidth > innerHeight ? 2 : 1, L = [];
    const out = x => { q.splice(q.indexOf(x), 1); L.push(x); };
    while (q.length && L.length < max) {
      const x = q[0]; if (!x.pub) { out(x); if (x.now) break; continue; }
      for (const p of pubs) q.splice(q.indexOf(p), 1);
      if (pubs.length === 1) { L.push(x); continue; }
      const names = pubs.map(p => p.pub.name), more = names.length - 4, sum = k => pubs.reduce((s, p) => s + p.pub[k], 0), m = sum('medals');
      L.push({ title: 'Published: ' + (more > 0 ? names.slice(0, 4).join(', ') + ' and ' + more + ' more' : names.slice(0, -1).join(', ') + ' and ' + names[names.length - 1]), desc: '+' + sum('cites') + ' citations' + (m ? ', +' + m + (m === 1 ? ' medal' : ' medals') : '') + '.', ms: 4800, sfx: x.sfx });
    }
    return { lines: L, ms: Math.min(Math.max(...L.map(x => x.ms)) + 1400 * (L.length - 1), Game.calmLeft() + 1500), sfx: (L.find(x => x.sfx) || {}).sfx };
  },
  showToast(item) {
    const box = $('toast'), many = item.lines && item.lines.length > 1; box.textContent = '';
    for (const x of item.lines || [item]) {
      const to = many ? el('p') : box; if (many) box.append(to);
      if (x.title) to.append(el('b', '', x.title + '. '));
      to.append(document.createTextNode(x.desc));
    }
    if (item.sfx) Audio2.sfx(item.sfx);
    box.classList.add('on'); this.toastOn = true;
    clearTimeout(this.toastT);
    this.toastT = setTimeout(() => { box.classList.remove('on'); this.toastOn = false; this.toastT = setTimeout(() => this.nextToast(), 380); }, item.ms);
  },
  nextToast() {
    if (this.toastOn || !this.toastQ.length) return;
    if (!this.toastQ[0].now && (!$('scr-choice').hidden || !Game.calm())) { clearTimeout(this.toastT); this.toastT = setTimeout(() => this.nextToast(), 300); return; } // notes wait until you have chosen, or until the fight is over
    this.showToast(this.gather());
  },
  showChoice(title, sub, done, paper) { Screens.choice(title, sub, done, paper); },
  showSchool(done, paper) { Screens.school(done, paper); },
  showSpec(done) { Screens.spec(done); },
  // ----- laboratory -----
  buildLab() {
    const mk = (parent, label, onClick, pressed) => {
      const b = document.createElement('button'); b.className = 'chip' + (pressed === undefined ? ' sel' : ''); b.textContent = label;
      if (pressed !== undefined) b.setAttribute('aria-pressed', String(pressed));
      b.addEventListener('click', () => { onClick(b); b.blur(); });
      $(parent).append(b); return b;
    };
    // what was called since the arena was last empty, and how often, for the code of this setup. thing(): a button that calls something, under the name it has in a code
    const things = {}, one = id => { things[id](); const c = this.labCalled.find(x => x[0] === id); if (c) c[1]++; else this.labCalled.push([id, 1]); };
    const thing = (parent, label, id, does) => { things[id] = does; mk(parent, label, () => one(id)); }, crew = (label, type, n = 1) => thing('lab-spawn', label, type, sp(type, n));
    const summon = k => { Game.removeBoss(); Game.spawnBoss(k, 0); Director.phase = 'boss'; this.labBoss = k; };
    this.labAnom = {};
    for (const id of LAW_IDS) this.labAnom[id] = mk('lab-anoms', LAWS[id].name, () => { Anom.toggle(id); this.syncLab(); }, false);
    const sp = (type, n = 1) => () => { for (let k = 0; k < n; k++) { const p = Game.farPoint(300, 100); if (type === '@triad') Game.queueSpawn('@triad', p.x, p.y); else Game.queueSpawn(type, p.x + rand(-40, 40), p.y + rand(-40, 40), k * 0.05); } };
    crew('Electrons ×8', 'electron', 8); crew('Protons ×3', 'proton', 3); crew('Muons ×4', 'muon', 4); crew('Logical qubits ×2', 'logical', 2);
    crew('Tachyons ×2', 'tachyon', 2); crew('Quark triad', '@triad'); crew('Physicists ×2', 'physicist', 2);
    crew('Positrons ×5', 'positron', 5); crew('Spin turret', 'turret'); crew('Magnetar', 'magnetar');
    thing('lab-spawn', 'Neutrinos ×4', 'neutrinos', () => GROUPS.neutrinos.spawn()); crew('Neutrons ×2', 'neutron', 2); crew('Alpha ×2', 'alpha', 2);
    crew('Atom', 'atom'); crew('Higgs boson', 'higgs'); crew('Dark matter', 'darkmatter');
    crew('Bound pair', '@twins'); crew('Shade + Anchor', '@shade'); crew('Mirror pair', '@mirror'); crew('Bell pair', '@bell');
    for (const k of ELITE_IDS) thing('lab-elite', ET[k].info[0], k, sp(k));
    thing('lab-elite', 'Lab assistant (needs an elite)', 'assistant', sp('assistant'));
    HOLE_CLASS.forEach((C, c) => thing('lab-holes', C.id[0].toUpperCase() + C.id.slice(1), 'hole:' + C.id, () => { const p = Game.farPoint(380, 220); Holes.add(p.x, p.y, sampleMass(30, c), { tag: 'lab' }); }));
    const pair = (m1, m2, gap) => () => { const p = Game.farPoint(500, 300); [[m1, -1], [m2, 1]].forEach(([M, s]) => { const h = Holes.add(p.x + s * gap, p.y, M, { arrive: 0, tag: 'lab' }); h.born = 1; }); };
    thing('lab-holes', 'Equal pair (merge)', 'holes:equal', pair(30, 30, 70)); thing('lab-holes', 'Unequal pair (recoil)', 'holes:unequal', pair(60, 20, 75)); thing('lab-holes', 'Heavy pair (supermassive)', 'holes:heavy', pair(6e4, 5.5e4, 140));
    mk('lab-holes', 'Remove holes', () => { Holes.clear(); this.labCalled = this.labCalled.filter(c => !c[0].startsWith('hole')); });
    for (const id of EVENT_IDS) thing('lab-events', EVENTS[id].name, 'sky:' + id, () => Events.start(id));
    for (const k of BOSS_ORDER) mk('lab-boss', BOSS_DEFS[k].name, () => summon(k));
    // [name, what it does, is it on?]; the lasting ones survive a death here, and all of them end with the visit
    const P = Player, last = k => [() => { P[k] = P[k] > 1e6 ? 0 : 1e9; }, () => P[k] > 1e6];
    const cats = q => [1 << q, () => P.boost > 1e6 && P.maxQ() === q];
    const CHEATS = [
      ...[5, 6, 7, 8].map(q => { const [n, on] = cats(q); return [n + ' cats', () => { if (on()) { P.boost = P.boostQ = 0; P.toCats(Math.min(P.nq, P.maxQ())); } else P.toCats(q); }, on]; }),
      ['Untouchable', () => { Game.labGod = !Game.labGod; }, () => Game.labGod],
      ['Absolute zero', ...last('fridge')], ['Piercing shots', ...last('pierce')], ['Double fire', ...last('kick')], ['Slow enemies', ...last('echo')],
      ['Bullet time', () => { Game.debugSpeed = Game.debugSpeed === 0.4 ? 1 : 0.4; }, () => Game.debugSpeed === 0.4],
    ];
    thing('lab-cheats', 'Every power-up', 'powers', () => ['H', 'T', 'F', 'E', 'S', 'C', 'cool'].forEach((k, i) => { const a = i / 7 * TAU; Game.spawnPickup(k, clamp(P.x + Math.cos(a) * 150, 20, W - 20), clamp(P.y + Math.sin(a) * 150, 20, H - 20)); }));
    this.labCheat = CHEATS.map(([name, act, on]) => [mk('lab-cheats', name, () => { act(); this.syncLab(); }, on && false), on, act]);
    // each section folds away; the lab remembers which ones you left open
    const open = new Set(store('labOpen') || []);
    for (const d of document.querySelectorAll('#lab .lab-sec')) { d.open = open.has(d.dataset.k); d.addEventListener('toggle', () => { if (d.open) open.add(d.dataset.k); else open.delete(d.dataset.k); store('labOpen', [...open]); }); }
    const clear = () => { Game.removeBoss(); Holes.clear(); Events.clear(); for (const e of Game.enemies) e.dead = true; Game.enemies = []; Game.triads = []; Game.spawns = []; EB.n = 0; this.labReset(); };
    $('lab-clear').addEventListener('click', clear);
    // a setup as a code: the switches (32 to 256 cats, then the cheats in LAB_IDS's order), and what was called
    const SW = this.labCheat;
    this.labCode = () => writeLab(LAB_IDS, { laws: Anom.ids().filter(id => !Events.list.some(v => v.own && v.own === Anom.on[id])), boss: this.labBoss, cats: 5 + SW.slice(0, 4).findIndex(c => c[1]()), cheats: LAB_IDS.cheats.filter((_, k) => SW[4 + k][1]()), things: this.labCalled });
    this.labLoad = text => { // everything that is there goes first
      const s = readLab(LAB_IDS, text); if (!s) return false; clear(); Anom.set(s.laws);
      LAB_IDS.cheats.forEach((id, k) => { if (SW[4 + k][1]() !== s.cheats.includes(id)) SW[4 + k][2](); });
      for (let q = 5; q <= 8; q++) if (SW[q - 5][1]() && q !== s.cats) SW[q - 5][2](); if (s.cats && !SW[s.cats - 5][1]()) SW[s.cats - 5][2]();
      if (s.boss) summon(s.boss); for (const [id, n] of s.things) if (things[id]) for (let k = 0; k < n; k++) one(id); this.syncLab();
      const some = (n, one, after = '') => n ? n + ' ' + one + (n === 1 ? '' : 's') + after : '', what = [some(s.laws.length, 'law', ' suspended'), s.boss && BOSS_DEFS[s.boss].name, some(s.things.reduce((a, t) => a + t[1], 0), 'thing', ' summoned'), some(s.cheats.length + (s.cats ? 1 : 0), 'cheat')].filter(Boolean);
      this.toast(what.length ? 'Loaded: ' + what.join(', ') + '.' : 'Loaded: an empty laboratory.', 3600); return true;
    };
    const code = $('lab-code'), paste = () => { code.hidden = false; code.value = ''; code.focus(); this.toast('Paste the code into the box above.', 3200); }; // where a page may not read the clipboard
    code.addEventListener('input', () => { if (this.labLoad(code.value)) { code.hidden = true; code.blur(); } }); code.addEventListener('keydown', e => e.stopPropagation());
    $('lab-copy').addEventListener('click', e => { e.currentTarget.blur(); const c = this.labCode(), ok = () => { code.hidden = true; this.toast('Copied. Send it to a friend: they press “Load a copied code” in their Laboratory.', 4200); }, no = () => { code.hidden = false; code.value = c; code.focus(); code.select(); this.toast('Select the code and copy it.'); }; try { navigator.clipboard.writeText(c).then(ok, no); } catch (_) { no(); } });
    $('lab-load').addEventListener('click', e => { e.currentTarget.blur(); try { navigator.clipboard.readText().then(t => { if (!this.labLoad(t)) this.toast('No lab code there. Copy one first, it begins with LAB1, then press this again.', 4200); }, paste); } catch (_) { paste(); } });
    $('lab-exit').addEventListener('click', () => this.toTitle());
    $('lab-min').addEventListener('click', () => { this.labMin(!$('lab').classList.contains('min')); this.placeLab(); });
    // the bench panel moves by its head, like the apparatus layout's
    const head = $('lab-top'); let pd = null;
    head.addEventListener('pointerdown', e => {
      if (e.target.closest('button')) return;
      const r = $('lab').getBoundingClientRect(); pd = { id: e.pointerId, dx: e.clientX - r.left, dy: e.clientY - r.top };
      try { head.setPointerCapture(e.pointerId); } catch (_) {} e.preventDefault();
    });
    head.addEventListener('pointermove', e => { if (!pd || pd.id !== e.pointerId) return; Settings.labPos = [(e.clientX - pd.dx) / innerWidth, (e.clientY - pd.dy) / innerHeight]; this.placeLab(); });
    const end = e => { if (pd && pd.id === e.pointerId) { pd = null; saveSettings(); } };
    head.addEventListener('pointerup', end); head.addEventListener('pointercancel', end);
    window.addEventListener('resize', () => this.placeLab());
  },
  labCalled: [], labBoss: '',
  labReset() { this.labCalled = []; this.labBoss = ''; },
  labMin(on) {
    $('lab').classList.toggle('min', on); const b = $('lab-min');
    b.textContent = on ? '+' : '–'; b.setAttribute('aria-expanded', String(!on)); b.setAttribute('aria-label', on ? 'Open the panel' : 'Fold the panel away');
  },
  placeLab() {
    const L = $('lab'), q = Settings.labPos;
    if (!q) { L.classList.remove('moved'); L.style.left = L.style.top = ''; return; }
    L.classList.add('moved'); const r = L.getBoundingClientRect();
    L.style.left = clamp(q[0] * innerWidth, 4, Math.max(4, innerWidth - r.width - 4)) + 'px';
    L.style.top = clamp(q[1] * innerHeight, 4, Math.max(4, innerHeight - r.height - 4)) + 'px';
  },
  syncLab() {
    if (!this.labAnom) return;
    for (const id of LAW_IDS) this.labAnom[id].setAttribute('aria-pressed', String(Anom.active(id)));
    for (const [b, on] of this.labCheat) if (on) b.setAttribute('aria-pressed', String(!!on()));
  },
};
