// The one-page paper about a run, with what Reviewer 2 wrote on it, and the obituary of a cat that didn't die. All texts are in
// data/text/paper.json, which also explains how a line says when it fits. It is written once, when the run ends.
#pragma once
#include "core/base.h"

namespace paper {
struct Part { string id, head, text; };
struct Sheet { string title, number; vector<string> authors; vector<Part> parts; vector<string> refs, comments; string figure, verdict, last; bool won = false; int hue = 0; }; // last: the last author's former role
extern Sheet sheet;
void write(bool won, const string& title, const string& cat, const string& cause);  // cat: whom it is about; cause: "measured by a laser"
string alive();                                                 // the obituary, withdrawn
}
