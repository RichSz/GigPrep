#pragma once
#include <windows.h>
#include <set>
#include <string>
#include "../storage/GigStore.h"

class AlertManager {
public:
    AlertManager(GigStore& store, HWND hwnd, NOTIFYICONDATA& nid);
    void tick();  // call every minute from WM_TIMER

private:
    GigStore& m_store;
    HWND m_hwnd;
    NOTIFYICONDATA& m_nid;
    std::set<std::string> m_fired;

    // returns minutes-until for a task start time, or -1 if past
    int minutesUntilStart(const std::string& gigDateTime, int durationMin, int bufferMin) const;
};
