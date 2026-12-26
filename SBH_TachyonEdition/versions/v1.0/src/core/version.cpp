#include "core/version.h"
const string VERSION = SBH_VERSION, VERSION_NAME = string(VERSION[0] == '0' ? SBH_EDITION " Edition, live v" : SBH_EDITION " Edition v") + VERSION;
