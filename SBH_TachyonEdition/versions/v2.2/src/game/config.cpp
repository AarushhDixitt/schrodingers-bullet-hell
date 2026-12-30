#include "game/config.h"
#include "core/files.h"

Tuning cfg;

const char* roman(int n) { static const char* r[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"}; return n > 0 && n <= 12 ? r[n] : ""; }

namespace config {
vector<Difficulty> difficulties; vector<Chapter> chapters; vector<Wave1> campaign;

namespace {
struct Slot { const char* name; double* to; };
void read(const Json& j, std::initializer_list<Slot> slots) { for (const Slot& s : slots) *s.to = j[s.name].num(); }
}

void load() {
  Json all = files::json("config.json"); const Json& t = all["tuning"];
  auto& p = cfg.player; read(t["player"], {{"speed", &p.speed}, {"grip", &p.grip}, {"focusMul", &p.focusMul}, {"focusSpread", &p.focusSpread}, {"hitR", &p.hitR}, {"drawSize", &p.drawSize}, {"fireRate", &p.fireRate}, {"bulletSpeed", &p.bulletSpeed}, {"bulletLife", &p.bulletLife},
    {"bulletDmg", &p.bulletDmg}, {"maxQubits", &p.maxQubits}, {"maxBoost", &p.maxBoost}, {"invulnAfterHit", &p.invulnAfterHit}, {"invulnDecided", &p.invulnDecided}, {"invulnRespawn", &p.invulnRespawn}, {"splitGrace", &p.splitGrace}});
  auto& c = cfg.coh; read(t["coh"], {{"max", &c.max}, {"regen", &c.regen}, {"regenDelay", &c.regenDelay}, {"splitCost", &c.splitCost}, {"minToSplit", &c.minToSplit}, {"drainBase", &c.drainBase}, {"drainExp", &c.drainExp}, {"envR", &c.envR}, {"envPer", &c.envPer}, {"envMax", &c.envMax}, {"hitCost", &c.hitCost}, {"foldRefund", &c.foldRefund}});
  auto& d = cfg.dash; read(t["dash"], {{"dur", &d.dur}, {"mul", &d.mul}, {"tapDur", &d.tapDur}, {"tapMul", &d.tapMul}, {"tapWin", &d.tapWin}, {"cost", &d.cost}, {"perQ", &d.perQ}, {"cd", &d.cd}, {"soloCd", &d.soloCd}, {"sprintMul", &d.sprintMul}, {"drain", &d.drain}, {"soloDrain", &d.soloDrain}});
  auto& q = cfg.evid; read(t["evid"], {{"need", &q.need}, {"graze", &q.graze}, {"perfect", &q.perfect}});
  auto& f = cfg.fold; read(t["fold"], {{"dur", &f.dur}, {"cd", &f.cd}, {"invulnAfter", &f.invulnAfter}, {"perfectLook", &f.perfectLook}, {"perfectPad", &f.perfectPad}, {"perfectRefund", &f.perfectRefund}, {"perfectBlast", &f.perfectBlast}, {"perfectHit", &f.perfectHit}, {"perfectCd", &f.perfectCd}});
  auto& m = cfg.meas; read(t["meas"], {{"slow", &m.slow}, {"dur", &m.dur}, {"recentSlow", &m.recentSlow}, {"recentDur", &m.recentDur}, {"badDur", &m.badDur}, {"oddsR", &m.oddsR}});
  read(t["decay"], {{"fuse", &cfg.decay.fuse}, {"dmg", &cfg.decay.dmg}}); read(t["boss"], {{"hp", &cfg.boss.hp}, {"tele", &cfg.boss.tele}, {"armour", &cfg.boss.armour}, {"window", &cfg.boss.window}, {"firstDur", &cfg.boss.firstDur}, {"firstSlow", &cfg.boss.firstSlow}});
  read(t, {{"multStep", &cfg.multStep}, {"multMax", &cfg.multMax}, {"grazeR", &cfg.grazeR}});
  for (int i = 0; i < 9; i++) { cfg.spread[i] = all["spread"][i].num(); cfg.catScale[i] = all["catScale"][i].num(1); }

  difficulties.clear(); const Json& ds = all["difficulties"];
  for (const string& id : ds.keys()) {
    const Json& j = ds[id]; Difficulty x; x.id = id; x.name = j["name"].text(); x.blurb = j["blurb"].text(); x.lives = j["lives"].whole(10); x.col = j["col"].text(); x.noExtra = j["noExtra"].yes(); x.locked = j["locked"].yes();
    read(j, {{"hp", &x.hp}, {"fire", &x.fire}, {"bspd", &x.bspd}, {"espd", &x.espd}, {"boss", &x.boss}, {"drain", &x.drain}, {"tele", &x.tele}, {"gap", &x.gap}, {"hitR", &x.hitR}, {"score", &x.score}, {"cites", &x.cites}});
    difficulties.push_back(x);
  }
  chapters.clear(); int k = 0; for (const Json& j : all["chapters"]) chapters.push_back({j["title"].text(), j["boss"].text(), j["epi"][0].text(), j["epi"][1].text(), all["aims"][k++].text()});
  campaign.clear(); for (const Json& j : all["campaign"]) { Wave1 w; for (const Json& a : j["anom"]) w.laws.push_back(a.text()); w.boss = j["boss"].text(); w.name = j["name"].text(); w.last = j["last"].text(); campaign.push_back(w); }
}
int rank(const string& id) { for (size_t i = 0; i < difficulties.size(); i++) if (difficulties[i].id == id) return int(i); return -1; }
const Difficulty& difficulty(const string& id) { int r = rank(id); return difficulties[size_t(r < 0 ? rank("graduate") : r)]; }
}
