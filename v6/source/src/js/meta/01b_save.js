// ---------- progress that survives closing the box ----------
// Everything lives in this browser's storage (one JSON document), with export/import codes for other devices.

// Permanent upgrades, bought with citations in the grant office. [id, name, icon, levels, costs, per-level text, current text]
const UPGRADES = [
  ['coh', 'Better cryostat', 'T₂', [120, 260, 450, 700, 1000], 'Coherence drains 8% slower per level.', l => `Coherence drains ${8 * l}% slower.`],
  ['rate', 'Faster electronics', 'ν', [120, 260, 450, 700, 1000], 'Cats fire 5% faster per level.', l => `Every cat fires ${5 * l}% faster.`],
  ['dmg', 'Higher beam energy', 'E', [150, 300, 500, 780, 1100], 'Shots deal 6% more damage per level.', l => `Shots deal ${6 * l}% more damage.`],
  ['life', 'Spare timelines', '+1', [300, 700, 1300], 'One extra life at the start of every run, per level.', l => `Start every run with ${l} extra ${l === 1 ? 'life' : 'lives'}.`],
  ['fold', 'Shaped charge', 'Ĥ†', [140, 300, 520, 800], 'Fold shockwaves 10% bigger and stronger per level.', l => `Fold shockwaves are ${10 * l}% bigger and stronger.`],
  ['foldcd', 'Fast recombination', '↺', [180, 380, 650], 'Folds recharge 12% faster per level.', l => `Folds recharge ${12 * l}% faster.`],
  ['perfect', 'Precision timing', '◎', [220, 520], 'The perfect-fold window is 25% wider per level.', l => `The perfect-fold window is ${25 * l}% wider.`],
  ['grace', 'Smooth Hadamard', 'Ĥ', [260], 'New cats stay intangible a little longer after a split.', () => 'New cats stay intangible a little longer after a split.'],
  ['magnet', 'Stronger magnet', '∇', [90, 200, 380], 'Pick-ups are pulled in from 25% farther per level.', l => `Pick-ups fly to you from ${25 * l}% farther away.`],
  ['drops', 'Grant funding', '§', [160, 340, 600], 'Power-ups 20% more common and 15% longer per level.', l => `Power-ups drop ${20 * l}% more often and last ${15 * l}% longer.`],
  ['elite', 'Elite contracts', '★', [400], 'Elites drop a second power-up.', () => 'Elites drop a second power-up.'],
  ['luck', 'Quantum insurance', '∞', [900, 2200], 'One free reroll of a fatal measurement per run, per level.', l => `${l === 1 ? 'Once' : 'Twice'} per run, a measurement that would kill you is rolled again in your favour.`],
  ['start', 'Prior publication', '✶', [1500], 'Start every run by choosing one discovery.', () => 'Start every run by choosing one discovery.'],
].map(([id, name, icon, cost, step, desc]) => ({ id, name, icon, cost, max: cost.length, step, desc }));

// The five interpretations of quantum mechanics: chosen once per run, after the first boss.
const SCHOOLS = {
  cph: { name: 'Copenhagen', icon: 'Ⓒ', motto: 'Shut up and calculate.', sig: 'Every time you survive a hit, a shockwave bursts out from where it happened and hurts every enemy nearby.', cost: 'No downside. It is the textbook answer.' },
  mw: { name: 'Many-Worlds', icon: 'Ψ', motto: 'Every outcome happens. You only see one.', sig: 'Cats you lose become ghost drones that orbit you and keep firing for the rest of the run (up to six at once).', cost: 'One fewer qubit: 8 cats at most, 16 with Ĥ⁺.' },
  pw: { name: 'Pilot-Wave', icon: '〰', motto: 'The particle surfs a real wave.', sig: 'You can see where every nearby bullet is going: a dotted line shows its path.', cost: 'Splitting is slower and costs more coherence.' },
  qb: { name: 'QBism', icon: 'ℚ', motto: 'The wavefunction is just your belief.', sig: 'A hit that would kill you is rolled again, until you live or run out of rerolls. Every wave brings one, near misses and perfect folds earn more, and you can hold two.', cost: 'You score 25% less.' },
  sd: { name: 'Superdeterminism', icon: 'λ', motto: 'You were always going to pick this one.', sig: 'Your next hit is already decided, and you can see it: how many cats you must be to survive it. Often that is only a few.', cost: 'Nothing can change what is decided, not even insurance or quantum immortality.' },
};
// Specialisations: chosen once, at the start of a Research programme. One bonus, one downside.
const SPECS = {
  theory: { name: 'Theorist', icon: 'ψ', motto: 'It works on paper.', good: 'You always have one more discovery to choose from.', bad: 'Your shots do 12% less damage.', apply(M) { M.choices++; M.dmg *= 0.88; } },
  exp: { name: 'Experimentalist', icon: 'μ', motto: 'It works. Nobody knows why.', good: 'Your shots do 25% more damage.', bad: 'Coherence drains 20% faster.', apply(M) { M.dmg *= 1.25; M.drain *= 1.2; } },
  cosmo: { name: 'Cosmologist', icon: 'Λ', motto: 'Give or take a factor of ten.', good: 'Coherence drains 30% slower.', bad: 'Your cats move 10% slower.', apply(M) { M.drain *= 0.7; M.speed *= 0.9; } },
  nuclear: { name: 'Nuclear physicist', icon: 'α', motto: 'Fold, then duck.', good: 'Your fold blast reaches 15% further and hits 60% harder.', bad: 'Your cats fire 12% slower.', apply(M) { M.foldR *= 1.15; M.foldDmg *= 1.6; M.fire *= 0.88; } },
  grants: { name: 'Grant writer', icon: '§', motto: 'Further research is needed.', good: 'Fights pay 50% more funding.', bad: 'Bosses have 20% more health.', apply(M) { M.fund *= 1.5; M.bossHp *= 1.2; } },
  emeritus: { name: 'Professor emeritus', icon: '∞', motto: 'I have seen worse.', good: 'Two extra lives.', bad: 'You always have one discovery fewer to choose from.', start() { Game.lives += 2; }, apply(M) { M.choices--; } },
};
// Discoveries: picked after each boss, kept for the rest of the run. school = only offered to that interpretation, not = never offered to it.
// price = a strong one that also hurts, and says how. At most one of those in a choice, and never one you did not choose yourself.
// clash = pointless together, so whichever comes second is not offered. ok = only offered while this holds.
const PERKS = [
  ['rate', 'Faster readout', 'ν', 3, 'Every cat fires 15% faster.', M => { M.fire *= 1.15; }],
  ['dmg', 'Higher-energy photons', 'E', 3, 'Shots deal 20% more damage.', M => { M.dmg *= 1.2; }],
  ['drain', 'Better shielding', 'T₂', 2, 'Coherence drains 20% slower.', M => { M.drain *= 0.8; }],
  ['spread', 'Beam splitter', '⋔', 2, 'Every cat fires an extra shot at a slight angle.', M => { M.spread++; }],
  ['homing', 'Guided photons', '↝', 2, 'Your shots curve toward the nearest enemy.', M => { M.homing++; }],
  ['ricochet', 'Mirror box', '⟲', 1, 'Your shots bounce off the arena walls once instead of leaving.', M => { M.ricochet = true; }],
  ['pierce', 'Tunnelling rounds', 'T', 2, 'A third of your shots pass straight through enemies.', M => { M.pierce += 0.33; }],
  ['split', 'Fast Hadamard', 'Ĥ', 1, 'Splitting costs half as much coherence and recharges twice as fast.', M => { M.splitCost *= 0.5; M.splitCd *= 0.5; }],
  ['graze', 'Near-miss physics', '≈', 1, 'Grazing a bullet gives three times the coherence and points.', M => { M.graze *= 3; }],
  ['chain', 'Spooky action', '⌁', 2, 'Every kill sends an arc of damage to a nearby enemy.', M => { M.chain++; }],
  ['anti', 'Antimatter rounds', '⊖', 2, 'Kills have a 20% chance to annihilate and hurt everything nearby.', M => { M.anti += 0.2; }],
  ['autofold', 'Decoherence protection', '⌀', 1, 'When coherence runs out you fold, shockwave and all, instead of collapsing at random.', M => { M.autoFold = true; }],
  ['subspace', 'Decoherence-free subspace', '◇', 1, 'While you hold focus, coherence does not drain at all.', M => { M.subspace = true; }],
  ['zeno', 'Zeno guard', '⊡', 1, 'Stand still for half a second and a shield forms that absorbs one bullet. It recharges in six seconds.', M => { M.zeno = true; }],
  ['perCat', 'Entangled targeting', '⋈', 1, 'Each cat aims at the enemy nearest to it instead of all firing the same way.', M => { M.perCat = true; }],
  ['dense', 'Superdense coding', '✺', 1, 'Every split fires a ring of eight bullets from each new cat.', M => { M.dense = true; }],
  ['echoFold', 'Spin-echo fold', '↯', 1, 'Folding leaves an echo of your cats behind that keeps firing for four seconds.', M => { M.echoFold = true; }],
  ['kickback', 'Phase kickback', '⚡', 1, 'A perfect fold resets your split instantly and doubles your fire rate for three seconds.', M => { M.kickback = true; }],
  ['emission', 'Spontaneous emission', '❄', 1, 'Kills while you are split have a one-in-five chance to drop coolant.', M => { M.emission = 0.2; }],
  ['teleport', 'Quantum teleportation', '⇥', 1, 'A fold jumps you further: past the cat you chose, in the direction you steer.', M => { M.teleport = 90; }],
  ['clone', 'Illegal clone', '+2', 6, 'The no-cloning theorem is more of a guideline. Two extra lives, right now.', () => { Game.lives = Math.min(99, Game.lives + 2); }, { w: 0.45, once: true }],
  ['immortal', 'Quantum immortality', '∞', 3, 'The next time a measurement would kill you, the universe rolls again.', () => { Mods.immortal++; }, { w: 0.6, once: true, not: 'sd' }],
  ['cascade', 'Collapse cascade', '✹', 1, 'Your Copenhagen shockwave (when you survive a hit) reaches 50% further and also wipes out enemy bullets.', M => { M.cascade = true; }, { school: 'cph' }],
  ['observe', 'Observer effect', '◉', 1, 'Enemies right where you are aiming take 35% more damage. Looking at something changes it.', M => { M.observe = true; }, { school: 'cph' }],
  ['complement', 'Complementarity', '◐', 1, 'While you are a single cat, your shots do double damage.', M => { M.complement = true; }, { school: 'cph' }],
  ['backup', 'Branch backup', '⧉', 1, 'You can keep up to ten ghost drones instead of six.', M => { M.ghostMax += 4; }, { school: 'mw' }],
  ['harvest', 'Decoherence harvest', '♻', 1, 'Each ghost drone makes your coherence drain 6% slower (up to 40%).', M => { M.harvest = true; }, { school: 'mw' }],
  ['merge', 'Worldline merge', '⨁', 1, 'Each ghost drone makes your fold blast 15% stronger.', M => { M.merge = true; }, { school: 'mw' }],
  ['guide', 'Guiding equation', '⤳', 1, 'Your shots curve toward where enemies are about to be.', M => { M.homing++; M.lead = true; }, { school: 'pw' }],
  ['hidden', 'Hidden variables', '⁇', 1, 'Near misses count from twice as far away, and each one gives three times the coherence.', M => { M.grazeR *= 2; M.graze *= 3; }, { school: 'pw' }],
  ['nonlocal', 'Nonlocal potential', '∿', 1, 'Enemy bullets close to your cats move 30% slower.', M => { M.nonlocal = true; }, { school: 'pw' }],
  ['dutch', 'Dutch book', '⚖', 1, 'Each hit you survive adds 0.5 to your score multiplier.', M => { M.dutch = true; }, { school: 'qb' }],
  ['prior', 'Prior update', '⟳', 1, 'Evidence counts half as much again, and you can hold three rerolls instead of two.', M => { M.rerolls = 3; M.evid = 1.5; }, { school: 'qb' }],
  ['personal', 'Personalist', '☉', 1, 'You always have one more discovery to choose from.', M => { M.choices++; }, { school: 'qb' }],
  ['initial', 'Initial conditions', '⋯', 1, 'You see your next three hits instead of one, in the order they will come.', M => { M.fateN = 3; }, { school: 'sd' }],
  ['conspire', 'Conspiracy', '∴', 1, 'While you are the right number of cats for the next hit, your shots do 20% more damage.', M => { M.conspire = true; }, { school: 'sd' }],
  ['doomed', 'Nothing to lose', '☠', 1, 'While you are the wrong number of cats for the next hit, your shots do 50% more damage.', M => { M.doomed = true; }, { school: 'sd' }],
  ['tetra', 'Tetraquark', 'q⁴', 1, 'Your shots do double damage.', M => { M.dmg *= 2; M.foldMin = 4; }, { w: 0.7, not: 'sd', price: 'You can never fold below 4 cats, and a fold gives no coherence back.' }],
  ['roomtemp', 'Room-temperature lab', '℃', 1, 'Splitting costs no coherence at all.', M => { M.splitCost = 0; M.noCool = true; }, { w: 0.7, clash: 'emission', price: 'Coolant never drops.' }],
  ['deloc', 'Delocalised', 'Δx', 1, 'Every cat fires 60% faster.', M => { M.fire *= 1.6; M.hitR *= 1.4; }, { w: 0.7, price: 'Your cats are 40% easier to hit.' }],
  ['purity', 'Projective purity', '⟂', 1, 'Perfect folds hit twice as hard again.', M => { M.purity = true; }, { w: 0.7, price: 'Ordinary folds make no blast at all.' }],
  ['decay', 'Vacuum decay', '◌', 1, 'Everything you kill explodes a moment later and hurts the enemies around it.', M => { M.decay = true; }, { w: 0.7, price: 'The explosions can hit your cats too. A ring shows where.' }],
  ['publish', 'Publish or perish', '¶', 1, 'Choose two more discoveries, right now.', () => { Game.lives = Math.max(1, Game.lives - 2); }, { w: 0.7, once: true, more: 2, ok: () => Game.lives >= 4, price: 'Two lives.' }],
].map(([id, name, icon, max, desc, apply, o = {}]) => ({ id, name, icon, max, desc, apply, ...o }));
const PERK = Object.fromEntries(PERKS.map(p => [p.id, p]));

// Publications (achievements). Each one pays citations once.
const ACH = [
  ['first', 'First light', 'Clear wave 1.', 20], ['tesseract', 'Hypercube', 'Be sixteen cats at once.', 60], ['penteract', 'Penteract', 'Be thirty-two cats at once.', 120],
  ['hexeract', 'Hexeract', 'Be sixty-four cats at once.', 200], ['hepteract', 'Hepteract', 'Be 128 cats at once.', 350], ['octeract', 'Octeract', 'Be 256 cats at once. Nobody believes you.', 600],
  ['coin', 'Coin flip', 'Survive a measurement you had a 50% chance of failing.', 40], ['odds', 'Against the odds', 'Survive a measurement you had at least a 75% chance of failing.', 100],
  ['improbable', 'Improbable', 'Live through a timeline with odds worse than 1 in a million.', 80], ['astro', 'Astronomically improbable', 'Live through a timeline with odds worse than 1 in 10¹⁵.', 200],
  ['b_observer', 'Peer reviewed', 'Defeat The Observer.', 60], ['b_laplace', 'Free will', 'Defeat Laplace’s Demon.', 80], ['b_maxwell', 'Information is physical', 'Defeat Maxwell’s Demon.', 100],
  ['b_die', 'God plays dice', 'Defeat The Celestial Die.', 120], ['b_slit', 'Which path?', 'Defeat The Double Slit.', 140], ['b_threebody', 'No closed form', 'Defeat The Three-Body Problem.', 160],
  ['b_oscillator', 'Zero-point energy', 'Defeat The Harmonic Oscillator.', 180], ['b_cyclotron', 'Lorentz forced', 'Defeat The Cyclotron.', 200], ['b_bell', 'Loophole-free', 'Defeat The Local Realist.', 260], ['b_apparatus', 'Out of the box', 'Defeat The Apparatus and finish the campaign.', 400],
  ['matric', 'Matriculated', 'Finish the campaign on High School.', 60], ['tenure', 'Tenure', 'Finish the campaign on Postdoc or harder.', 500], ['reviewer', 'Accepted without revisions', 'Finish the campaign on Reviewer 2.', 1000],
  ['laureate', 'Laureate', 'Finish the campaign on Nobel Committee.', 2500],
  ['endless20', 'Heat death', 'Reach wave 20 in Endless.', 250], ['endless40', 'Big rip', 'Reach wave 40 in Endless.', 600], ['rush', 'Conference season', 'Defeat every boss in Boss rush.', 400],
  ['flawless', 'Untouchable', 'Defeat a boss without being measured once.', 150], ['classical', 'Classical limit', 'Clear wave 3 or later without splitting.', 60],
  ['fold16', 'Big bang', 'Fold sixteen or more cats at once.', 80], ['chain8', 'Chain reaction', 'Kill eight enemies with a single fold.', 80],
  ['perfect1', 'Clean collapse', 'Make a perfect fold: fold just before a bullet hits.', 40], ['perfect25', 'Fold master', 'Make 25 perfect folds in one run.', 200],
  ['graze100', 'Grazing rights', 'Graze 100 bullets in one run.', 60], ['million', 'Seven figures', 'Score 1,000,000 points in one run.', 150], ['kills5k', 'Particle accelerator', 'Destroy 5,000 particles in total.', 200],
  ['insured', 'Claim approved', 'Be saved by quantum immortality.', 50], ['maxed', 'Fully funded', 'Max out any grant.', 50],
  ['elite1', 'Tenure track', 'Defeat an elite.', 60], ['elites5', 'Faculty meeting', 'Defeat every kind of elite.', 300],
  ['merger', 'LIGO would be proud', 'Witness two black holes merge.', 80], ['ripple', 'Surfing spacetime', 'Survive a gravitational wave passing through you.', 120],
  ['window', 'Read the manual', 'Deal most of a boss’s damage while its weak window is open.', 150],
  ['s_cph', 'The Copenhagen school', 'Finish the campaign as a Copenhagenist.', 300], ['s_mw', 'In some branch, anyway', 'Finish the campaign as a Many-Worlder.', 300],
  ['s_pw', 'Surfing the wave', 'Finish the campaign as a Bohmian.', 300], ['s_qb', 'It was all in my head', 'Finish the campaign as a QBist.', 300],
  ['s_sd', 'No choice in the matter', 'Finish the campaign as a Superdeterminist.', 300],
  ['tutorial', 'Orientation', 'Finish the tutorial.', 30], ['names', 'Survived by many', 'Lose 50 named cats in one run.', 80], ['weather', 'Space weather', 'Live through ten random events in one run.', 150],
  ['gold', 'Gold split', 'Set your fastest ever time on a wave.', 40], ['decorated', 'Decorated', 'Earn ten medals.', 120],
  ['published', 'Published', 'Finish a research programme.', 400], ['tenured', 'Tenured', 'Survive two cycles of Tenure track.', 600],
  ['allgrad', 'Qualifying exam', 'Defeat every boss on Graduate or harder.', 200], ['allpost', 'Visiting fellow', 'Defeat every boss on Postdoc or harder.', 300],
  ['allrev', 'Point-by-point reply', 'Defeat every boss on Reviewer 2 or harder.', 500], ['allnobel', 'Banquet speech', 'Defeat every boss on Nobel Committee.', 1000],
  ['cleanall', 'Hands off', 'Defeat every boss without being measured, on any difficulty.', 500], ['streak3', 'Triple blind', 'Defeat three bosses in a row without being measured.', 250],
  ['lone', 'Classical trajectory', 'Defeat a boss without splitting during the fight.', 200], ['quick', 'Short communication', 'Defeat a boss in under 30 seconds.', 100],
  ['lastlife', 'Sample size of one', 'Defeat a boss on your last life.', 80], ['crowd', 'Ensemble average', 'Be sixteen cats or more when a boss falls.', 100], ['bossfold', 'Destructive interference', 'Finish a boss with a fold.', 80],
  ['schools', 'Agnostic', 'Defeat a boss with each of the five interpretations.', 200],
  ['chain16', 'Supercritical', 'Kill sixteen enemies with a single fold.', 200], ['fold64', 'Inflation', 'Fold sixty-four or more cats at once.', 200],
  ['perfect50', 'Muscle memory', 'Make 50 perfect folds in one run.', 200], ['phase5', 'Phase locked', 'Make five folds in a row, all of them perfect.', 100],
  ['clean5', 'Decoherence-free', 'Clear five waves in a row without being measured.', 200], ['cleanexp', 'Clean room', 'Finish an experiment of the campaign, boss included, without being measured.', 250],
  ['lucky90', 'One in ten', 'Survive a measurement you had at least a 90% chance of failing.', 100], ['steady', 'Repeatable result', 'Survive ten measurements in a row on one life.', 100],
  ['graze300', 'Near field', 'Graze 300 bullets in one run.', 200], ['tenmillion', 'Eight figures', 'Score 10,000,000 points in one run.', 100],
  ['elite10', 'Department head', 'Defeat ten elites in one run.', 100], ['holes20', 'Waste disposal', 'Let black holes swallow twenty enemies in one run.', 100],
  ['nolife', 'Preserved specimen', 'Finish the campaign from experiment I without losing a life.', 600], ['unfunded', 'Unfunded', 'Finish the campaign with grants switched off.', 300],
  ['endless30', 'Proton decay', 'Reach wave 30 in Endless.', 300], ['endless50', 'Eternal return', 'Reach wave 50 in Endless.', 600], ['daily15', 'Control group', 'Reach wave 15 in a daily experiment.', 200],
  ['rushlife', 'Keynote speaker', 'Defeat every boss in Boss rush without losing a life.', 500], ['proghard', 'Principal investigator', 'Finish a research programme on Postdoc or harder.', 300], ['rival', 'Scooped', 'Beat the rival group in a research programme.', 80],
  ['price3', 'Faustian bargain', 'Hold three discoveries that have a price.', 200], ['vets3', 'Old guard', 'Have three veteran cats with you at once.', 100],
  ['lawless', 'Lawless', 'Outlast every suspended law.', 200], ['forecast', 'Full forecast', 'Live through every kind of space weather.', 200],
  ['notes50', 'Field notes', 'Observe fifty different subjects.', 150], ['notesall', 'Complete works', 'Write a conclusion for every subject in the lab notes.', 1200],
].map(([id, name, desc, cites]) => ({ id, name, desc, cites }));
// boss papers come in volumes: I for beating it on High School, up to VI on Nobel Committee (volume I keeps the old id)
{
  const first = ACH.findIndex(a => a.id.startsWith('b_')), boss = ACH.filter(a => a.id.startsWith('b_'));
  ACH.splice(first, boss.length, ...boss.flatMap(a => DIFF_IDS.map((d, k) => ({ id: a.id + (k ? '_' + (k + 1) : ''), name: a.name + ' ' + ROMAN[k + 1], desc: a.desc.replace(/\.$/, '') + ' on ' + DIFFS[d].name + (k < DIFF_IDS.length - 1 ? ' or harder.' : '.'), cites: Math.round(a.cites * (0.5 + 0.4 * k)) }))));
}
const ACH_BY = Object.fromEntries(ACH.map(a => [a.id, a]));

// ---------- run modifiers: grants + discoveries + interpretation, folded into one set of numbers ----------
const MOD_BASE = { speed: 1, fire: 1, dmg: 1, drain: 1, splitCost: 1, splitCd: 1, foldR: 1, foldDmg: 1, foldCd: 1, perfectW: 1, grace: 1, magnet: 1, drops: 1, powerDur: 1, graze: 1, grazeR: 1, score: 1, eliteDrops: 1, spread: 0, homing: 0, pierce: 0, chain: 0, anti: 0, emission: 0, teleport: 0, ghostMax: 6, rerolls: 0, evid: 1, fund: 1, bossHp: 1, choices: 3, ricochet: false, autoFold: false, subspace: false, zeno: false, perCat: false, dense: false, echoFold: false, kickback: false, cascade: false, observe: false, complement: false, harvest: false, merge: false, lead: false, nonlocal: false, dutch: false, fateN: 1, conspire: false, doomed: false, foldMin: 1, noCool: false, hitR: 1, purity: false, decay: false };
const Mods = {
  perks: {}, immortal: 0, school: null, spec: null, on: false, // off in the lab and the attract screen
  funded: false, // do grants count in this run? Settled when it starts: the switch only changes the next one
  grants: {}, // and at which levels, so buying or refunding doesn't reach into a saved run either
  newRun(on) { this.perks = {}; this.school = this.spec = null; this.on = on; this.funded = on && Save.upgOn(); this.grants = this.funded ? { ...Save.d.upg } : {}; this.immortal = this.grants.luck || 0; this.compute(); },
  compute() {
    Object.assign(this, MOD_BASE); Calib.tune(this);
    if (Game.mode === 'attract') this.speed *= 0.9; // Figure 1 on the title: a little slower, so you can follow the fight
    if (!this.on) return;
    if (this.funded) {
      const l = k => this.grants[k] || 0;
      this.drain *= 1 - 0.08 * l('coh'); this.fire *= 1 + 0.05 * l('rate'); this.dmg *= 1 + 0.06 * l('dmg');
      this.foldR *= 1 + 0.1 * l('fold'); this.foldDmg *= 1 + 0.1 * l('fold'); this.foldCd *= 1 - 0.12 * l('foldcd'); this.perfectW *= 1 + 0.25 * l('perfect');
      this.grace *= 1 + 0.5 * l('grace'); this.magnet *= 1 + 0.25 * l('magnet'); this.drops *= 1 + 0.2 * l('drops'); this.powerDur *= 1 + 0.15 * l('drops'); this.eliteDrops += l('elite');
    }
    if (this.spec) SPECS[this.spec].apply(this);
    if (this.school === 'pw') { this.splitCd *= 2.2; this.splitCost *= 1.25; }
    if (this.school === 'qb') { this.score *= 0.75; this.rerolls = 2; }
    for (const p of PERKS) if (!p.once) for (let k = this.perks[p.id] || 0; k > 0; k--) p.apply(this);
  },
  take(id) { const p = PERK[id]; if (!p) return; this.perks[id] = (this.perks[id] || 0) + 1; if (Game.stats) Game.stats.perks = (Game.stats.perks || 0) + 1; if (p.once) p.apply(this); this.compute(); Player.foresee(); if (PERKS.filter(q => q.price && this.perks[q.id]).length >= 3) Ach.unlock('price3'); },
  choose(school) { if (school !== this.school) { Player.rerolls = school === 'qb' && /intro|fight/.test(Director.phase) ? 1 : 0; Player.evid = 0; } this.school = school; this.compute(); Player.foresee(); },
  specialise(id) { this.spec = id; this.compute(); if (SPECS[id].start) SPECS[id].start(); },
  can(p, alone) {
    if ((this.perks[p.id] || 0) >= p.max || p.school && p.school !== this.school || p.not && p.not === this.school) return false;
    if (p.price && alone || p.ok && !p.ok()) return false;
    return !PERKS.some(q => this.perks[q.id] && (q.clash === p.id || p.clash === q.id));
  },
  // n = 1 is a discovery that is simply given, so it never has a price
  offer(n = this.choices) {
    let pool = PERKS.filter(p => this.can(p, n < 2)); const out = [];
    while (out.length < n && pool.length) { const p = weightedPick(pool, q => (q.w || 1) * (q.school ? 1.6 : 1), Seeded.g('perks')); out.push(p.id); pool = pool.filter(q => q !== p && !(p.price && q.price)); }
    return out;
  },
  list() { return PERKS.filter(p => this.perks[p.id]).map(p => ({ p, n: this.perks[p.id] })); },
};

const LIFE_KEYS = ['runs', 'time', 'kills', 'deaths', 'splits', 'folds', 'perfect', 'survived', 'measurements', 'observed', 'decohered', 'grazes', 'wavesCleared', 'bossKills', 'eliteKills', 'pickups', 'citesEarned', 'medalsEarned', 'catsLost', 'dashes', 'sprintT', 'mergers', 'events', 'score', 'perks', 'lawWaves', 'rerolls'];
const Save = {
  d: null,
  fresh() {
    const life = { maxCats: 1, bestMult: 1, bestOdds: 0, elites: {}, bestWave: 0, longest: 0, bestScore: 0 }; for (const k of LIFE_KEYS) life[k] = 0;
    return { v: 3, cites: 0, medals: 0, upg: {}, useUpg: true, unlock: { endless: false, rush: false, nobel: false }, cleared: {}, reached: {}, beaten: {}, rec: {}, life, hist: [], ach: {}, last: { diff: 'undergrad', variant: 'campaign', chapter: 1 }, seenAtk: {}, splits: {}, cos: { skin: 'classic', trail: 'bolt', pal: 'default', cursor: 'neon', own: {} }, medalKeys: {}, tut: false, tracks: {}, tally: { kill: {}, death: {}, law: {}, event: {}, school: {} }, updated: 0 };
  },
  load() {
    let d = store('save');
    const f = this.fresh();
    if (!d || typeof d !== 'object' || !(d.v >= 2)) d = f;
    for (const k of Object.keys(f)) if (d[k] === undefined || d[k] === null) d[k] = f[k];
    for (const k of Object.keys(f.life)) if (d.life[k] === undefined) d.life[k] = f.life[k];
    d.tally = Object.assign({}, f.tally, d.tally);
    d.last = Object.assign({}, f.last, d.last); d.unlock = Object.assign({}, f.unlock, d.unlock); d.cos = Object.assign({}, f.cos, d.cos);
    if (!DIFFS[d.last.diff]) d.last.diff = 'undergrad';
    if (!(d.life.runs > 0) && d.last.diff === 'graduate') d.last.diff = 'undergrad'; // never played: start where the game is easiest to learn
    Notes.migrate(d);
    d.v = 4; this.d = d;
    this.owed = Medals.settle();
    const worn = CAT_SKINS[d.cos.skin]; if (worn && worn.boss && !this.bossCat(worn.boss)) d.cos.skin = 'classic'; // for a short while any win was enough
  },
  // grant-office upgrades apply, except in the daily experiment, where everyone starts equal
  upgOn() { return !!(this.d && this.d.useUpg) && !Game.daily; },
  write() { if (!this.d) return; this.d.updated = Date.now(); store('save', this.d); },
  rec(variant, diff) { const k = variant + ':' + diff; return this.d.rec[k] || (this.d.rec[k] = { score: 0, wave: 0, runs: 0, clears: 0, fastest: 0, kills: 0 }); },
  reached(diff) { return this.d.reached[diff] || 1; },
  // beating a harder difficulty opens the easier ones up to the same chapter
  reachedFor(diff) { let m = 1; for (const k of DIFF_IDS) if (diffRank(k) >= diffRank(diff)) m = Math.max(m, this.reached(k)); return m; },
  clearedFor(diff) { return DIFF_IDS.some(k => diffRank(k) >= diffRank(diff) && this.d.cleared[k]); },
  maxReached() { return Math.max(...DIFF_IDS.map(k => this.reached(k))); },
  unlocked(what) { const u = this.d.unlock; return what === 'nobel' ? u.nobel || this.clearedFor('reviewer2') : what === 'programme' ? u.programme || this.bossesBeaten() >= 1 || this.bossOnGraduate() : u[what] || this.clearedFor('undergrad') || ((what === 'endless' || what === 'rush') && this.bossesBeaten() >= 3); },
  // has this boss been beaten on that difficulty or harder? Its papers know: one volume for each
  beatenOn(boss, diff) { const k = diffRank(diff); return !!this.d.ach['b_' + boss + (k ? '_' + (k + 1) : '')]; },
  // earned by beating the boss, or given by Unlock everything in the calibration room
  bossCat(boss) { return this.beatenOn(boss, BOSS_CAT_DIFF) || !!this.d.cos.own['skin:' + Object.keys(CAT_SKINS).find(k => CAT_SKINS[k].boss === boss)]; },
  bossesBeaten() { return Object.values(this.d.beaten || {}).filter(n => n > 0).length; },
  // a boss beaten on Graduate or harder (or, for older saves, a campaign chapter past I reached there)
  bossOnGraduate() { const g = diffRank('graduate'), B = this.d.bossOn || {}; return DIFF_IDS.some(id => diffRank(id) >= g && (B[id] || (this.d.reached[id] || 1) >= 2 || this.d.cleared[id])); },
  diffLocked(id) { return !!DIFFS[id].locked && !this.unlocked('nobel'); },
  bestScore() { let m = 0; for (const k in this.d.rec) m = Math.max(m, this.d.rec[k].score || 0); return m; },
  award(n) { n = Math.max(0, Math.round(n)); this.d.cites += n; this.d.life.citesEarned += n; return n; },
  // medals: only for mastery, and each reason pays once (key, see Medals below)
  medal(key, why) { return this.medalNote(Game.counts() ? Medals.give(key) : 0, why); },
  medalNote(n, why) {
    if (!n) return 0;
    Game.stats.medals = (Game.stats.medals || 0) + n;
    UI.note(n > 1 ? n + ' medals' : 'Medal', why, 5200, { sfx: 'medal' });
    if (this.d.life.medalsEarned >= 10) Ach.unlock('decorated');
    this.write(); return n;
  },
  // tells the player about medals paid for the past, once the title page can be seen
  settled() { if (this.owed > 0) { UI.note(this.owed + (this.owed === 1 ? ' medal' : ' medals'), 'For what you have already done, and looks cost less now. The cabinet shows what else pays.', 7000); this.write(); UI.refreshTitle(); } this.owed = 0; },
  achCount() { return Object.keys(this.d.ach).filter(k => ACH_BY[k]).length; },
  exportCode() { return Codes.pack(JSON.stringify(this.d)); },
  // read a code without touching the current save; returns { d } or { why }
  decode(code) {
    const raw = String(code || '').replace(/\s+/g, '').toUpperCase(); let d;
    if (!raw) return { why: 'The box is empty. Paste a save code first.' };
    if (/^QCAT[1-4]-/.test(raw)) return { why: 'That is an old save code, and this version only reads new ones, which start with QCAT5-.' };
    if (!raw.startsWith('QCAT5-')) return { why: 'That is not a save code: it should start with QCAT5-.' };
    try { d = JSON.parse(Codes.unpack(raw)); } catch (e) { return { why: 'That code was changed, damaged or cut short. Copy it again, all of it.' }; }
    const why = this.check(d); return why ? { why } : { d };
  },
  // every field the game reads is checked, so a bad code can never leave a half-broken save behind
  check(d) {
    const obj = x => x && typeof x === 'object' && !Array.isArray(x), num = x => typeof x === 'number' && isFinite(x) && x >= 0;
    if (!obj(d)) return 'That code does not hold a save.';
    if (!(d.v >= 2 && d.v <= 9)) return 'That save is from a version this game does not know.';
    if (!num(d.cites) || (d.medals !== undefined && !num(d.medals))) return 'The citations or medals in that save are not valid numbers.';
    for (const k of ['rec', 'life', 'upg', 'unlock', 'cleared', 'reached', 'ach']) if (d[k] !== undefined && !obj(d[k])) return 'Part of that save (' + k + ') is damaged.';
    if (!obj(d.rec) || !obj(d.life)) return 'That save is missing its records.';
    for (const r of Object.values(d.rec)) if (!obj(r) || !num(r.score || 0) || !num(r.wave || 0)) return 'A record in that save is damaged.';
    for (const [k, v] of Object.entries(d.life)) if (typeof v === 'number' && !num(v)) return 'A lifetime statistic (' + k + ') is not a valid number.';
    for (const [k, v] of Object.entries(d.upg || {})) { const U = UPGRADES.find(u => u.id === k); if (U && (!Number.isInteger(v) || v < 0 || v > U.max)) return 'An upgrade level in that save is out of range.'; }
    for (const v of Object.values(d.reached || {})) if (!num(v)) return 'A chapter number in that save is damaged.';
    if (d.hist !== undefined && !Array.isArray(d.hist)) return 'The run history in that save is damaged.';
    if (d.cos !== undefined && !obj(d.cos)) return 'The cosmetics in that save are damaged.';
    return '';
  },
  // replaces the save, but keeps the old one so the import can be undone
  importCode(code) {
    const r = this.decode(code); if (!r.d) return r;
    const before = JSON.parse(JSON.stringify(this.d));
    try {
      store('save-backup', before);
      store('save', r.d); this.load(); applyLook();
      return { ok: true };
    } catch (e) { this.d = before; this.write(); applyLook(); return { why: 'Something went wrong loading it, so nothing was changed.' }; }
  },
  hasBackup() { return !!store('save-backup'); },
  undoImport() { const b = store('save-backup'); if (!b || this.check(b)) return false; store('save', b); store('save-backup', null); this.load(); applyLook(); return true; },
  reset() { this.d = this.fresh(); this.write(); RunSave.clear(); applyLook(); },
};

// the cosmetic look (skin, palette, cursor) and colour-blind mode, applied to the sprite caches
function applyLook() {
  const c = Save.d ? Save.d.cos : { skin: 'classic', pal: 'default' }, P = Settings.cb && Settings.cb !== 'off' ? null : PALETTES[c.pal]; // a colour-blind mode comes first
  CAT_SKIN = CAT_SKINS[c.skin] ? c.skin : 'classic';
  buildPalette(Settings.cb || 'off', P);
  COLS.cyan = hexStr(COL.hud); COLS.gold = hexStr(COL.hud2); HUDX.tint = P && P.hud ? COL.hud : null;
  const back = P && P.back ? P.back.join() : ''; if (back !== Theme.back) { Theme.back = back; Theme.again(1); }
  applyCursor();
}

// ---------- what pays medals ----------
// Every first pays once on each difficulty. The rows go from High School to Nobel Committee, and the cabinet shows them.
// Payouts are small, a few medals at most, and so are the prices in the cabinet: someone who finishes everything on Postdoc
// and gets a little further can afford all of it (test/medals.mjs adds it up). Nothing pays just for playing, so the daily pays
// nothing of its own, but its waves count towards Endless on Graduate.
const Medals = {
  PAY: {
    boss: [1, 1, 2, 2, 3, 4], // each boss beaten
    clean: [1, 1, 2, 2, 3, 4], // each boss, without being measured once
    clear: [2, 3, 4, 5, 6, 7], // the campaign finished
    rush: [0, 0, 3, 4, 5, 6], // all ten bosses in one Boss rush
    endless: [0, 0, 1, 2, 3, 4], // every tenth wave
    cycle: [0, 0, 1, 1, 2, 2], // every cycle of the Research programme but the third
    programme: [0, 0, 2, 3, 4, 5], // the third cycle, which publishes the paper
  },
  publication: cites => cites < 80 ? 1 : cites < 200 ? 2 : cites < 500 ? 3 : 4,
  // what a reason is worth, read from its key: clear:postdoc, boss:die:nobel, endless:graduate:20, cycle:postdoc:2, ach:rush
  worth(key) {
    const [what, a, b] = key.split(':'), P = this.PAY, at = (row, id) => row[diffRank(id)] || 0;
    if (what === 'ach') return !ACH_BY[a] || a.startsWith('b_') ? 0 : this.publication(ACH_BY[a].cites); // the boss papers: beating the boss pays already
    if (what === 'boss') return at(P.boss, b);
    if (what === 'flawless') return at(P.clean, b);
    return P[what] ? at(P[what], a) : what === 'pb' ? 1 : 0;
  },
  // Version 5 shares this save and pays less for these, so what version 6 adds has a key of its own (with a +)
  inV5(key) { const [what, a] = key.split(':'); return what === 'flawless' || what === 'programme' ? 1 : what === 'clear' ? Math.max(1, diffRank(a)) : 0; },
  parts(key) { const all = this.worth(key), old = Math.min(all, this.inV5(key)); return [[key, old || all], [key + '+', old ? all - old : 0]].filter(p => p[1] > 0); },
  paid(key) { const p = this.parts(key); return p.length > 0 && p.every(([k]) => Save.d.medalKeys[k]); },
  give(key) {
    const d = Save.d; let n = 0;
    for (const [k, m] of this.parts(key)) if (!d.medalKeys[k]) { d.medalKeys[k] = Date.now(); n += m; }
    d.medals += n; d.life.medalsEarned += n; return n;
  },
  // everything a save can prove was done, so nobody has to do it again: older versions paid less, or nothing
  proven(d) {
    const K = Object.keys(d.medalKeys), out = Object.keys(d.ach).map(k => 'ach:' + k).concat(K.filter(k => this.inV5(k) && !k.endsWith('+')), K.filter(k => /^flawless:.*[^+]$/.test(k)).map(k => k.replace('flawless', 'boss')));
    for (const b of BOSS_ORDER) { const on = DIFF_IDS.filter(id => Save.beatenOn(b, id)).pop(); if (on) out.push('boss:' + b + ':' + on); } // its papers say how hard the hardest win was
    for (const id of DIFF_IDS) {
      const rec = v => d.rec[v + ':' + id] || {}, wave = Math.min(1000, Math.max(rec('endless').wave || 0, rec('daily').wave || 0));
      if (d.cleared[id]) out.push('clear:' + id);
      for (let n = 10; n < wave; n += 10) out.push('endless:' + id + ':' + n); // the record is the wave reached, so the one before it was cleared
      if (rec('rush').wave > BOSS_ORDER.length) out.push('rush:' + id);
      if (rec('programme').clears) out.push('cycle:' + id + ':1', 'cycle:' + id + ':2', 'programme:' + id);
    }
    return out;
  },
  // when a save loads: pay what it proves, and give back the difference to anyone who bought looks when they cost more
  settle() {
    const d = Save.d, before = d.medals; for (const id of Ach.standing()) { d.ach[id] = Date.now(); Save.award(ACH_BY[id].cites); }
    for (const k of this.proven(d)) this.give(k);
    let spent = 0; for (const [g, T] of [['skin', CAT_SKINS], ['trail', TRAILS], ['pal', PALETTES], ['cursor', CURSORS]]) for (const k in T) if (d.cos.own && d.cos.own[g + ':' + k]) spent += T[k].cost || 0;
    d.medals = Math.max(d.medals, d.life.medalsEarned - spent); return d.medals - before;
  },
};

const Ach = {
  has(id) { return !!(Save.d && Save.d.ach[id]); },
  // publications about everything done so far, not about one run: the ones the save can already prove and doesn't have yet
  standing() {
    const d = Save.d, T = d.tally, all = id => BOSS_ORDER.every(b => Save.beatenOn(b, id)), wave = v => Math.max(...DIFF_IDS.map(id => (d.rec[v + ':' + id] || {}).wave || 0));
    return Object.entries({
      allgrad: all('graduate'), allpost: all('postdoc'), allrev: all('reviewer2'), allnobel: all('nobel'),
      cleanall: BOSS_ORDER.every(b => DIFF_IDS.some(id => d.medalKeys['flawless:' + b + ':' + id])),
      schools: Object.keys(SCHOOLS).every(k => d.bossSchool && d.bossSchool[k]),
      lawless: LAW_IDS.every(k => T.law[k]), forecast: EVENT_IDS.every(k => T.event[k]),
      endless30: wave('endless') >= 30, endless50: wave('endless') >= 50, daily15: wave('daily') >= 15,
    }).filter(([id, yes]) => yes && !d.ach[id]).map(([id]) => id);
  },
  // also: papers that come with it and share its note (a boss's easier volumes), won: medals already paid that the note should name
  unlock(id, anyMode, also = [], won = 0) {
    if (!Save.d || (!anyMode && !Game.counts())) return false;
    const got = [id, ...also].filter(k => ACH_BY[k] && !Save.d.ach[k]); if (!got.length) return false;
    const a = ACH_BY[got[0]]; let n = 0, m = 0;
    for (const k of got) { Save.d.ach[k] = Date.now(); n += Save.award(ACH_BY[k].cites); m += Medals.give('ach:' + k); }
    if (Game.stats && Game.counts()) { Game.stats.medals = (Game.stats.medals || 0) + m + won; (Game.stats.pubs || (Game.stats.pubs = [])).push(a.name); }
    Save.write();
    UI.note('Published: ' + a.name, a.desc + ' +' + n + ' citations' + (m + won ? ', +' + (m + won) + (m + won === 1 ? ' medal' : ' medals') : '') + '.', 4200, { sfx: 'ach', pub: { name: a.name, cites: n, medals: m + won } });
    return true;
  },
};
