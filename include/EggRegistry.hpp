#pragma once

#include <string>
#include <vector>

#include "EasterEgg.hpp"

// Satu-satunya pemilik instance EasterEgg.
// Node Red-Black Tree / Hash Map hanya menyimpan pointer non-owning ke sini,
// sehingga satu instance tidak pernah di-delete dua kali.
class EggRegistry {
public:
    EggRegistry() = default;
    ~EggRegistry();

    EggRegistry(const EggRegistry&) = delete;
    EggRegistry& operator=(const EggRegistry&) = delete;

    // Daftarkan frasa -> egg. Egg yang sama boleh dipakai beberapa frasa.
    void add(const std::string& phrase, EasterEgg* egg);

    EasterEgg* find(const std::string& phrase) const;
    bool contains(const std::string& phrase) const;

    // Aktifkan egg yang baru ditemukan dan reset state-nya.
    void trigger(EasterEgg* egg, double now);

    EasterEgg* active() const { return activeEgg; }
    double activeSince() const { return activeAt; }

    // Render egg yang sedang aktif lewat virtual dispatch.
    void render(const EggContext& ctx) const;

private:
    struct Entry {
        std::string phrase;
        EasterEgg* egg;
    };

    std::vector<Entry> entries;
    std::vector<EasterEgg*> owned;
    EasterEgg* activeEgg = nullptr;
    double activeAt = 0.0;
};
