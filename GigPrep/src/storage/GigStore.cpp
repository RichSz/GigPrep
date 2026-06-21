#include "GigStore.h"
#include "../../third_party/json.hpp"
#include <fstream>
#include <shlobj.h>
#include <windows.h>
#include <algorithm>

using json = nlohmann::json;

GigStore::GigStore() { load(); }

std::string GigStore::dataPath() const {
    char path[MAX_PATH];
    SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, path);
    std::string dir = std::string(path) + "\\GigPrep";
    CreateDirectoryA(dir.c_str(), nullptr);
    return dir + "\\gigs.json";
}

void GigStore::load() {
    m_gigs.clear();
    std::ifstream f(dataPath());
    if (!f.is_open()) return;
    try {
        json j = json::parse(f);
        for (auto& jg : j) {
            Gig g;
            g.id           = jg.value("id", "");
            g.name         = jg.value("name", "");
            g.venue        = jg.value("venue", "");
            g.dateTime     = jg.value("dateTime", "");
            g.travelMinutes= jg.value("travelMinutes", 0);
            for (auto& jt : jg.value("tasks", json::array())) {
                Task t;
                t.name            = jt.value("name", "");
                t.durationMinutes = jt.value("durationMinutes", 0);
                t.bufferMinutes   = jt.value("bufferMinutes", 0);
                g.tasks.push_back(t);
            }
            m_gigs.push_back(g);
        }
    } catch (...) {}
}

void GigStore::save() const {
    json j = json::array();
    for (auto& g : m_gigs) {
        json jg;
        jg["id"]            = g.id;
        jg["name"]          = g.name;
        jg["venue"]         = g.venue;
        jg["dateTime"]      = g.dateTime;
        jg["travelMinutes"] = g.travelMinutes;
        jg["tasks"]         = json::array();
        for (auto& t : g.tasks) {
            json jt;
            jt["name"]            = t.name;
            jt["durationMinutes"] = t.durationMinutes;
            jt["bufferMinutes"]   = t.bufferMinutes;
            jg["tasks"].push_back(jt);
        }
        j.push_back(jg);
    }
    std::ofstream f(dataPath());
    f << j.dump(2);
}

std::vector<Gig>& GigStore::gigs() { return m_gigs; }
const std::vector<Gig>& GigStore::gigs() const { return m_gigs; }

void GigStore::addGig(const Gig& g) {
    m_gigs.push_back(g);
    save();
}

void GigStore::updateGig(const Gig& g) {
    for (auto& existing : m_gigs)
        if (existing.id == g.id) { existing = g; break; }
    save();
}

void GigStore::removeGig(const std::string& id) {
    m_gigs.erase(std::remove_if(m_gigs.begin(), m_gigs.end(),
        [&](const Gig& g){ return g.id == id; }), m_gigs.end());
    save();
}
