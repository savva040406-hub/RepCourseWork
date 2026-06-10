#pragma once
#include "Types.h"

struct Bonus {
    float x, y;
    BonusType type;
    bool active;
    float speedY;

    Bonus(float x_, float y_, BonusType t_)
        : x(x_), y(y_), type(t_), active(true), speedY(2.0f) {}
};
