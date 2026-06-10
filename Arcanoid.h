#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <vector>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include "Types.h"
#include "Block.h"
#include "Bonus.h"
#include "Ball.h"

class Arkanoid {
private:
    HDC hdc;
    HGLRC hrc;
    HWND hwnd;

    std::vector<Block> blocks;
    std::vector<Bonus> bonuses;
    Ball ball;

    float paddleX, paddleY, paddleWidth, paddleHeight;
    float paddleSpeed;
    int score;
    int lives;
    bool gameRunning;
    bool extraLifeActive;

public:
    Arkanoid();

    void initBlocks();
    void updateBall();
    void generateBonus(float x, float y);
    void updateBonuses();
    void applyBonus(BonusType type);
    void handleInput();
    void drawRect(float x, float y, float w, float h, float r, float g, float b);
    void drawBlock(const Block& block);
    void drawBonus(const Bonus& bonus);
    void drawBall();
    void drawPaddle();
    void render();
    void gameLoop();
    void initOpenGL();
    void createWindow();
    void run();
};
