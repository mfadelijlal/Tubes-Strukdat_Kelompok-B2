#pragma once

#include <string>
#include <utility>

#include "EggContext.hpp"
#include "UiTheme.hpp"

// Abstract base untuk semua aksi Easter Egg.
// Tidak ada lagi pemilihan efek lewat pencocokan string tipe egg:
// setiap egg adalah class turunan dan dipanggil lewat virtual dispatch.
class EasterEgg {
public:
    EasterEgg(
        std::string kicker,
        std::string title,
        std::string art,
        std::string message,
        bool scene
    )
        : kickerText(std::move(kicker)),
          titleText(std::move(title)),
          artText(std::move(art)),
          messageText(std::move(message)),
          hasSceneFlag(scene) {}

    virtual ~EasterEgg() = default;

    EasterEgg(const EasterEgg&) = delete;
    EasterEgg& operator=(const EasterEgg&) = delete;

    // Dipanggil sekali saat frasa rahasia ditemukan: reset state/timer.
    // Waktu trigger disimpan EggRegistry (activeSince), cukup satu sumber.
    virtual void onTrigger(double now) { (void)now; }

    // Dipanggil setiap frame sebelum render (mis. combo membaca Enter).
    virtual void update(const EggContext& ctx) { (void)ctx; }

    // Menggambar animasi/scene egg. Wajib diimplementasikan tiap subclass.
    virtual void render(const EggContext& ctx) const = 0;

    // Widget tambahan di bawah pesan (tombol Mute, hint combo, dst).
    virtual void drawFooter(const EggContext& ctx, float y) {
        (void)ctx;
        (void)y;
    }

    virtual std::string title() const { return titleText; }
    virtual std::string message() const { return messageText; }

    virtual ImU32 accent() const { return UiColor::green; }
    virtual ImU32 titleColor() const { return UiColor::pink; }
    virtual ImU32 kickerColor() const { return UiColor::green; }
    virtual bool glitchStyle() const { return false; }

    const std::string& kicker() const { return kickerText; }
    const std::string& art() const { return artText; }
    bool hasScene() const { return hasSceneFlag; }

protected:
    std::string kickerText;
    std::string titleText;
    std::string artText;
    std::string messageText;
    bool hasSceneFlag = false;
};
