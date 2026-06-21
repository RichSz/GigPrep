#pragma once
#include <vector>
#include <string>
#include "../models/Gig.h"

class GigStore {
public:
    GigStore();
    void load();
    void save() const;

    std::vector<Gig>& gigs();
    const std::vector<Gig>& gigs() const;

    void addGig(const Gig& g);
    void updateGig(const Gig& g);
    void removeGig(const std::string& id);

private:
    std::string dataPath() const;
    std::vector<Gig> m_gigs;
};
