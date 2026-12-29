// ---------- menus: new experiment, grant office, lab notebook, settings, discoveries ----------
const el = (tag, cls, text) => { const n = document.createElement(tag); if (cls) n.className = cls; if (text !== undefined) n.textContent = text; return n; };
const keyName = c => ({ Space: 'Space', Escape: 'Esc', ShiftLeft: 'L-Shift', ShiftRight: 'R-Shift', ControlLeft: 'L-Ctrl', ControlRight: 'R-Ctrl', AltLeft: 'L-Alt', AltRight: 'R-Alt', Enter: 'Enter', Tab: 'Tab', Backquote: '`' }[c] || c.replace(/^Key|^Digit/, '').replace(/^Arrow(.*)/, '$1 arrow').replace(/^Numpad/, 'Num '));
// every mode beyond the campaign is played on Graduate or harder; the easier settings are for learning, in the campaign
const gradOnly = v => v === 'programme' || v === 'endless' || v === 'rush';
const VARIANT_NAME = { campaign: 'Campaign', programme: 'Research programme', endless: 'Endless', rush: 'Boss rush', daily: 'Daily' };
function relDate(ms) {
  const s = (Date.now() - ms) / 1000;
  if (s < 90) return 'just now'; if (s < 3600) return Math.round(s / 60) + ' min ago'; if (s < 86400) return Math.round(s / 3600) + ' h ago';
  const d = new Date(ms); return d.toLocaleDateString('en-GB', { day: 'numeric', month: 'short' });
}
// the settings screen, as data. A tab is [name, rows], or [name, () => rows]. A row is one of
//   'Heading'                              a heading inside the tab
//   render(box)                            draws its own rows
//   [control, key, label, help, options]   help is what the setting is, if its name doesn't say it
// Under each choice the page says what the current one does: a switch has says: [when on, when off],
// and an option in a list is [value, label, what it does].
const layoutBtn = (label, help) => ['btn', 'btnLayout', label, help, { text: 'Arrange', fn: () => TouchLayout.open('scr-settings') }];
const PINNED = 'Every chapter and wave keeps this colour.';
const CONTROL_ROWS = {
  press: ['Focus and sprint',
    ['seg', 'focusMode', 'Focus button', null, { opts: [['hold', 'Hold', 'You focus for as long as you hold it.'], ['toggle', 'Toggle', 'Press once to focus, and again to stop.']] }],
    ['seg', 'sprintMode', 'Sprint button', null, { opts: [['hold', 'Hold', 'Tap to dash, hold to sprint.'], ['toggle', 'Toggle', 'Press once to sprint, and again to stop. There is no quick dash.']] }]],
  touch: ['Touch screen',
    layoutBtn('Touch button layout', 'Tap a button to pick it, drag it to move it, pinch it to resize it. Upright and sideways are saved separately.'),
    ['tog', 'lefty', 'Left-handed', null, { says: ['Your right thumb moves. Split, fold and focus are on the left.', 'Your left thumb moves. Split, fold and focus are on the right.'] }],
    ['tog', 'btnLabels', 'Button labels', null, { says: ['Each button has its name under it.', 'The buttons only show their symbols.'] }]],
  buzz: ['Vibration',
    ['tog', 'vibrate', 'Vibration in play', null, { says: ['Your phone or controller shakes on hits, splits, folds, power-ups and bosses.', 'Nothing shakes while you play.'] }],
    ['tog', 'uiHaptics', 'Button feedback', 'Android phones, and iPhones up to iOS 26.4. Later iPhones and iPads can’t.', { says: ['Buttons, switches and sliders buzz under your finger.', 'Buttons don’t buzz.'] }],
    ['range', 'vibAmt', 'Vibration strength', 'For both of these.']],
  keys: ['Keyboard', box => Screens.keyRows(box), 'Controller', box => Screens.padRows(box)],
};
const SETTINGS_UI = [
  ['Gameplay', [
    'Aiming',
    ['tog', 'autoAim', 'Auto-aim', null, { says: ['The game aims for you and leads moving targets.', 'You aim. A touch screen still aims for you when you don’t.'] }],
    ['range', 'aimAssist', 'Auto-aim stickiness', 'Higher stays on one target for longer.'],
    'During a run',
    ['tog', 'bossCam', 'Keep the boss in view', null, { says: ['The camera frames you and the boss, and zooms out when you are far apart.', 'The camera follows only you.'] }],
    ['tog', 'slowmo', 'Slow motion', null, { says: ['Time slows down while a hit is being decided.', 'Time hardly slows when you are hit.'] }],
    ['tog', 'countdown', 'Countdown after a pause', null, { says: ['Counts 3, 2, 1 before the run moves again.', 'The run moves again at once.'] }],
    ['tog', 'hints', 'Hints', null, { says: ['Shows the key for a move the first few times it would help, and rings new enemies.', 'No hints while you play.'], extra: () => { const b = el('button', 'icon-btn', 'Show again'); b.setAttribute('aria-label', 'Show first-time hints again'); b.addEventListener('click', () => { Guide.seen = new Set(); store('seen', []); Game.toasts.clear(); UI.toast('First-time hints will show again.'); }); return b; } }],
  ]],
  ['Controls', () => { const C = CONTROL_ROWS; return Input.touchMode || matchMedia('(pointer:coarse)').matches ? [...C.press, ...C.touch, ...C.buzz, ...C.keys] : [...C.press, ...C.keys, ...C.buzz, ...C.touch]; }],
  ['Display', [
    'Text',
    ['seg', 'textSize', 'Text size', null, { opts: [[0.9, 'Small', 'Smaller text in menus and in the HUD.'], [1, 'Normal', 'The standard size, a little bigger on touch screens.'], [1.15, 'Large', 'Bigger text in menus and in the HUD.'], [1.3, 'Max', 'The biggest text. Some menus scroll more.']] }],
    'Speed',
    ['seg', 'quality', 'Quality', null, { opts: [['auto', 'Auto', 'Sharp, and lowers the resolution by itself if the game slows down.'], ['high', 'High', 'Always sharp, even if the game slows down.'], ['medium', 'Med', 'A little softer, and lighter on your device.'], ['low', 'Low', 'The softest picture, and the fastest.']], get: () => R.quality, set: v => { R.quality = v; R.dyn = 1; store('quality', v); resizeRenderer(); } }],
    ['tog', 'fps', 'Show frame rate', null, { says: ['Frames per second are in the bottom corner.', 'No frame rate on screen.'] }],
    'Space',
    ['seg', 'bend', 'Space bending', 'Only the look: gravity pulls just as hard. Dark matter always bends light, or you could never find it.', { opts: [
      ['off', 'Off', 'Space stays flat. The fastest choice.'],
      ['holes', 'Black holes', 'Only black holes visibly bend space.'],
      ['dense', '+ Neutron stars', 'Only the most extreme things visibly bend space: black holes, neutron stars, magnetars, quasars and wormholes.'],
      ['all', 'All', 'Everything heavy visibly bends space: also elites, bosses, and you when you have many cats.']] }],
    ['tog', 'gridWarp', 'Moving grid', null, { says: ['The background grid ripples from blasts and sags under heavy things.', 'The background grid stays flat and still.'] }],
    'Picture',
    ['select', 'theme', 'Background colour', null, { opts: () => [['auto', 'Changes as you play', 'Each chapter has its own colour, tinted by your palette.'], ['chapter', 'Chapters only', 'Each chapter has its own colour, whatever your palette.'], ...THEMES.map(t => [t.id, t.name, PINNED])] }],
    ['tog', 'calmBg', 'Calm background', null, { says: ['The grid and the nebula dim when there are many bullets or a boss.', 'The background stays bright during fights.'] }],
    ['range', 'shots', 'Your shots', 'How bright your own bullets are. Lower makes enemy bullets easier to see.', { min: 0.2, max: 1 }],
    ['range', 'fx', 'Glow and film effects', 'Bloom, colour fringes, grain and scanlines.'],
  ]],
  ['HUD', [
    'Layout',
    layoutBtn('HUD layout', 'Tap a part to pick it, drag it to move it, pinch it to resize it. Upright and sideways are saved separately.'),
    ['range', 'hudScale', 'HUD size', 'Everything at once. The three below change one part on top of this.', { min: 0.75, max: 1.5 }],
    ['range', 'hudPsi', 'Wavefunction panel', 'Bottom left, with the power-ups above it.', { min: 0.6, max: 1.8 }],
    ['range', 'hudStrip', 'Control strip and tray', 'The keys along the bottom, and the power-up tray.', { min: 0.6, max: 1.8 }],
    ['range', 'hudFeed', 'Message feed', 'Bottom right.', { min: 0.6, max: 1.8 }],
    'What it shows',
    ['tog', 'hudMinimal', 'Minimal HUD', null, { says: ['The law explanation and the smaller readouts are hidden.', 'The law explanation and all readouts are shown.'] }],
    ['tog', 'strip', 'Control strip', 'Not on touch screens.', { says: ['Your four moves and their keys are along the bottom, lit when ready.', 'Your moves are not shown along the bottom.'] }],
    ['tog', 'odds', 'Death odds', null, { says: ['Shows 1/N next to your cats when a bullet gets close.', 'No odds next to your cats.'] }],
    ['tog', 'popups', 'Score pop-ups', null, { says: ['Points float up from everything you hit.', 'Only bonuses float up.'] }],
    ['seg', 'ctext', 'Combat text', null, { opts: [['off', 'Off', 'No words in the arena.'], ['min', 'Minimal', 'A few words at a time, like “spaghettified”.'], ['full', 'Full', 'Every word, and everything the physicists say.']] }],
    ['tog', 'splits', 'Speedrun splits', null, { says: ['Your time per wave against your best, bottom right.', 'No wave times on screen.'] }],
  ]],
  ['Sound', [
    'Volume',
    ['tog', 'sound', 'Sound', 'M switches it during play.', { says: ['You hear everything below.', 'The whole game is silent.'] }],
    ['range', 'vol', 'Master volume'], ['range', 'musicVol', 'Music volume'], ['range', 'sfxVol', 'Effects volume'],
    ['tog', 'uiSounds', 'Menu clicks', null, { says: ['Buttons, switches and sliders click, at the effects volume.', 'Menus are silent.'] }],
    'Music',
    ['tog', 'music', 'Music', null, { says: ['Music plays in menus and runs.', 'No music.'] }],
    box => Screens.musicPlayer(box),
    'Announcer',
    ['seg', 'announcer', 'Announcer', null, { opts: [['off', 'Off', 'The announcer never speaks.'], ['some', 'Key moments', 'Speaks for waves, bosses, hits and big moments.'], ['all', 'Chatty', 'Speaks more often, about small things too.']], set: v => { Settings.announcer = v; Settings.voice = v !== 'off'; Screens.applySetting('voice'); } }],
    ['select', 'voiceName', 'Announcer voice', 'The voices come from your device.', { opts: () => [['', 'Best available'], ...Audio2.voices().map(v => [v.name, v.name + ' (' + v.lang + ')'])], extra: () => { const b = el('button', 'icon-btn', 'Test'); b.addEventListener('click', () => { Audio2.voice = null; Audio2.say('The cat is alive. In this timeline.', 3, true); }); return b; } }],
  ]],
  ['Accessibility', [
    'Easier to see',
    ['select', 'cb', 'Colour-blind mode', null, { opts: () => [['off', 'Off', 'The game’s own colours.'], ['deutan', 'Deuteranopia (red–green)', 'Reds turn orange and greens turn blue, so they never look alike.'], ['protan', 'Protanopia (red–green)', 'Reds turn amber and greens turn blue, so they never look alike.'], ['tritan', 'Tritanopia (blue–yellow)', 'Yellows turn pink and blues turn teal, so they never look alike.'], ['contrast', 'High contrast', 'Purer colours, white text and a darker grid.']] }],
    ['tog', 'highVis', 'High visibility', null, { says: ['Bold, bright HUD text with dark bands behind it, and brighter cats.', 'Thinner and dimmer HUD text.'] }],
    ['seg', 'bulletOutline', 'Bullet outlines', null, { opts: [['off', 'Off', 'Enemy bullets have no rim.'], ['dark', 'Dark', 'A dark rim sets enemy bullets apart from the glow.'], ['light', 'Light', 'A light rim sets enemy bullets apart from the dark.']] }],
    ['tog', 'bigDots', 'Always show hitboxes', null, { says: ['A dot on each cat always shows the only spot that can be hit.', 'The dot that shows where a cat can be hit appears only while you focus.'] }],
    'Motion and flashes',
    ['seg', 'shake', 'Screen shake', null, { opts: [['off', 'Off', 'The screen never shakes.'], ['low', 'Low', 'Hits and blasts shake the screen half as much.'], ['full', 'Full', 'Hits and blasts shake the screen.']], get: () => !Settings.shake ? 'off' : (Settings.shakeAmt ?? 1) < 0.75 ? 'low' : 'full', set: v => { Settings.shake = v !== 'off'; Settings.shakeAmt = v === 'low' ? 0.5 : 1; Screens.applySetting('shake'); } }],
    ['tog', 'flashes', 'Screen flashes', null, { says: ['Flashes, inversions and glitches at full strength.', 'Flashes, inversions and glitches are softened.'] }],
    ['tog', 'camRotate', 'Camera rotation', null, { says: ['The Gödel universe turns the whole screen.', 'The screen stays upright. Bullets still curve.'] }],
    ['tog', 'pixelate', 'Pixelation', null, { says: ['The law ℏ = 1 draws the world in big pixels.', 'The world stays sharp under every law.'] }],
  ]],
];
// each settings tab is a page of the setup notebook: its colour and a note in the margin
const SET_PAGE = {
  Gameplay: ['#ff9ad8', 'auto-aim is allowed. the cat does not mind'], Controls: ['#ffcf4a', 'two keys for each action, if you like'],
  Display: ['#4cf2ff', 'dim your own shots to see theirs'], HUD: ['#ffcf4a', 'you can move any part of it'],
  Sound: ['#4cf2ff', 'the detector hums. turn it down if it bothers you'], Accessibility: ['#60ff9c', 'adjust the apparatus to the observer'],
  Save: ['#c9a2ff', 'export before you change devices'],
};
// the controller diagram: [x, y, label, button index] on a 520×250 pad
// what a controller button does now, for the diagram
const padDoes = i => { const a = Object.keys(Input.pads).find(k => Input.pads[k].includes(i)); return a ? PAD_NAMES[i] + ' ' + (ACT_VERB[a] || a) : ''; }, padBoth = (i, j) => Object.values(Input.pads).some(L => L.includes(i) && L.includes(j)) ? PAD_NAMES[i] + ' · ' + padDoes(j) : [padDoes(i), padDoes(j)].filter(Boolean).join(' · ');
const PAD_MAP = [[118, 64, () => padBoth(4, 6), 4], [402, 64, () => padBoth(5, 7), 5], [392, 150, () => padDoes(0), 0], [432, 112, () => padDoes(1), 1], [352, 112, () => padDoes(2), 2, 'up'], [278, 112, () => padDoes(9), 9, 'down'], [140, 150, 'Left stick: move', 10], [330, 200, 'Right stick: aim', 11], [190, 205, 'D-pad: menus', 12]];
const Screens = {
  fromMap: {}, su: null, choiceOpts: [], choiceDone: null, nbTab: 'records',
  init() {
    const on = (id, fn) => $(id).addEventListener('click', fn);
    on('b-setup-back', () => this.close('scr-setup'));
    on('b-grants-back', () => this.close('scr-grants'));
    on('b-nb-back', () => this.close('scr-notebook'));
    on('b-set-back', () => this.close('scr-settings'));
    on('b-cab-back', () => this.close('scr-cabinet'));
    on('b-cab-earn', () => { if (this.cabTab === 'earn') this.cabTab = this.cabWas; else { this.cabWas = this.cabTab; this.cabTab = 'earn'; } this.renderCabinet(); $('cab-body').scrollTop = 0; });
    on('b-begin', () => this.begin());
    for (const v of ['campaign', 'programme', 'endless', 'rush']) on('mode-' + v, () => { const su = this.su; su.variant = v; if (gradOnly(v) && diffRank(su.diff) < diffRank('graduate')) { su.prevDiff = su.diff; su.diff = 'graduate'; } else if (v === 'campaign' && su.prevDiff) { su.diff = su.prevDiff; su.prevDiff = null; } this.renderSetup(); });
    $('use-upg').addEventListener('change', e => { Save.d.useUpg = e.target.checked; Save.write(); });
    $('use-upg2').addEventListener('change', e => { if (this.midRun()) { e.target.checked = Save.d.useUpg; return; } Save.d.useUpg = e.target.checked; Save.write(); });
    on('b-refund', () => this.refund());
    on('b-refs-back', () => this.close('scr-refs'));
    on('b-paper-back', () => this.close('scr-paper'));
    on('rt-refs', () => this.refsTab('refs')); on('rt-hist', () => this.refsTab('hist')); on('rt-cred', () => this.refsTab('cred')); RefPages.init(); CreditPages.init();
    // one revision open at a time, so the page keeps its height
    $('rp-hist').addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; for (const v of $('rp-hist').children) { const on = v === b.parentNode; v.classList.toggle('on', on); v.firstElementChild.setAttribute('aria-expanded', String(on)); } UI.fitScreens(); });
  },
  open(id, from) {
    this.fromMap[id] = from || null;
    if (from) $(from).hidden = true;
    $(id).hidden = false;
  },
  close(id) {
    $(id).hidden = true;
    const f = this.fromMap[id]; this.fromMap[id] = null;
    if (f) { $(f).hidden = false; const p = $(f).querySelector('.btn-primary'); if (p) p.focus(); }
    if (f === 'scr-title' || !f) UI.refreshTitle();
  },
  // ----- references and revision history -----
  refs(from) { this.open('scr-refs', from); RefPages.go(0); CreditPages.go(0); this.refsTab('refs'); $('b-refs-back').focus(); },
  refsTab(k) { document.querySelector('.rp').dataset.tab = k; for (const t of ['refs', 'hist', 'cred']) $('rt-' + t).setAttribute('aria-selected', String(t === k)); UI.fitScreens(); },
  // ----- new experiment -----
  setup(variant, from) {
    const last = Save.d.last;
    const diff = DIFFS[last.diff] && !Save.diffLocked(last.diff) ? last.diff : 'undergrad';
    this.su = { variant, diff, chapter: clamp(last.chapter || 1, 1, Save.reachedFor(diff)) };
    if (gradOnly(variant) && diffRank(diff) < diffRank('graduate')) this.su.diff = 'graduate';
    this.open('scr-setup', from);
    this.renderSetup();
    $('b-begin').focus();
  },
  locked(v) { return v !== 'campaign' && !Save.unlocked(v); },
  renderSetup() {
    const su = this.su, S = Save.d, locked = this.locked(su.variant);
    for (const v of ['campaign', 'programme', 'endless', 'rush']) { const t = $('mode-' + v); t.setAttribute('aria-selected', String(v === su.variant)); t.textContent = v === 'programme' ? 'programme' : VARIANT_NAME[v]; if (v === 'programme') t.prepend(el('span', 'lw', 'Research ')); if (this.locked(v)) { t.append(icon('lock')); t.setAttribute('aria-label', VARIANT_NAME[v] + ', locked'); } else t.removeAttribute('aria-label'); }
    $('mode-note').textContent = su.variant === 'campaign'
      ? 'Ten experiments of four waves: three with laws of physics suspended, then a boss. Beat a boss and you choose a discovery for the rest of the run.'
      : locked ? (su.variant === 'programme' ? 'Beat any boss, on any difficulty, to unlock the Research programme. It is played on Graduate or harder.' : `Beat three different bosses (or finish the campaign on Undergrad) to unlock ${VARIANT_NAME[su.variant]}. Bosses beaten so far: ${Save.bossesBeaten()} of 3. It is played on Graduate or harder.`)
        : su.variant === 'programme' ? 'A new map every run. Three grant cycles of branching rooms: experiments, risky experiments, anomalies, a grant office, peer review and conferences, each cycle ending in a boss. Funding is earned and spent inside the run. Beat the third boss and your paper is published; Tenure track goes on for as long as you last.'
        : su.variant === 'endless' ? 'The waves never stop. Laws combine at random, a random boss arrives every fifth wave, and every wave is harder than the last. The background changes colour as you go.'
          : 'Every boss back to back, each with a law of physics suspended and a discovery after it. Then around again, tougher. Space weather turns up as you go.';
    if (su.variant === 'endless' && !locked) $('mode-note').textContent += ' Elites and space weather (meteor showers, eclipses, black holes) turn up more and more often.';
    if (gradOnly(su.variant) && !locked) $('mode-note').textContent += ' Played on Graduate or harder.';
    $('setup-body').hidden = locked; $('b-begin').disabled = locked;
    const dw = $('diffs'); dw.innerHTML = ''; dw.classList.toggle('four', gradOnly(su.variant));
    for (const id of DIFF_IDS) {
      if (gradOnly(su.variant) && diffRank(id) < diffRank('graduate')) continue;
      const D = DIFFS[id], b = el('button', 'dcard'), lk = Save.diffLocked(id); b.setAttribute('role', 'radio'); b.setAttribute('aria-checked', String(id === su.diff));
      b.style.setProperty('--dc', PAL_CSS[PI_[D.col]]); b.disabled = lk;
      const r = Save.rec(su.variant, id);
      b.append(el('b', '', D.name), el('span', '', lk ? 'Finish the campaign on Reviewer 2 to be considered.' : D.blurb), el('small', '', `${D.lives} lives · score ×${D.score}`));
      b.lastChild.append(el('i', '', (S.cleared[id] ? ' · box opened' : su.variant === 'campaign' && Save.reached(id) > 1 ? ' · ch. ' + ROMAN[Save.reached(id)] : '') + (r.score ? ' · best ' + fmtInt(r.score) : '')));
      if (lk) { b.firstChild.append(icon('lock')); b.setAttribute('aria-label', D.name + ', locked. Finish the campaign on Reviewer 2 to be considered.'); }
      b.addEventListener('click', () => { if (lk) return; su.diff = id; su.chapter = Math.min(su.chapter, Save.reachedFor(id)); this.renderSetup(); });
      dw.append(b);
    }
    $('chap-wrap').hidden = su.variant !== 'campaign';
    const cw = $('chaps'); cw.innerHTML = '';
    const max = Save.reachedFor(su.diff);
    CHAPTERS.forEach((c, i) => {
      const n = i + 1, b = el('button', 'chap'); b.setAttribute('role', 'radio'); b.setAttribute('aria-checked', String(n === su.chapter)); b.disabled = n > max;
      const sm = el('small', '', 'Ch. ' + ROMAN[n]); sm.append(el('i', '', ' · wave ' + (i * CHAPTER_LEN + 1)));
      b.append(sm, el('span', '', n > max ? '???' : c.title));
      b.title = n <= max ? 'Ends with ' + BOSS_DEFS[c.boss].name : 'Reach this chapter on ' + DIFFS[su.diff].name + ' or harder first.';
      b.addEventListener('click', () => { su.chapter = n; this.renderSetup(); });
      cw.append(b);
    });
    const r = Save.rec(su.variant, su.diff), rl = $('rec-line'); rl.innerHTML = '';
    if (r.runs) {
      rl.append(document.createTextNode('Best on this setting: '), el('b', '', fmtInt(r.score)), document.createTextNode(' · furthest wave '), el('b', '', String(r.wave)), document.createTextNode(' · ' + r.runs + ' run' + (r.runs === 1 ? '' : 's')));
      if (r.clears) rl.append(document.createTextNode(' · finished ' + r.clears + '×' + (r.fastest ? ', fastest ' + fmtTime(r.fastest) : '')));
    } else rl.textContent = 'No runs on this setting yet.';
    if (su.variant === 'campaign' && su.chapter > 1) rl.append(document.createTextNode(' Starting at chapter ' + ROMAN[su.chapter] + ' gives you an interpretation and ' + (su.chapter - 1) + ' free discover' + (su.chapter === 2 ? 'y.' : 'ies.')));
    if (su.variant === 'campaign') rl.append(el('span', 'xl', ' Chapters open per difficulty: reaching one on a harder setting opens it on the easier ones too.'));
    $('use-upg').checked = S.useUpg;
    if (!$('scr-setup').hidden) UI.fitScreens();
  },
  begin() {
    const su = this.su; if (!su || this.locked(su.variant) || Save.diffLocked(su.diff)) return;
    const wave = su.variant === 'campaign' ? (su.chapter - 1) * CHAPTER_LEN + 1 : 1, old = !Calib.on && RunSave.load();
    if (old && !$('b-begin').sure) { UI.sure('b-begin', () => {}, 'This ends your saved run (' + RunSave.where(old) + ', ' + RunSave.what(old) + ').', 'rec-line'); return; }
    if (old) { if (performance.now() - $('b-begin').sure.t < 250) return; UI.unsure($('b-begin')); }
    this.fromMap['scr-setup'] = null;
    UI.start(wave, 'arcade', { variant: su.variant, diff: su.diff });
  },
  // ----- grant office -----
  grants(from) { this.open('scr-grants', from); this.renderGrants(); $('b-grants-back').focus(); },
  midRun() { return !Calib.on && !!RunSave.load(); }, // a run waits to be continued: its grants are settled, so the switch is locked
  renderGrants() {
    const S = Save.d, mid = this.midRun(); $('cites-bal').textContent = fmtInt(S.cites); $('use-upg2').checked = S.useUpg;
    $('use-upg2').disabled = mid; $('use-upg2').parentNode.classList.toggle('held', mid); $('use-upg2-t').textContent = mid ? 'Grants locked until your run ends' : 'Use grants in runs';
    const w = $('upgs'); w.innerHTML = '';
    for (const u of UPGRADES) {
      const l = S.upg[u.id] || 0, maxed = l >= u.max, cost = maxed ? 0 : u.cost[l];
      const c = el('div', 'ucard'), ic = el('div', 'ic', u.icon), h = el('h4', '', u.name), p = el('p', '', l ? (maxed ? 'Maxed: ' : 'Now: ') + u.desc(l) : u.step);
      if (l && !maxed) p.append(el('span', 'unext', ' Next level: ' + u.desc(l + 1)));
      const row = el('div', 'row'), pips = el('div', 'pips');
      for (let k = 0; k < u.max; k++) pips.append(el('i', k < l ? 'on' : ''));
      const b = el('button', 'buy', maxed ? 'Fully funded' : 'Fund · ' + fmtInt(cost)); if (!maxed) b.prepend(icon('cite'));
      b.disabled = maxed || S.cites < cost;
      b.addEventListener('click', () => this.buy(u));
      row.append(pips, b); c.append(ic, h, p, row); w.append(c);
    }
    $('b-refund').textContent = 'Refund everything';
  },
  buy(u) {
    const S = Save.d, l = S.upg[u.id] || 0; if (l >= u.max) return;
    const cost = u.cost[l]; if (S.cites < cost) return;
    S.cites -= cost; S.upg[u.id] = l + 1; Save.write();
    Audio2.init(); Audio2.sfx('power');
    if (l + 1 >= u.max) Ach.unlock('maxed', true);
    this.renderGrants(); UI.refreshTitle();
  },
  refund() { UI.twice($('b-refund'), 'Click again to refund', () => this.refundNow()); },
  refundNow() {
    const S = Save.d; let back = 0;
    for (const u of UPGRADES) { const l = S.upg[u.id] || 0; for (let k = 0; k < l; k++) back += u.cost[k]; }
    S.cites += back; S.upg = {}; Save.write();
    UI.toast('Refunded ' + fmtInt(back) + ' citations.'); this.renderGrants(); UI.refreshTitle();
  },
  // ----- lab notebook -----
  notebook(from) { LabNotes.open(from); },
  // ----- settings -----
  settings(from) { this.open('scr-settings', from); this.renderSettings(); $('b-set-back').focus(); if (document.fonts) document.fonts.ready.then(() => this.snapPage()); },
  applySetting(k) {
    saveSettings();
    if (['vol', 'musicVol', 'sfxVol', 'sound', 'music', 'voice'].includes(k)) { Audio2.init(); Audio2.applySettings(); }
    if (k === 'theme') Theme.again();
    if (k === 'lefty') { document.body.classList.toggle('lefty', !!Settings.lefty); TouchLayout.apply(); }
    if (k === 'btnLabels') TouchLayout.apply();
    if (k === 'hudScale') applyTextSize();
    if (k === 'textSize') { applyTextSize(); UI.fitScreens(); this.snapPage(); }
    if (k === 'cb') { applyLook(); Guide.drawn = false; }
    if (k === 'bulletOutline') spriteCache.clear();
    if (k === 'voiceName') Audio2.voice = null;
    if (k === 'focusMode' || k === 'sprintMode') Input.focusOn = Input.sprintOn = false;
    UI.syncSettings();
  },
  renderSettings() {
    const box = $('set-body'); box.innerHTML = '';
    let rn = 0;
    const row = (label, help, ctrl, extra, now) => { const r = el('div', ctrl.className === 'tog' && !extra ? 'srow sw' : 'srow'), l = el('div', 'lab', label); l.dataset.n = ++rn; if (help) l.append(el('small', '', help)); if (now) { now.id = 'set-now-' + rn; ctrl.setAttribute('aria-describedby', now.id); l.append(now); } const c = el('div', 'player'); c.append(ctrl); if (extra) c.append(extra); r.append(l, c); box.append(r); };
    // each control calls say(value) when it is drawn and whenever it changes
    const make = {
      tog: (k, label, o, say) => { const b = el('button', 'tog'); b.setAttribute('role', 'switch'); b.setAttribute('aria-label', label); const sync = () => { b.setAttribute('aria-checked', String(!!Settings[k])); say(!!Settings[k]); }; sync(); b.addEventListener('click', () => { Settings[k] = !Settings[k]; sync(); this.applySetting(k); }); return b; },
      range: (k, label, o) => {
        const lo = o.min ?? 0, hi = o.max ?? 1, w = el('div', 'rng'), i = el('input'), n = el('output'), pc = () => Math.round((Settings[k] ?? 1) * 100) + '%', sync = () => { n.textContent = pc(); i.setAttribute('aria-valuetext', pc()); };
        Object.assign(i, { type: 'range', min: 0, max: 100, value: Math.round(((Settings[k] ?? 1) - lo) / (hi - lo) * 100) }); i.setAttribute('aria-label', label); sync();
        i.addEventListener('input', () => { Settings[k] = lo + (hi - lo) * i.value / 100; sync(); this.applySetting(k); }); w.append(i, n); return w;
      },
      seg: (k, label, o, say) => { const s = el('div', 'seg'); s.setAttribute('role', 'group'); s.setAttribute('aria-label', label); const cur = o.get ? o.get() : Settings[k]; for (const [v, t] of o.opts) { const b = el('button', '', t); b.setAttribute('aria-pressed', String(v === cur)); b.addEventListener('click', () => { if (o.set) o.set(v); else { Settings[k] = v; this.applySetting(k); } say(v); for (const x of s.children) x.setAttribute('aria-pressed', String(x === b)); }); s.append(b); } say(cur); return s; },
      btn: (k, label, o) => { const b = el('button', 'btn', o.text); b.setAttribute('aria-label', label); b.addEventListener('click', o.fn); return b; },
      select: (k, label, o, say) => { const sel = el('select'), opts = o.opts(); sel.setAttribute('aria-label', label); for (const [v, t] of opts) { const op = el('option', '', t); op.value = v; op.selected = v === (Settings[k] ?? opts[0][0]); sel.append(op); } sel.addEventListener('change', () => { Settings[k] = sel.value; this.applySetting(k); say(sel.value); }); say(sel.value); return sel; },
    };
    // one tab per kind of setting, so it is never one long scroll
    const tabs = $('set-tabs'), names = [...SETTINGS_UI.map(t => t[0]), 'Save'];
    if (!names.includes(this.setTab)) this.setTab = names[0];
    tabs.innerHTML = '';
    names.forEach((n, i) => {
      const t = el('button', 'tab'); t.setAttribute('role', 'tab'); t.setAttribute('aria-selected', String(n === this.setTab));
      t.style.setProperty('--tc', (SET_PAGE[n] || [])[0] || '#4cf2ff'); t.append(el('span', 'tno', '6.' + (i + 1)), n);
      t.addEventListener('click', () => { if (n === this.setTab) return; this.setTab = n; this.renderSettings(); box.scrollTop = 0; const on = tabs.querySelector('[aria-selected="true"]'); if (on) { on.focus(); on.scrollIntoView({ block: 'nearest', inline: 'nearest' }); } });
      tabs.append(t);
    });
    // the page: its number and title, and a note in the margin
    const pg = SET_PAGE[this.setTab] || [], idx = names.indexOf(this.setTab) + 1;
    box.style.setProperty('--tc', pg[0] || '#4cf2ff');
    const h = el('div', 'pg-h'); h.append(el('span', 'pg-no', '§6.' + idx), el('h3', 'pg-t', this.setTab === 'Save' ? 'Your data' : this.setTab)); box.append(h);
    if (pg[1]) box.append(el('p', 'pg-note', pg[1]));
    tabs.onkeydown = e => { if (e.key !== 'ArrowRight' && e.key !== 'ArrowLeft') return; const i = names.indexOf(this.setTab), j = (i + (e.key === 'ArrowRight' ? 1 : names.length - 1)) % names.length; tabs.children[j].click(); e.preventDefault(); };
    box.setAttribute('aria-label', this.setTab);
    const cur = SETTINGS_UI.find(t => t[0] === this.setTab);
    requestAnimationFrame(() => this.snapPage());
    if (!this.snapObs && window.ResizeObserver) { this.snapObs = new ResizeObserver(() => this.snapPage()); this.snapObs.observe(box); }
    if (cur) {
      for (const it of typeof cur[1] === 'function' ? cur[1]() : cur[1]) {
        if (typeof it === 'string') { box.append(el('h3', 'set-h', it)); continue; }
        if (typeof it === 'function') { it(box); continue; }
        const [type, k, label, help, o = {}] = it, opts = o.says ? [[true, '', o.says[0]], [false, '', o.says[1]]] : typeof o.opts === 'function' ? o.opts() : o.opts || [], now = this.nowLine(opts);
        row(label, help, make[type](k, label, o, now.say), o.extra && o.extra(), now.line);
      }
      return;
    }
    box.append(el('p', '', 'Progress is saved in this browser automatically. To carry it to another device or browser, copy an export code and paste it into Import there.'));
    if (STORE.ok === false) box.append(el('p', 'warnline', 'This browser is blocking storage, so progress will be lost when the page closes. Export your save to keep it.'));
    const area = el('textarea', 'code'); area.hidden = true; area.setAttribute('aria-label', 'Save code'); area.spellcheck = false;
    const btns = el('div', 'btnrow');
    const mk = (t, fn) => { const b = el('button', 'btn', t); b.addEventListener('click', () => fn(b)); btns.append(b); return b; };
    mk('Export save', () => {
      area.hidden = false; area.value = Save.exportCode(); area.focus(); area.select();
      try { navigator.clipboard.writeText(area.value).then(() => UI.toast('Save code copied.'), () => UI.toast('Select the code and copy it.')); } catch (e) { UI.toast('Select the code and copy it.'); }
    });
    mk('Import save', b => {
      if (area.hidden || b.dataset.ready !== '1') { area.hidden = false; area.value = ''; area.placeholder = 'Paste a save code here, then press Import save again.'; area.focus(); b.dataset.ready = '1'; return; }
      const r = Save.importCode(area.value); if (r.ok) Save.settled();
      if (r.ok) { UI.toast('Save loaded. Your old save is kept: Undo import brings it back.'); b.dataset.ready = ''; area.hidden = true; UI.refreshTitle(); this.renderSettings(); }
      else UI.toast(r.why || 'That code did not work.');
    });
    if (Save.hasBackup()) mk('Undo import', () => { if (Save.undoImport()) { UI.toast('Your previous save is back.'); UI.refreshTitle(); this.renderSettings(); } else UI.toast('There is no earlier save to go back to.'); });
    mk('Erase all progress', b => {
      UI.twice(b, 'Click again to erase everything', () => { Save.reset(); UI.toast('All progress erased.'); UI.refreshTitle(); this.renderSettings(); });
    });
    box.append(btns, area);
  },
  // the line under a setting that says what the current choice does. The sentences for all its choices lie on top of each other
  // and one shows, so the row is as tall as the longest and nothing moves when you pick another
  nowLine(opts) {
    const line = el('small', 'now'), of = new Map(), spans = new Map();
    for (const [v, , does] of opts) if (does) { if (!spans.has(does)) { const n = el('span', '', does); spans.set(does, n); line.append(n); } of.set(v, spans.get(does)); }
    return { line: of.size ? line : null, say: v => { const on = of.get(v); for (const n of spans.values()) n.classList.toggle('on', n === on); } };
  },
  // the settings page is ruled every 28px: each block is rounded up to whole lines, so every row starts on a line
  snapPage() {
    const box = $('set-body'), LH = 28; if (!box || $('scr-settings').hidden) return;
    const kids = [...box.children];
    for (const n of kids) n.style.minHeight = '';
    for (const n of kids) { const h = n.getBoundingClientRect().height; if (h > 0) n.style.minHeight = Math.max(1, Math.ceil((h - 0.5) / LH)) * LH + 'px'; }
  },
  // ----- music player -----
  musicPlayer(box) {
    const songs = Audio2.tracks(), files = Audio2.custom.map(t => ({ id: 'file:' + t.id, group: 'Your own', name: t.name, about: 'Your own file, again and again.' }));
    const menu = (label, key, first, about) => {
      const wrap = el('div', 'srow'), lab = el('div', 'lab', label), ctl = el('div', 'player'), sel = el('select'), groups = {}; sel.setAttribute('aria-label', label);
      const now = this.nowLine([...first.map(([v, , says]) => [v, '', says]), ...[...songs, ...files].filter(t => !t.locked).map(t => [t.id, '', about(t)])]);
      const add = (to, v, t, off) => { const o = el('option', '', t); o.value = v; o.disabled = !!off; to.append(o); };
      for (const [v, t] of first) add(sel, v, t);
      for (const t of [...songs, ...files]) {
        let to = sel; if (t.group) { to = groups[t.group]; if (!to) { to = groups[t.group] = el('optgroup'); to.label = t.group; sel.append(to); } }
        add(to, t.id, t.locked ? 'Locked: ' + t.why : t.of ? `${t.name} (${t.of})` : t.name, t.locked);
      }
      sel.value = Settings[key]; if (sel.selectedIndex < 0 || sel.selectedOptions[0].disabled) sel.value = first.length ? first[0][0] : 'menu';
      now.say(sel.value); lab.append(now.line);
      sel.addEventListener('change', () => { Settings[key] = sel.value; now.say(sel.value); saveSettings(); Audio2.init(); Audio2.music(Audio2.mode, Audio2.wave, key === 'musicPick' && sel.value === 'shuffle'); });
      ctl.append(sel); wrap.append(lab, ctl); box.append(wrap); return ctl;
    };
    menu('Title song', 'titleSong', [], t => t.about);
    const ctl = menu('Songs in a run', 'musicPick', [['auto', 'Let the game choose', 'Each chapter plays its own song, and each boss its own theme.'], ['shuffle', 'Shuffle everything unlocked', 'Plays everything you have unlocked, in a random order.']], t => t.group === 'Your own' ? 'Every run plays only your own file.' : 'Every run plays only this song. Beat a boss to unlock its theme.');
    const file = el('input'); Object.assign(file, { type: 'file', accept: 'audio/*', multiple: true }); file.hidden = true;
    file.addEventListener('change', async () => { const n = await Audio2.addFiles(file.files); UI.toast(n ? `Added ${n} song${n === 1 ? '' : 's'}. They are saved in this browser.` : 'Those files could not be read.'); this.renderSettings(); });
    const load = el('button', 'icon-btn', 'Add your own…'); load.addEventListener('click', () => file.click());
    ctl.append(load, file);
    if (files.length) {
      const c = el('button', 'icon-btn', 'Remove your files');
      c.addEventListener('click', async () => {
        await Audio2.clearFiles(); if (Settings.musicPick.startsWith('file:')) Settings.musicPick = 'auto'; if (Settings.titleSong.startsWith('file:')) Settings.titleSong = 'menu';
        saveSettings(); Audio2.music(Audio2.mode, Audio2.wave); this.renderSettings();
      });
      ctl.append(c);
    }
  },
  // ----- controls: rebindable keys and the controller diagram -----
  keyRows(box) {
    const intro = el('p', '', 'Click a key to rebind it, then press the new key (Esc cancels). Each action can have two keys. The mouse always splits (left button) and folds (right button).');
    const grid = el('div', 'keys'), binds = Input.binds;
    for (const act of Object.keys(BINDS_DEFAULT)) {
      grid.append(el('span', '', ACTION_NAMES[act]));
      for (let k = 0; k < 2; k++) {
        const code = binds[act][k], b = el('button', 'kb', code ? keyName(code) : '—');
        b.addEventListener('click', () => this.rebind(b, act, k)); grid.append(b);
      }
    }
    const reset = el('button', 'icon-btn', 'Reset keys'); reset.addEventListener('click', () => { Settings.keys = null; saveSettings(); Input.setBinds(null); this.renderSettings(); });
    const r = el('div', 'btnrow one'); r.append(reset); box.append(intro, grid, r);
  },
  padRows(box) {
    const pad = el('canvas', 'pad'), st = el('p', 'pad-state');
    const pgrid = el('div', 'keys'), pintro = el('p', '', 'Click a button to change it, then press the new one on your controller. If another action was using it, the two swap.');
    for (const act of Object.keys(PAD_DEFAULT)) {
      pgrid.append(el('span', '', ACTION_NAMES[act]));
      for (let k = 0; k < 2; k++) { const i = Input.pads[act][k], b = el('button', 'kb', i === undefined ? '—' : PAD_NAMES[i]); b.addEventListener('click', () => this.rebindPad(b, act, k)); pgrid.append(b); }
    }
    const preset = el('button', 'icon-btn', 'Reset controller'); preset.addEventListener('click', () => { Settings.pad = null; saveSettings(); Input.setPad(null); this.renderSettings(); });
    const r = el('div', 'btnrow one'); r.append(preset); box.append(st, pintro, pgrid, r, pad);
    this.padDiagram(pad, st);
  },
  rebind(b, act, k) {
    b.classList.add('wait'); b.textContent = 'press a key';
    const h = e => {
      e.preventDefault(); e.stopPropagation(); window.removeEventListener('keydown', h, true);
      if (e.code !== 'Escape') {
        const keys = {}; for (const a in Input.binds) keys[a] = Input.binds[a].filter(c => c !== e.code); // a key does one thing
        keys[act][k] = e.code; keys[act] = keys[act].filter(Boolean).slice(0, 3);
        Settings.keys = keys; saveSettings(); Input.setBinds(keys);
      }
      this.renderSettings();
    };
    window.addEventListener('keydown', h, true);
  },
  rebindPad(b, act, k) {
    if (Input.padWait) { Input.padWait = null; this.renderSettings(); return; }
    b.classList.add('wait'); b.textContent = 'press a button';
    const stop = () => { window.removeEventListener('keydown', esc, true); Input.padWait = null; this.renderSettings(); };
    const esc = e => { if (e.code !== 'Escape') return; e.preventDefault(); e.stopPropagation(); stop(); };
    window.addEventListener('keydown', esc, true);
    Input.padWait = i => {
      const P = {}; for (const a in Input.pads) P[a] = Input.pads[a].slice();
      const old = P[act][k], from = Object.keys(P).find(a => P[a].includes(i));
      if (from && from !== act) { const j = P[from].indexOf(i); if (old !== undefined) P[from][j] = old; else if (P[from].length > 1) P[from].splice(j, 1); else { UI.toast('That is the only button for ' + ACTION_NAMES[from] + '. Give it another one first.'); stop(); return; } }
      else if (from === act && P[act].indexOf(i) !== k) { P[act].splice(P[act].indexOf(i), 1); if (old !== undefined) P[act].push(old); }
      if (!P[act].includes(i)) { if (old === undefined) P[act].push(i); else P[act][k] = i; }
      Settings.pad = P; saveSettings(); Input.setPad(P); stop();
    };
  },
  padDiagram(cv, st) {
    const W2 = 660, H2 = 250, d = Math.min(2, devicePixelRatio || 1); cv.width = W2 * d; cv.height = H2 * d;
    const c = cv.getContext('2d'); c.scale(d, d);
    const draw = () => {
      if (!cv.isConnected) return;
      const pad = (navigator.getGamepads ? [...navigator.getGamepads()] : []).find(p => p && p.connected);
      st.innerHTML = ''; st.append(pad ? el('b', '', '● Controller detected: ') : document.createTextNode('No controller detected. Plug one in and press a button.'), document.createTextNode(pad ? pad.id.replace(/\(.*?\)/g, '').trim().slice(0, 48) : ''));
      c.clearRect(0, 0, W2, H2); c.save(); c.translate(70, 0);
      c.fillStyle = '#1e1838'; c.strokeStyle = '#5f5890'; c.lineWidth = 2;
      c.beginPath(); c.moveTo(120, 70); c.bezierCurveTo(60, 70, 30, 200, 70, 230); c.bezierCurveTo(110, 250, 150, 190, 200, 180); c.lineTo(320, 180); c.bezierCurveTo(370, 190, 410, 250, 450, 230); c.bezierCurveTo(490, 200, 460, 70, 400, 70); c.closePath(); c.fill(); c.stroke();
      const press = i => pad && pad.buttons[i] && pad.buttons[i].pressed;
      for (const [x, y, label, i, up] of PAD_MAP) {
        const on = i >= 10 ? pad && (i === 10 ? Math.hypot(pad.axes[0], pad.axes[1]) : Math.hypot(pad.axes[2] || 0, pad.axes[3] || 0)) > 0.3 : press(i) || (i === 4 && press(6)) || (i === 5 && press(7));
        c.fillStyle = on ? '#4cf2ff' : '#2b2448'; c.beginPath(); c.arc(x, y, i >= 10 ? 16 : 11, 0, TAU); c.fill(); c.strokeStyle = '#9a93c4'; c.stroke();
        c.fillStyle = '#ece7ff'; c.font = '11px Qmono, monospace'; c.textAlign = up ? 'center' : x > 260 ? 'left' : 'right';
        c.fillText(typeof label === 'function' ? label() : label, x + (up ? 0 : x > 260 ? 22 : -22), y + (up === 'up' ? -18 : up ? 26 : 4));
      }
      c.restore(); requestAnimationFrame(draw);
    };
    draw();
  },
  // ----- cabinet: medals buy cat designs, bullet trails, colour palettes and mouse cursors -----
  cabinet(from) { if (this.cabTab === 'earn') this.cabTab = this.cabWas; this.open('scr-cabinet', from); this.renderCabinet(); $('b-cab-back').focus(); },
  cabTab: 'skin',
  renderCabinet() {
    const S = Save.d, C = S.cos, box = $('cab-body'), tabs = $('cab-tabs'); $('medal-bal').textContent = String(S.medals);
    const items = (g, T, pick = () => true) => Object.entries(T).filter(([, v]) => pick(v)).map(([k, v]) => ({ g, k, ...v, cost: v.cost || 0, have: v.boss ? Save.bossCat(v.boss) : !v.cost || C.own[g + ':' + k] }));
    const byCost = (a, b) => a.cost - b.cost, cat = (c, k) => c.drawImage(catSprite(0, 0, k), 4, 4, 184, 184);
    const TABS = [
      { id: 'skin', name: 'Cats', col: '#4cf2ff', list: [...items('skin', CAT_SKINS, v => !v.boss).sort(byCost), ...items('skin', CAT_SKINS, v => v.boss).sort((a, b) => BOSS_ORDER.indexOf(a.boss) - BOSS_ORDER.indexOf(b.boss))], draw: cat }, // the boss cats come last, below a line
      { id: 'trail', name: 'Trails', col: '#ffcf4a', list: items('trail', TRAILS).sort(byCost), draw(c, k) { // the real shots, three of them, enlarged
        c.scale(2.7, 2.7); const mid = 35.5 + TRAILS[k].len / 2; [[mid - 3, 13, 0], [mid + 4, 35.5, 8], [mid - 1, 58, 16]].forEach(([x, y, col], i) => (TRAILS[k].sprite ? drawTrail : trailPath)(c, TRAILS[k], col, 1, f => f(x, y, 1, 0, 59, 0.31 + i * 0.07, i)));
      } },
      { id: 'pal', name: 'Palettes', col: '#7dff8a', note: Settings.cb && Settings.cb !== 'off' ? 'A colour-blind mode is on, so palettes are paused until you switch it off in Settings.' : 'A palette colours your cats and shots, superposition effects, the background, the HUD and power-ups. Enemies, warnings, the coherence bar and its snowflakes never change.', list: ['', ...Object.keys(PAL_GROUPS)].flatMap(g => items('pal', PALETTES, v => (v.group || '') === g).sort(byCost)), draw(c, k) { palIcon(c, PALETTES[k]); } },
      { id: 'cursor', name: 'Cursors', col: '#ff7fd0', note: 'For playing with a mouse. Point at a card to try its cursor, and at the picture to see it over a button. The colours come from your palette.', list: items('cursor', CURSORS).sort(byCost), draw: cursorCard }
    ];
    const earn = this.cabTab === 'earn', now = earn ? { name: 'How to earn medals', list: [] } : TABS.find(t => t.id === this.cabTab) || TABS[0], go = (t, focus) => { this.cabTab = t.id; this.renderCabinet(); box.scrollTop = 0; if (focus) { const on = $('cab-tabs').querySelector('[aria-selected="true"]'); on.focus(); on.scrollIntoView({ block: 'nearest', inline: 'nearest' }); } };
    tabs.innerHTML = '';
    for (const t of TABS) {
      const b = el('button', 'tab', t.name); b.setAttribute('role', 'tab'); b.setAttribute('aria-selected', String(t === now)); b.setAttribute('aria-controls', 'cab-body'); b.style.setProperty('--tc', t.col);
      const n = el('span', 'tc', t.list.filter(i => i.have).length + '/' + t.list.length); n.title = 'Owned'; b.append(n);
      b.addEventListener('click', () => { if (t !== now) go(t, true); }); tabs.append(b);
    }
    tabs.onkeydown = e => { const d = e.key === 'ArrowRight' ? 1 : e.key === 'ArrowLeft' ? -1 : 0; if (d) { go(TABS[(TABS.indexOf(now) + d + TABS.length) % TABS.length], true); e.preventDefault(); } };
    // the open tab's cards
    box.innerHTML = ''; box.setAttribute('aria-label', now.name); if (now.note) box.append(el('p', 'cab-note', now.note));
    $('b-cab-earn').setAttribute('aria-pressed', String(earn)); if (earn) { box.append(this.earnTable(), el('p', 'cab-note', 'Each pays the first time on each difficulty. Gold is what you have earned. Publications pay 1 to 4 (the lab notes list them), and a new best score pays 1.')); return; }
    let w = el('div', 'cosm'), title = ''; box.append(w); const moving = []; // the cats move on their cards too
    now.list.forEach((it, i) => {
      const head = it.boss ? ['Boss cats', `Beat a boss on ${DIFFS[BOSS_CAT_DIFF].name} or harder and its cat is yours. No medals needed.`] : PAL_GROUPS[it.group];
      if (head && head[0] !== title) { title = head[0]; const h = el('div', 'cab-line'); h.append(el('h3', '', title), el('p', '', head[1])); w = el('div', 'cosm'); box.append(h, w); }
      const b = el('button', 'cos' + (it.have ? '' : ' locked')), cv = el('canvas'), used = C[it.g] === it.k;
      if (it.desc) b.title = it.desc; const c2 = cv.getContext('2d'), cat = it.g === 'skin'; cv.width = cv.height = cat ? 240 : 192; if (it.g === 'cursor') { b.classList.add('cu'); cv.width = 264; cv.height = 132; wearCursor(b, it.k, cursorCols()); } if (cat) { c2.translate(24, 24); cv.className = 'mv'; moving.push([cv, it.k, i]); } now.draw(c2, it.k); c2.setTransform(1, 0, 0, 1, 0, 0); // a cat gets a margin, for what swings out
      b.setAttribute('aria-pressed', String(used));
      const sm = el('small', '', it.have ? (used ? 'In use' : 'Owned') : it.boss ? 'Beat on ' + DIFFS[BOSS_CAT_DIFF].name : it.cost + ' medal' + (it.cost === 1 ? '' : 's')); if (!it.have && !it.boss) sm.prepend(icon('medal'));
      b.append(cv, el('span', '', it.name), sm);
      b.addEventListener('click', () => {
        if (!it.have) {
          if (it.boss) { UI.toast(`Beat ${BOSS_DEFS[it.boss].name} on ${DIFFS[BOSS_CAT_DIFF].name} or harder to get its cat. It waits at the end of experiment ${ROMAN[BOSS_ORDER.indexOf(it.boss) + 1]}.`); return; }
          if (S.medals < it.cost) { UI.toast(`You need ${it.cost - S.medals} more medal${it.cost - S.medals === 1 ? '' : 's'}. “How to earn more”, above, shows what pays.`); return; }
          S.medals -= it.cost; C.own[it.g + ':' + it.k] = true; Audio2.sfx('medal');
        }
        C[it.g] = it.k; Save.write(); applyLook(); this.renderCabinet(); UI.refreshTitle();
        const again = box.querySelectorAll('.cos')[i]; if (again) again.focus({ preventScroll: true }); // the cards were drawn again: stay on this one
      });
      w.append(b);
    });
    if (moving.length && !CALM) this.moveCards(moving, box);
  },
  // what pays medals, on every difficulty. The numbers come from Medals, so this page can't be wrong about them
  earnTable() {
    const boss = what => id => BOSS_ORDER.map(b => what + ':' + b + ':' + id), one = what => id => [what + ':' + id], K = Object.keys(Save.d.medalKeys);
    const many = what => id => { const got = K.filter(k => k.startsWith(what + ':' + id + ':')); return got.length ? got : [what + ':' + id + ':1']; };
    const rows = [['Each boss beaten', boss('boss')], ['Boss untouched', boss('flawless')], ['Campaign finished', one('clear')], ['Boss rush, all 10', one('rush')], ['10 Endless waves', many('endless')], ['Research cycle', many('cycle')], ['Research published', one('programme')]];
    const t = el('table', 'ctable earn'), h = el('tr'), body = el('tbody'), head = el('thead'); h.append(el('th', '', 'Medals for'));
    DIFF_IDS.forEach((id, i) => { const th = el('th'); th.append(el('span', 'full', DIFFS[id].name.replace(' Committee', '')), el('span', 'short', ['High', 'Under', 'Grad', 'Post', 'Rev 2', 'Nobel'][i])); h.append(th); });
    for (const [name, keys] of rows) {
      const tr = el('tr'); tr.append(el('td', '', name));
      for (const id of DIFF_IDS) { const ks = keys(id), n = Medals.worth(ks[0]), got = ks.filter(k => Medals.paid(k)).length, td = el('td', got ? 'got' : n ? '' : 'no', n ? String(n) : '–'); if (got) { if (got > 1) td.append(el('small', '', '×' + got)); td.setAttribute('aria-label', n + ', earned ' + (got > 1 ? got + ' times' : 'once')); } tr.append(td); }
      body.append(tr);
    }
    head.append(h); t.append(head, body); return t;
  },
  // redraws the cats that can be seen, thirty times a second, until their cards are gone. They smile under the mouse, and an eye follows it
  moveCards(cards, box) {
    let last = 0; const M = { x: 0, y: 0, has: false }, scr = $('scr-cabinet'); // the game's own mouse only counts over the play field
    scr.onpointermove = scr.onpointerleave = e => { M.x = e.clientX; M.y = e.clientY; M.has = e.type === 'pointermove' && e.pointerType === 'mouse'; };
    const draw = now => {
      if (!cards[0][0].isConnected || scr.hidden) return;
      requestAnimationFrame(draw); if (now - last < 30) return; last = now;
      const B = box.getBoundingClientRect();
      for (const [cv, k, i] of cards) {
        const r = cv.getBoundingClientRect(); if (r.bottom < Math.max(0, B.top) || r.top > Math.min(innerHeight, B.bottom)) continue;
        const c = cv.getContext('2d'), dx = M.x - (r.left + r.width / 2), dy = M.y - (r.top + r.height / 2), on = M.has && !CAT_SKINS[k].live && cv.parentNode.matches(':hover'), d = Math.hypot(dx, dy) || 1, f = Math.min(1, d / 60) / d;
        c.clearRect(0, 0, 240, 240); drawCat(c, 0, on ? 3 : 0, 120, 123.68, 184, now / 1000, i, M.has ? [dx * f, dy * f] : null, k);
      }
    };
    requestAnimationFrame(draw);
  },
  // ----- discoveries (and the paper that earned them) -----
  paper(p) {
    const box = $('choice-paper'); box.innerHTML = ''; box.hidden = !p;
    if (p) box.append(el('small', '', p.journal + ' · ' + BOSS_DEFS[p.boss].name), el('p', '', p.text));
    if (p && p.res) {
      const r = p.res, N = NOTES['boss:' + p.boss];
      box.append(el('h5', 'res-h', 'Results · Experiment ' + ROMAN[r.ch] + ': ' + CHAPTERS[r.ch - 1].title));
      box.append(el('p', 'res', [fmtTime(r.time) + ' in the box', r.surv + ' of ' + r.meas + ' measurements survived', r.lost + ' cat' + (r.lost === 1 ? '' : 's') + ' lost', r.win !== undefined ? Math.round(r.win * 100) + '% of the boss damage in its weak window' : '', 'odds of this timeline ' + fmtOddsLog(r.log)].filter(Boolean).join(' · ')));
      if (N) box.append(el('p', 'res concl-line', 'Conclusion, written up in your lab notes: ' + N.concl));
    }
  },
  choice(title, sub, done, paper) {
    const opts = Mods.offer();
    if (!opts.length) { if (done) done(); return; }
    const again = k => () => (k ? this.choice(PERK.publish.name, k > 1 ? 'Two more discoveries. This is the first.' : 'And the second.', again(k - 1)) : done && done());
    this.choiceOpts = opts.map(id => () => { Mods.take(id); if (PERK[id].more) this.choiceDone = again(PERK[id].more); return PERK[id].name; }); this.choiceDone = done;
    Game.state = 'choice'; Input.capture = false;
    $('choice-title').textContent = title; $('choice-sub').textContent = sub; this.paper(paper);
    this.cards(opts.map(id => { const p = PERK[id], n = Mods.perks[id] || 0; return [p.icon, n ? 'Level ' + (n + 1) + ' of ' + p.max : p.price ? 'Has a price' : p.once ? 'Single use' : p.school ? SCHOOLS[p.school].name + ' only' : 'New', p.name, p.desc, p.price && 'Price: ' + p.price + (id === 'publish' ? ' You have ' + Game.lives + '.' : '')]; }));
  },
  // the interpretation: once per run, after the first boss (or at the start when skipping chapters)
  school(done, paper) {
    const ids = Object.keys(SCHOOLS); this.choiceDone = done;
    this.choiceOpts = ids.map(id => () => { Mods.choose(id); if (Mods.school === 'mw' && Player.nq > Player.maxQ()) Player.measureFull('Many-Worlds'); return SCHOOLS[id].name; });
    Game.state = 'choice'; Input.capture = false;
    $('choice-title').textContent = 'Choose an interpretation';
    this.paper(onPhone() ? null : paper); // a phone has room for five cards or the paper, and the discoveries come next with the same paper
    $('choice-sub').textContent = 'How you read quantum mechanics shapes the rest of this run: a signature ability, a cost, and discoveries only your school is offered.';
    this.cards(ids.map(id => { const S = SCHOOLS[id]; return [S.icon, 'Interpretation', S.name, S.sig, 'Cost: ' + S.cost, S.motto]; }));
  },
  // the specialisation: three of them to choose from, before the map of a Research programme opens
  spec(done) {
    const ids = shuffle(Object.keys(SPECS)).slice(0, 3); this.choiceDone = done;
    this.choiceOpts = ids.map(id => () => { Mods.specialise(id); return SPECS[id].name; });
    Game.state = 'choice'; Input.capture = false; this.paper(null);
    $('choice-title').textContent = 'Choose a specialisation'; $('choice-sub').textContent = 'What kind of physicist are you? One thing gets better, one gets worse, for the whole programme.';
    this.cards(ids.map(id => { const S = SPECS[id]; return [S.icon, 'Specialisation', S.name, S.good, 'Downside: ' + S.bad, S.motto]; }));
  },
  cards(list) {
    const w = $('perks'); w.innerHTML = '';
    list.forEach(([ic, tag, name, desc, cost, motto], k) => { const b = el('button', 'pcard'); b.append(el('div', 'ic', ic), el('small', '', tag), el('h4', '', name)); if (motto) b.append(el('em', 'motto', '“' + motto + '”')); b.append(el('p', '', desc)); if (cost) b.append(el('p', 'cost', cost)); b.append(el('span', 'k', String(k + 1))); b.addEventListener('click', () => this.pickIndex(k)); w.append(b); });
    $('scr-choice').classList.toggle('many', list.length > 4); // an upright phone then leaves out what it can, so the cards stay readable
    $('scr-choice').hidden = false; // shown first, so the grid is measured at its real width
    balanceGrid(w, 190, true);
    $('choice-note').textContent = 'Press ' + list.map((_, k) => k + 1).join(', ').replace(/, (\d)$/, ' or $1') + ', or click a card.';
    setTimeout(() => { if (!$('scr-choice').hidden && w.firstChild) w.firstChild.focus({ preventScroll: true }); }, 60);
    Audio2.sfx('choose');
  },
  pickIndex(k) {
    if ($('scr-choice').hidden) return;
    const f = this.choiceOpts[k]; if (!f) return;
    const name = f();
    $('scr-choice').hidden = true;
    if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
    Game.state = 'playing'; Input.capture = true; clearEdges();
    Feed.add(name, 'gold', 'chosen');
    Audio2.sfx('power');
    const d = this.choiceDone; this.choiceDone = null; if (d) d();
    UI.nextToast();
  },
};
