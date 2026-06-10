#pragma once
#include <windows.h>
#include "Types.h"
#include <cstdlib>
#include <cmath>
#include <algorithm>

struct Ball {
    float x, y, radius;
    float vx, vy;
    bool stuckToPaddle;
    float baseSpeed;

    Ball() : x(WINDOW_WIDTH / 2), y(WINDOW_HEIGHT - 80), radius(6),
        vx(3), vy(-4), stuckToPaddle(true), baseSpeed(4) {}

    void reset() {
        x = WINDOW_WIDTH / 2;
        y = WINDOW_HEIGHT - 80;
        vx = 3;
        vy = -4;
        stuckToPaddle = true;
    }

    void speedUp() {
        baseSpeed = min(baseSpeed + 1.0, 12.0);
        float len = sqrt(vx * vx + vy * vy);
        if (len > 0) {
            vx = (vx / len) * baseSpeed;
            vy = (vy / len) * baseSpeed;
        }
    }

    void slowDown() {
        baseSpeed = max(baseSpeed - 1.0, 2.0);
        float len = sqrt(vx * vx + vy * vy);
        if (len > 0) {
            vx = (vx / len) * baseSpeed;
            vy = (vy / len) * baseSpeed;
        }
    }

    void randomTrajectory() {
        float angle = (rand() % 60 - 30) * 3.14159 / 180.0;
        float len = sqrt(vx * vx + vy * vy);
        float currentAngle = atan2(vy, vx);
        float newAngle = currentAngle + angle;
        vx = cos(newAngle) * len;
        vy = sin(newAngle) * len;
    }
};
