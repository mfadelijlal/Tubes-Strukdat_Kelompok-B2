#pragma once

#include <string>

struct EggEvent {
    std::string type;
    std::string kicker;
    std::string title;
    std::string art;
    std::string message;
    bool hasScene = false;
};

const EggEvent* findEggEvent(const std::string& type);

// nullptr bila bukan kata rahasia.
const char* secretEggType(const std::string& key);

void triggerEgg(const std::string& type);
