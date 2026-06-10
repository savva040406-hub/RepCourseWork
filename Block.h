#pragma once
#include "Types.h"

struct Block {
    float x, y, width, height;
    BlockType type;
    int health;
    bool active;

    Block(float x_, float y_, float w_, float h_, BlockType t_)
        : x(x_), y(y_), width(w_), height(h_), type(t_), active(true), health(1) {
        if (type == BLOCK_INDESTRUCTIBLE) health = -1;
        else if (type == BLOCK_NORMAL) health = 1;
        else if (type == BLOCK_SPEED_BOOST) health = 2;
        else if (type == BLOCK_WITH_BONUS) health = 3;
    }

    void hit() {
        if (type == BLOCK_INDESTRUCTIBLE) return;
        health--;
        if (health <= 0) active = false;
    }
};
