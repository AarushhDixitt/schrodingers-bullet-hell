// ---------- the References page: the papers behind the game, by topic, one page at a time, and the credits ----------
// Every entry was checked against its Crossref record (Carrington against ADS; the page with the priced discoveries against library and publisher records). [authors, title, journal, volume, 'page (year)', link, in the game]
// The last page is about the later bosses, so it says nothing about where they turn up.
const DOI = 'https://doi.org/';
const REFS = [
  ['The cat and the measurement', [
    ['M. Born', 'Zur Quantenmechanik der Stoßvorgänge', 'Z. Phys.', 37, '863 (1926)', DOI + '10.1007/BF01397477', 'the odds when you are hit'],
    ['W. Heisenberg', 'Über den anschaulichen Inhalt der quantentheoretischen Kinematik und Mechanik', 'Z. Phys.', 43, '172 (1927)', DOI + '10.1007/BF01397280', 'the uncertainty law'],
    ['E. Schrödinger', 'Die gegenwärtige Situation in der Quantenmechanik', 'Naturwissenschaften', 23, '807 (1935)', DOI + '10.1007/BF01491891', 'the cat'],
    ['D. Bohm', 'A suggested interpretation of the quantum theory in terms of “hidden” variables. I', 'Phys. Rev.', 85, '166 (1952)', DOI + '10.1103/PhysRev.85.166', 'the Pilot-Wave interpretation'],
    ['H. Everett III', '“Relative state” formulation of quantum mechanics', 'Rev. Mod. Phys.', 29, '454 (1957)', DOI + '10.1103/RevModPhys.29.454', 'splitting'],
    ['H. D. Zeh', 'On the interpretation of measurement in quantum theory', 'Found. Phys.', 1, '69 (1970)', DOI + '10.1007/BF00708656', 'why coherence runs out'],
    ['B. Misra and E. C. G. Sudarshan', 'The Zeno’s paradox in quantum theory', 'J. Math. Phys.', 18, '756 (1977)', DOI + '10.1063/1.523304', 'enemies that stop when you look'],
    ['C. A. Fuchs, N. D. Mermin and R. Schack', 'An introduction to QBism with an application to the locality of quantum mechanics', 'Am. J. Phys.', 82, '749 (2014)', DOI + '10.1119/1.4874855', 'the QBism interpretation'],
  ]],
  ['Entanglement and qubits', [
    ['A. Einstein, B. Podolsky and N. Rosen', 'Can quantum-mechanical description of physical reality be considered complete?', 'Phys. Rev.', 47, '777 (1935)', DOI + '10.1103/PhysRev.47.777', 'entangled pairs'],
    ['E. L. Hahn', 'Spin echoes', 'Phys. Rev.', 80, '580 (1950)', DOI + '10.1103/PhysRev.80.580', 'the spin-echo fold'],
    ['J. S. Bell', 'On the Einstein Podolsky Rosen paradox', 'Physics', 1, '195 (1964)', DOI + '10.1103/PhysicsPhysiqueFizika.1.195', 'nonlocality'],
    ['A. Aspect, P. Grangier and G. Roger', 'Experimental realization of Einstein-Podolsky-Rosen-Bohm Gedankenexperiment: a new violation of Bell’s inequalities', 'Phys. Rev. Lett.', 49, '91 (1982)', DOI + '10.1103/PhysRevLett.49.91', 'nonlocality, again'],
    ['W. K. Wootters and W. H. Zurek', 'A single quantum cannot be cloned', 'Nature', 299, '802 (1982)', DOI + '10.1038/299802a0', 'the illegal clone'],
    ['C. H. Bennett and S. J. Wiesner', 'Communication via one- and two-particle operators on Einstein-Podolsky-Rosen states', 'Phys. Rev. Lett.', 69, '2881 (1992)', DOI + '10.1103/PhysRevLett.69.2881', 'superdense coding'],
    ['C. H. Bennett *et al.*', 'Teleporting an unknown quantum state via dual classical and Einstein-Podolsky-Rosen channels', 'Phys. Rev. Lett.', 70, '1895 (1993)', DOI + '10.1103/PhysRevLett.70.1895', 'quantum teleportation'],
    ['J. Yin *et al.*', 'Satellite-based entanglement distribution over 1200 kilometers', 'Science', 356, '1140 (2017)', DOI + '10.1126/science.aan3211', 'anchors, however far away'],
  ]],
  ['Particles', [
    ['J. J. Thomson', 'Cathode rays', 'Phil. Mag.', 44, '293 (1897)', DOI + '10.1080/14786449708621070', 'electrons'],
    ['W. Gerlach and O. Stern', 'Der experimentelle Nachweis der Richtungsquantelung im Magnetfeld', 'Z. Phys.', 9, '349 (1922)', DOI + '10.1007/BF01326983', 'spin-½ turrets'],
    ['J. Chadwick', 'Possible existence of a neutron', 'Nature', 129, '312 (1932)', DOI + '10.1038/129312a0', 'neutrons'],
    ['C. D. Anderson', 'The positive electron', 'Phys. Rev.', 43, '491 (1933)', DOI + '10.1103/PhysRev.43.491', 'positrons'],
    ['B. Rossi and D. B. Hall', 'Variation of the rate of decay of mesotrons with momentum', 'Phys. Rev.', 59, '223 (1941)', DOI + '10.1103/PhysRev.59.223', 'muons'],
    ['P. W. Shor', 'Scheme for reducing decoherence in quantum computer memory', 'Phys. Rev. A', 52, 'R2493 (1995)', DOI + '10.1103/PhysRevA.52.R2493', 'logical qubits'],
    ['M. Gell-Mann', 'A schematic model of baryons and mesons', 'Phys. Lett.', 8, '214 (1964)', DOI + '10.1016/S0031-9163(64)92001-3', 'quarks'],
    ['P. W. Higgs', 'Broken symmetries and the masses of gauge bosons', 'Phys. Rev. Lett.', 13, '508 (1964)', DOI + '10.1103/PhysRevLett.13.508', 'Higgs bosons'],
    ['Y. Fukuda *et al.* (Super-Kamiokande Collaboration)', 'Evidence for oscillation of atmospheric neutrinos', 'Phys. Rev. Lett.', 81, '1562 (1998)', DOI + '10.1103/PhysRevLett.81.1562', 'neutrinos'],
  ]],
  ['Waves, atoms and empty space', [
    ['M. Planck', 'Ueber das Gesetz der Energieverteilung im Normalspectrum', 'Ann. Phys.', 309, '553 (1901)', DOI + '10.1002/andp.19013090310', 'ℏ = 1'],
    ['N. Bohr', 'On the constitution of atoms and molecules', 'Phil. Mag.', 26, '1 (1913)', DOI + '10.1080/14786441308634955', 'atoms'],
    ['W. Pauli', 'Über den Zusammenhang des Abschlusses der Elektronengruppen im Atom mit der Komplexstruktur der Spektren', 'Z. Phys.', 31, '765 (1925)', DOI + '10.1007/BF02980631', 'Pauli exclusion'],
    ['C. Davisson and L. H. Germer', 'Diffraction of electrons by a crystal of nickel', 'Phys. Rev.', 30, '705 (1927)', DOI + '10.1103/PhysRev.30.705', 'wave–particle duality'],
    ['G. Gamow', 'Zur Quantentheorie des Atomkernes', 'Z. Phys.', 51, '204 (1928)', DOI + '10.1007/BF01343196', 'tunnelling, and alpha particles'],
    ['W. E. Lamb and R. C. Retherford', 'Fine structure of the hydrogen atom by a microwave method', 'Phys. Rev.', 72, '241 (1947)', DOI + '10.1103/PhysRev.72.241', 'vacuum fluctuations'],
    ['J. Bardeen, L. N. Cooper and J. R. Schrieffer', 'Theory of superconductivity', 'Phys. Rev.', 108, '1175 (1957)', DOI + '10.1103/PhysRev.108.1175', 'Cooper pairs'],
    ['S. K. Lamoreaux', 'Demonstration of the Casimir force in the 0.6 to 6 μm range', 'Phys. Rev. Lett.', 78, '5 (1997)', DOI + '10.1103/PhysRevLett.78.5', 'the plates that close in'],
  ]],
  ['Space and time', [
    ['A. Einstein', 'Zur Elektrodynamik bewegter Körper', 'Ann. Phys.', 322, '891 (1905)', DOI + '10.1002/andp.19053221004', 'proper time, and the Doppler effect'],
    ['E. Hubble', 'A relation between distance and radial velocity among extra-galactic nebulae', 'Proc. Natl. Acad. Sci.', 15, '168 (1929)', DOI + '10.1073/pnas.15.3.168', 'cosmic expansion'],
    ['A. Einstein and N. Rosen', 'The particle problem in the general theory of relativity', 'Phys. Rev.', 48, '73 (1935)', DOI + '10.1103/PhysRev.48.73', 'wormholes'],
    ['K. Gödel', 'An example of a new type of cosmological solutions of Einstein’s field equations of gravitation', 'Rev. Mod. Phys.', 21, '447 (1949)', DOI + '10.1103/RevModPhys.21.447', 'the arena that turns'],
    ['G. Feinberg', 'Possibility of faster-than-light particles', 'Phys. Rev.', 159, '1089 (1967)', DOI + '10.1103/PhysRev.159.1089', 'tachyons'],
    ['M. S. Morris and K. S. Thorne', 'Wormholes in spacetime and their use for interstellar travel: a tool for teaching general relativity', 'Am. J. Phys.', 56, '395 (1988)', DOI + '10.1119/1.15620', 'wormholes you can cross'],
    ['L. V. Hau, S. E. Harris, Z. Dutton and C. H. Behroozi', 'Light speed reduction to 17 metres per second in an ultracold atomic gas', 'Nature', 397, '594 (1999)', DOI + '10.1038/17561', 'slow light'],
    ['J. Maldacena and L. Susskind', 'Cool horizons for entangled black holes', 'Fortschr. Phys.', 61, '781 (2013)', DOI + '10.1002/prop.201300020', 'wormholes, again'],
  ]],
  ['Stars and black holes', [
    ['R. C. Carrington', 'Description of a singular appearance seen in the Sun on September 1, 1859', 'Mon. Not. R. Astron. Soc.', 20, '13 (1859)', 'https://ui.adsabs.harvard.edu/abs/1859MNRAS..20...13C/abstract', 'solar flares'],
    ['M. Schmidt', '3C 273: a star-like object with large red-shift', 'Nature', 197, '1040 (1963)', DOI + '10.1038/1971040a0', 'quasars'],
    ['A. Hewish, S. J. Bell *et al.*', 'Observation of a rapidly pulsating radio source', 'Nature', 217, '709 (1968)', DOI + '10.1038/217709a0', 'neutron stars and magnetars'],
    ['V. C. Rubin and W. K. Ford Jr.', 'Rotation of the Andromeda nebula from a spectroscopic survey of emission regions', 'Astrophys. J.', 159, '379 (1970)', DOI + '10.1086/150317', 'dark matter'],
    ['S. W. Hawking', 'Black hole explosions?', 'Nature', 248, '30 (1974)', DOI + '10.1038/248030a0', 'black holes that shrink'],
    ['K. Hirata *et al.*', 'Observation of a neutrino burst from the supernova SN1987A', 'Phys. Rev. Lett.', 58, '1490 (1987)', DOI + '10.1103/PhysRevLett.58.1490', 'supernovae'],
    ['B. P. Abbott *et al.* (LIGO Scientific and Virgo Collaborations)', 'Observation of gravitational waves from a binary black hole merger', 'Phys. Rev. Lett.', 116, '061102 (2016)', DOI + '10.1103/PhysRevLett.116.061102', 'black hole mergers'],
    ['Event Horizon Telescope Collaboration', 'First M87 Event Horizon Telescope results. I. The shadow of the supermassive black hole', 'Astrophys. J. Lett.', 875, 'L1 (2019)', DOI + '10.3847/2041-8213/ab0ec7', 'supermassive black holes'],
  ]],
  ['Decided, doubled and decayed', [
    ['G. Lüders', 'Über die Zustandsänderung durch den Meßprozeß', 'Ann. Phys.', 443, '322 (1951)', DOI + '10.1002/andp.19504430510', 'Projective purity'],
    ['S. Coleman', 'Fate of the false vacuum: semiclassical theory', 'Phys. Rev. D', 15, '2929 (1977)', DOI + '10.1103/PhysRevD.15.2929', 'Vacuum decay'],
    ['C. H. Brans', 'Bell’s theorem does not eliminate fully causal hidden variables', 'Int. J. Theor. Phys.', 27, '219 (1988)', DOI + '10.1007/BF00670750', 'the Superdeterminism interpretation'],
    ['P. C. Maurer *et al.*', 'Room-temperature quantum bit memory exceeding one second', 'Science', 336, '1283 (2012)', DOI + '10.1126/science.1220513', 'Room-temperature lab'],
    ['The BIG Bell Test Collaboration', 'Challenging local realism with human choices', 'Nature', 557, '212 (2018)', DOI + '10.1038/s41586-018-0085-3', 'Conspiracy'],
    ['Y. Y. Fein *et al.*', 'Quantum superposition of molecules beyond 25 kDa', 'Nat. Phys.', 15, '1242 (2019)', DOI + '10.1038/s41567-019-0663-9', 'Delocalised'],
    ['S. Hossenfelder and T. Palmer', 'Rethinking superdeterminism', 'Front. Phys.', 8, '139 (2020)', DOI + '10.3389/fphy.2020.00139', 'Superdeterminism, again'],
    ['LHCb Collaboration', 'Observation of an exotic narrow doubly charmed tetraquark', 'Nat. Phys.', 18, '751 (2022)', DOI + '10.1038/s41567-022-01614-y', 'Tetraquark'],
  ]],
  ['For later, without spoilers', [
    ['E. O. Lawrence and M. S. Livingston', 'The production of high speed light ions without the use of high voltages', 'Phys. Rev.', 40, '19 (1932)', DOI + '10.1103/PhysRev.40.19'],
    ['R. Landauer', 'Irreversibility and heat generation in the computing process', 'IBM J. Res. Dev.', 5, '183 (1961)', DOI + '10.1147/rd.53.0183'],
    ['E. N. Lorenz', 'Deterministic nonperiodic flow', 'J. Atmos. Sci.', 20, '130 (1963)', DOI + '10.1175/1520-0469(1963)020%3C0130:DNF%3E2.0.CO;2'],
    ['R. J. Glauber', 'Coherent and incoherent states of the radiation field', 'Phys. Rev.', 131, '2766 (1963)', DOI + '10.1103/PhysRev.131.2766'],
    ['A. Tonomura *et al.*', 'Demonstration of single-electron buildup of an interference pattern', 'Am. J. Phys.', 57, '117 (1989)', DOI + '10.1119/1.16104'],
    ['A. Chenciner and R. Montgomery', 'A remarkable periodic solution of the three-body problem in the case of equal masses', 'Ann. Math.', 152, '881 (2000)', DOI + '10.2307/2661357'],
    ['B. Hensen *et al.*', 'Loophole-free Bell inequality violation using electron spins separated by 1.3 kilometres', 'Nature', 526, '682 (2015)', DOI + '10.1038/nature15759'],
    ['D. Frauchiger and R. Renner', 'Quantum theory cannot consistently describe the use of itself', 'Nat. Commun.', 9, '3711 (2018)', DOI + '10.1038/s41467-018-05739-8'],
  ]],
];
// the people behind the game: [what, who, link, the licence to link instead of the name]. The sounds come after them, from sounds/README.md and orchestra/README.md (see build.mjs)
const OFL = 'https://openfontlicense.org';
const CREDITS = [
  ['Idea, design and playtesting', 'AarushhDixitt', 'https://github.com/AarushhDixitt/schrodingers-bullet-hell'],
  ['Code, art, music and writing', 'Claude, by Anthropic', 'https://www.anthropic.com/claude'],
  ['Orchestra and piano', 'VSCO 2 Community Edition, by Versilian Studios', 'https://github.com/sgossner/VSCO-2-CE'],
  ['Choir, organ and chimes', 'Fluid (R3) GM, by Frank Wen', 'https://opensource.org/license/mit', 'MIT License'],
  ['Typefaces', 'STIX Two, Playfair Display, Chakra Petch, Martian Mono, Caveat and Reenie Beanie', OFL, 'SIL Open Font License'],
  ['Physics', 'the people and papers under References'],
];

// a list of pages with arrows: the references and the credits are one each. ids start with `id`: rp-list, rp-prev and so on
const Pages = (id, tab, build) => ({
  k: 0, topics: null,
  init() {
    const by = d => this.go(this.k + d), box = $(id + '-list');
    $(id + '-prev').addEventListener('click', () => by(-1)); $(id + '-next').addEventListener('click', () => by(1));
    // on a desktop two lists can show at once, and the arrow keys turn the credits only while their tab is open
    const showing = () => !$('scr-refs').hidden && box.offsetParent && (tab === 'cred') === (document.querySelector('.rp').dataset.tab === 'cred');
    window.addEventListener('keydown', e => { if (showing() && (e.code === 'ArrowLeft' || e.code === 'ArrowRight') && !e.target.closest('[role=tablist]')) { e.preventDefault(); by(e.code === 'ArrowRight' ? 1 : -1); } });
    // a sideways swipe turns the page too
    let x = 0, y = 0;
    box.addEventListener('touchstart', e => { x = e.touches[0].clientX; y = e.touches[0].clientY; }, { passive: true });
    box.addEventListener('touchend', e => { const dx = e.changedTouches[0].clientX - x, dy = e.changedTouches[0].clientY - y; if (Math.abs(dx) > 45 && Math.abs(dx) > 2 * Math.abs(dy)) by(dx < 0 ? 1 : -1); }, { passive: true });
  },
  // all the pages lie on top of each other and only one is visible, so the type is the same size on each (see UI.fitPaper)
  go(k) {
    const box = $(id + '-list'); if (!this.topics) this.topics = build(box);
    const n = this.topics.length; this.k = clamp(k, 0, n - 1);
    [...box.children].forEach((o, i) => o.classList.toggle('on', i === this.k));
    $(id + '-topic').textContent = this.topics[this.k]; $(id + '-page').textContent = this.k + 1 + ' of ' + n;
    $(id + '-prev').disabled = !this.k; $(id + '-next').disabled = this.k === n - 1;
  },
});
const outLink = (text, href) => { const a = el('a', '', text); a.href = href; a.target = '_blank'; a.rel = 'noopener'; return a; };

const RefPages = Pages('rp', 'refs', box => {
  const withEtAl = (p, s) => s.split('*').forEach((t, i) => p.append(i % 2 ? el('i', '', t) : t));
  let n = 0;
  for (const [, list] of REFS) {
    const ol = el('ol', 'rp-refs');
    for (const [who, title, journal, vol, where, href, game] of list) {
      const li = el('li'), d = el('div');
      withEtAl(d, who + ', '); d.append(outLink(title, href), title.endsWith('?') ? ' ' : ', ', el('i', '', journal), ' ', el('b', '', String(vol)), ', ' + where + '.');
      if (game) d.append(el('small', '', 'In the game: ' + game));
      li.append(el('span', 'n', '[' + ++n + ']'), d); ol.append(li);
    }
    box.append(ol);
  }
  $('rp-count').textContent = '[' + n + ']';
  return REFS.map(r => r[0]);
});

const CreditPages = Pages('rc', 'cred', box => {
  const topics = ['The game'], EACH = 7; // sounds to a page, after the line that says they were edited
  const page = () => { const ul = el('ul', 'rp-refs'); box.append(ul); return ul; };
  const row = (ul, ...kids) => { const li = el('li'), d = el('div'); d.append(...kids); li.append(d); ul.append(li); };
  const game = page();
  for (const [what, who, href, licence] of CREDITS) row(game, el('small', '', what), ...(licence ? [who + ', ', outLink(licence, href)] : [href ? outLink(who, href) : who]));
  for (let i = 0; i < SOUND_CREDITS.length; i += EACH) {
    const ul = page(); topics.push('Sounds, from Freesound');
    row(ul, 'Recorded by these people. Each one was trimmed, cleaned and matched in loudness for the game.');
    for (const [title, who, href, edit, licence, deed] of SOUND_CREDITS.slice(i, i + EACH)) row(ul, outLink(title, href), ' by ' + who + ', ', outLink(licence, deed), edit ? ', ' + edit : '');
  }
  return topics;
});
