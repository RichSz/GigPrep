#pragma once
#include <string>
#include <vector>
#include "Task.h"

struct Gig {
    std::string id;        // UUID string
    std::string name;
    std::string venue;
    std::string dateTime;  // ISO 8601: "YYYY-MM-DDTHH:MM"
    int travelMinutes = 0;
    std::vector<Task> tasks;
};
