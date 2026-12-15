#pragma once

#include <string>
#include <utility>

#include "EggContext.hpp"
#include "UiTheme.hpp"


class EasterEgg {
public:
    EasterEgg(
        std::string kicker,
        std::string title,
        std::string message
    )
        : kickerText(std::move(kicker)),
          titleText(std::move(title)),
          messageText(std::move(message)) {}

    virtual ~EasterEgg() = default;

    EasterEgg(const EasterEgg&) = delete;
    EasterEgg& operator=(const EasterEgg&) = delete;

   
    virtual void onTrigger(double now) { (void)now; }

    virtual void update(const EggContext& ctx) { (void)ctx; }

    virtual void render(const EggContext& ctx) const = 0;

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

protected:
    std::string kickerText;
    std::string titleText;
    std::string messageText;
};
