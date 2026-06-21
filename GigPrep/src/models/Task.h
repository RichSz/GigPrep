#pragma once
#include <string>

struct Task {
    std::string name;
    int durationMinutes = 0;
    int bufferMinutes   = 0;
};
