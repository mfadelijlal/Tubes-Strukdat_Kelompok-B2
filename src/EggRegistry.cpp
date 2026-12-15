#include "EggRegistry.hpp"

#include <algorithm>

EggRegistry::~EggRegistry() {
    for (EasterEgg* egg : owned)
        delete egg;
}

void EggRegistry::add(const std::string& phrase, EasterEgg* egg) {
    if (!egg || phrase.empty())
        return;

    // Satu instance bisa dipakai beberapa frasa; simpan hanya sekali.
    if (std::find(owned.begin(), owned.end(), egg) == owned.end())
        owned.push_back(egg);

    entries.push_back({phrase, egg});
}

EasterEgg* EggRegistry::find(const std::string& phrase) const {
    for (const Entry& entry : entries) {
        if (entry.phrase == phrase)
            return entry.egg;
    }

    return nullptr;
}

bool EggRegistry::contains(const std::string& phrase) const {
    return find(phrase) != nullptr;
}

void EggRegistry::trigger(EasterEgg* egg, double now) {
    activeEgg = egg;
    activeAt = now;

    if (activeEgg)
        activeEgg->onTrigger(now);
}

void EggRegistry::render(const EggContext& ctx) const {
    if (activeEgg)
        activeEgg->render(ctx);
}
