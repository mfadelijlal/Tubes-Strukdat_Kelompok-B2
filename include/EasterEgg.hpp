#pragma once

class EasterEgg {
public:
    virtual ~EasterEgg() = default;
    virtual void render() const = 0;
};