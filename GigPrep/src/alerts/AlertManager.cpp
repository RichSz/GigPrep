#include "AlertManager.h"
#include <ctime>
#include <sstream>
#include <iomanip>

AlertManager::AlertManager(GigStore& store, HWND hwnd, NOTIFYICONDATA& nid)
    : m_store(store), m_hwnd(hwnd), m_nid(nid) {}

static bool parseDateTime(const std::string& s, struct tm& out) {
    // format: YYYY-MM-DDTHH:MM
    if (s.size() < 16) return false;
    std::istringstream ss(s);
    ss >> std::get_time(&out, "%Y-%m-%dT%H:%M");
    return !ss.fail();
}

int AlertManager::minutesUntilStart(const std::string& gigDateTime,
                                     int durationMin, int bufferMin) const {
    struct tm gigTm = {};
    if (!parseDateTime(gigDateTime, gigTm)) return -999;
    time_t gigTime = mktime(&gigTm);
    time_t startTime = gigTime - (durationMin + bufferMin) * 60;
    time_t now = time(nullptr);
    int diff = (int)((startTime - now) / 60);
    return diff;
}

void AlertManager::tick() {
    time_t now = time(nullptr);
    struct tm nowTm;
    localtime_s(&nowTm, &now);
    char dateBuf[16];
    strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", &nowTm);

    for (auto& gig : m_store.gigs()) {
        // check travel task
        if (gig.travelMinutes > 0) {
            std::string key = gig.id + "__travel__" + dateBuf;
            if (!m_fired.count(key)) {
                int mins = minutesUntilStart(gig.dateTime, gig.travelMinutes, 0);
                if (mins >= 0 && mins <= 1) {
                    m_fired.insert(key);
                    std::string msg = "Leave now for: " + gig.name;
                    if (!gig.venue.empty()) msg += " @ " + gig.venue;
                    strncpy_s(m_nid.szInfo, msg.c_str(), 255);
                    strncpy_s(m_nid.szInfoTitle, "GigPrep - Time to Leave!", 63);
                    m_nid.uFlags |= NIF_INFO;
                    m_nid.dwInfoFlags = NIIF_INFO;
                    Shell_NotifyIconA(NIM_MODIFY, &m_nid);
                }
            }
        }
        // check each task
        for (auto& task : gig.tasks) {
            std::string key = gig.id + "__" + task.name + "__" + dateBuf;
            if (!m_fired.count(key)) {
                int mins = minutesUntilStart(gig.dateTime, task.durationMinutes, task.bufferMinutes);
                if (mins >= 0 && mins <= 1) {
                    m_fired.insert(key);
                    std::string msg = "Start now: " + task.name + " (for gig: " + gig.name + ")";
                    strncpy_s(m_nid.szInfo, msg.c_str(), 255);
                    strncpy_s(m_nid.szInfoTitle, "GigPrep - Task Time!", 63);
                    m_nid.uFlags |= NIF_INFO;
                    m_nid.dwInfoFlags = NIIF_INFO;
                    Shell_NotifyIconA(NIM_MODIFY, &m_nid);
                }
            }
        }
    }
}
