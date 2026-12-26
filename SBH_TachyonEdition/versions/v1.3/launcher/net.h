// Fetching things from the internet. Windows does the talking (WinHTTP), so its own certificates and proxy settings count.
#pragma once
#include "core/base.h"
#include <atomic>

namespace net {
struct Answer { int status = 0; string body; bool good() const { return status == 200; } }; // status 0: no connection, or it broke off
struct Watch { std::atomic<double> share{0}; std::atomic<bool> stop{false}; };               // share: how much has arrived, 0 to 1. stop: give up
Answer get(const string& url, Watch* watch = nullptr);
bool there(const string& url);                   // is there something at this address? Without fetching it
}
