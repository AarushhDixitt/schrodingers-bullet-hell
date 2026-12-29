// The grant office: upgrades that last, paid for in citations. The list is in data/, what each one does in meta/mods.cpp.
#include "meta/mods.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "screens/screens.h"
#include "sound/sound.h"

namespace screens::grants {
static void refresh();
static void buy(const Grant& g) {
  Json& S = save::d; int l = save::grant(g.id.c_str()); if (l >= int(g.cost.size()) || S["cites"].num() < g.cost[size_t(l)]) return;
  S["cites"] = S["cites"].num() - g.cost[size_t(l)]; S["upg"][g.id] = l + 1; save::write(); sfx("power"); if (l + 1 >= int(g.cost.size())) papers::unlock("maxed", true); refresh(); if (Node* b = need("upgs").find("#g-" + g.id)) page::focus(b);
}
static void refund() {
  int back = 0; for (auto& g : run::grants()) for (int k = 0; k < save::grant(g.id.c_str()); k++) back += g.cost[size_t(k)];
  save::d["cites"] = save::d["cites"].num() + back; save::d["upg"] = Json::object(); save::write(); toast("Refunded " + fmtInt(back) + " citations."); refresh();
}
static void refresh() {
  double have = save::d["cites"].num(); need("cites-bal").say(fmtInt(have)); need("use-upg2").checked = save::d["useUpg"].yes(); bool waits = runsave::any(); need("use-upg2-t").say(waits ? "Grants locked until your run ends" : "Use grants in runs"); if (waits) need("use-upg2").set("disabled"); else need("use-upg2").drop("disabled"); Node& list = need("upgs").clear();
  for (auto& g : run::grants()) {
    int l = save::grant(g.id.c_str()), most = int(g.cost.size()); bool full = l >= most; string pips; for (int k = 0; k < most; k++) pips += k < l ? "<i class=\"on\"></i>" : "<i></i>";
    Made c = el("div", "ucard", "<div class=\"ic\">" + safe(g.icon) + "</div><h4>" + safe(g.name) + "</h4><p>" + safe(l ? (full ? "Maxed: " : "Now: ") + g.now(l) : g.step) + (l && !full ? "<span class=\"unext\"> Next level: " + safe(g.now(l + 1)) + "</span>" : "") + "</p><div class=\"row\"><div class=\"pips\">" + pips + "</div><button class=\"buy\"></button></div>");
    Node& b = *c->find(".buy"); b.id = "g-" + g.id; b.say(full ? "Fully funded" : "Fund · " + fmtInt(g.cost[size_t(l)])); if (!full) withIcon(b, "cite"); if (full || have < g.cost[size_t(l)]) b.set("disabled"); b.on([&g] { buy(g); }); list.add(std::move(c));
  }
}
void open(const string& from) { show("scr-grants", from); refresh(); page::focus(&need("b-grants-back")); }
void start() {
  click("b-grants", [] { open("scr-title"); }); click("b-over-grants", [] { open("scr-over"); }); click("b-grants-back", [] { hide("scr-grants"); }); click("b-refund", [] { twice(need("b-refund"), "Click again to refund", refund); }); need("use-upg2").input = [] { save::d["useUpg"] = need("use-upg2").checked; save::soon(); };
}
}
