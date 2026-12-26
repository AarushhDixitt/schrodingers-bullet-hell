#include "meta/flavour.h"
#include "game/game.h"

namespace flavour {
static string pick(std::initializer_list<string> of) { return looks().pick(vector<string>(of)); }
string journal() { return pick({"Phys. Rev. Lett.", "Nature (Physics)", "J. Feline Phys.", "Ann. Box Studies", "Proc. R. Soc. Cats", "Quant. Purr. Rev.", "arXiv (unrefereed)", "Rev. Mod. Mews."}); }
string abstract(const string& boss) {
  static const std::pair<const char*, const char*> LEAD[] = {{"observer", "We report the first experimental evidence that an observer can itself be collapsed."}, {"laplace", "We demonstrate that a sufficiently confused cat violates Laplacian determinism."}, {"maxwell", "We show that Maxwell’s demon can be defeated by making it forget, at a cost of exactly kT ln 2 per bit."},
    {"die", "We find that God does play dice, and that the dice can be shot."}, {"slit", "We report that a cat passed through both slits and then came back for the gun."}, {"threebody", "We present a closed-form solution to the three-body problem: shoot all three."}, {"oscillator", "We drive a harmonic oscillator to its ground state, permanently."},
    {"cyclotron", "We demonstrate that a cyclotron cannot accelerate a particle that refuses to stay in one place."}, {"bell", "We report a loophole-free violation of the CHSH inequality by a cat, with S = 2√2 within error."}, {"apparatus", "We open the box. The cat is alive. We consider the matter closed."}};
  string lead = "We report a result."; for (auto& [id, text] : LEAD) if (boss == id) lead = text; auto& S = game.stats; int n = S.maxCats;
  return lead + str(" The subject reached %d simultaneous position%s and survived %d measurement%s with combined odds of %s. ", n, n == 1 ? "" : "s", S.survived, S.survived == 1 ? "" : "s", fmtOdds(S.log10p).c_str()) +
    pick({"Results were not reproducible.", "Reviewer 2 remains unconvinced.", "Further funding is requested.", "No cats were harmed in this timeline.", "The authors declare a conflict of interest: they are the cat.", "Error bars have been omitted for morale."}) + " (" + fmtTime(S.time) + " in the box.)";
}
string title(bool won) {
  auto& S = game.stats; static const std::pair<const char*, const char*> HOW[] = {{"bullet", "Projective Measurement"}, {"laser", "Coherent Light"}, {"spaghettified", "Spaghettification"}, {"poison", "Cyanide"}, {"annihilation", "Antimatter"}, {"gravitational wave", "Spacetime Ripples"}}; string how = "Peer Review", w = std::to_string(game.wave), n = std::to_string(S.maxCats); for (auto& [id, text] : HOW) if (S.lastCause == id) how = text; if (enemies::isBody(S.lastCause)) how = "Inelastic Scattering";
  if (won) return pick({"The Box Is Open: Evidence for a Living Cat After " + fmtTime(S.time), "On the Survival of a Feline Through Ten Experiments", "Observation of a Macroscopic Cat in " + n + " Places at Once, and Other Results"});
  return pick({"On the " + how + " of Felines in Wave " + w, "A Null Result: " + how + " Is Bad for Cats", "Toward a Theory of " + how + ", as Experienced by a Cat", n + " Cats, One Outcome: " + how + " in Wave " + w, "Why the Cat Died (Wave " + w + "): A " + how + " Study"});
}
}
