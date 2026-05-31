#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include <algorithm>
#include <sstream>

#define _USE_MATH_DEFINES
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

// Типы блоков
enum BlockType {
    BLOCK_NORMAL = 0,
    BLOCK_INDESTRUCTIBLE,
    BLOCK_SPEED_BOOST,
    BLOCK_WITH_BONUS
};

// Типы бонусов
enum BonusType {
    BONUS_NONE = -1,
    BONUS_ENLARGE_PADDLE,
    BONUS_SHRINK_PADDLE,
    BONUS_SPEED_UP,
    BONUS_SLOW_DOWN,
    BONUS_STICKY,
    BONUS_EXTRA_LIFE,
    BONUS_RANDOM_TRAJECTORY
};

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

struct Bonus {
    float x, y;
    BonusType type;
    bool active;
    float speedY;
    
    Bonus(float x_, float y_, BonusType t_) 
        : x(x_), y(y_), type(t_), active(true), speedY(2.0f) {}
};

struct Ball {
    float x, y, radius;
    float vx, vy;
    bool stuckToPaddle;
    float baseSpeed;
    
    Ball() : x(WINDOW_WIDTH/2), y(WINDOW_HEIGHT-80), radius(6), 
             vx(3), vy(-4), stuckToPaddle(true), baseSpeed(4) {}
    
    void reset() {
        x = WINDOW_WIDTH/2;
        y = WINDOW_HEIGHT - 80;
        vx = 3;
        vy = -4;
        stuckToPaddle = true;
    }
    
    void speedUp() {
        baseSpeed = min(baseSpeed + 1.0, 12.0);
        float len = sqrt(vx*vx + vy*vy);
        if (len > 0) {
            vx = (vx / len) * baseSpeed;
            vy = (vy / len) * baseSpeed;
        }
    }
    
    void slowDown() {
        baseSpeed = max(baseSpeed - 1.0, 2.0);
        float len = sqrt(vx*vx + vy*vy);
        if (len > 0) {
            vx = (vx / len) * baseSpeed;
            vy = (vy / len) * baseSpeed;
        }
    }
    
    void randomTrajectory() {
        float angle = (rand() % 60 - 30) * 3.14159 / 180.0;
        float len = sqrt(vx*vx + vy*vy);
        float currentAngle = atan2(vy, vx);
        float newAngle = currentAngle + angle;
        vx = cos(newAngle) * len;
        vy = sin(newAngle) * len;
    }
};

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
    Arkanoid() : paddleX(WINDOW_WIDTH/2 - 60), paddleY(WINDOW_HEIGHT - 30),
                 paddleWidth(120), paddleHeight(15), paddleSpeed(8),
                 score(0), lives(3), gameRunning(true), extraLifeActive(false) {
        srand((unsigned)time(nullptr));
        initBlocks();
    }
    
    void initBlocks() {
        float blockWidth = 70;
        float blockHeight = 20;
        float startX = 30;
        float startY = 50;
        
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 10; col++) {
                float x = startX + col * (blockWidth + 5);
                float y = startY + row * (blockHeight + 5);
                
                BlockType type;
                if (row == 0) {
                    type = BLOCK_INDESTRUCTIBLE;
                } else if (row == 1 || row == 2) {
                    type = BLOCK_WITH_BONUS;
                } else if (row == 3 || row == 4) {
                    type = BLOCK_SPEED_BOOST;
                } else {
                    type = BLOCK_NORMAL;
                }
                
                Block block(x, y, blockWidth, blockHeight, type);
                blocks.push_back(block);
            }
        }
    }
    
    void updateBall() {
        if (ball.stuckToPaddle) {
            ball.x = paddleX + paddleWidth/2;
            return;
        }
        
        ball.x += ball.vx;
        ball.y += ball.vy;
        
        // Столкновение со стенами
        if (ball.x - ball.radius <= 0 || ball.x + ball.radius >= WINDOW_WIDTH) {
            ball.vx = -ball.vx;
            ball.x = max(ball.radius, min(WINDOW_WIDTH - ball.radius, ball.x));
        }
        
        if (ball.y - ball.radius <= 0) {
            ball.vy = -ball.vy;
        }
        
        // Проверка попадания вниз
        if (ball.y + ball.radius >= WINDOW_HEIGHT) {
            if (extraLifeActive) {
                extraLifeActive = false;
                ball.vy = -ball.vy;
                ball.y = WINDOW_HEIGHT - ball.radius - 1;
                score += 50;
            } else {
                lives--;
                if (lives <= 0) {
                    gameRunning = false;
                } else {
                    ball.reset();
                }
            }
            return;
        }
        
        // Столкновение с кареткой
        if (ball.y + ball.radius >= paddleY && 
            ball.y - ball.radius <= paddleY + paddleHeight &&
            ball.x + ball.radius >= paddleX && 
            ball.x - ball.radius <= paddleX + paddleWidth) {
            
            float hitPos = (ball.x - paddleX) / paddleWidth;
            float angle = (hitPos - 0.5) * 1.5;
            float speed = sqrt(ball.vx*ball.vx + ball.vy*ball.vy);
            ball.vx = sin(angle) * speed;
            ball.vy = -abs(cos(angle) * speed);
            ball.y = paddleY - ball.radius;
        }
        
        // Столкновение с блоками
        for (auto& block : blocks) {
            if (!block.active) continue;
            
            if (ball.x + ball.radius >= block.x && 
                ball.x - ball.radius <= block.x + block.width &&
                ball.y + ball.radius >= block.y && 
                ball.y - ball.radius <= block.y + block.height) {
                
                float overlapLeft = (ball.x + ball.radius) - block.x;
                float overlapRight = (block.x + block.width) - (ball.x - ball.radius);
                float overlapTop = (ball.y + ball.radius) - block.y;
                float overlapBottom = (block.y + block.height) - (ball.y - ball.radius);
                
                float minOverlap = overlapLeft;
                if (overlapRight < minOverlap) minOverlap = overlapRight;
                if (overlapTop < minOverlap) minOverlap = overlapTop;
                if (overlapBottom < minOverlap) minOverlap = overlapBottom;
                
                if (minOverlap == overlapLeft || minOverlap == overlapRight) {
                    ball.vx = -ball.vx;
                } else {
                    ball.vy = -ball.vy;
                }
                
                if (block.type != BLOCK_INDESTRUCTIBLE) {
                    block.hit();
                    score += 10;
                    
                    if (block.type == BLOCK_SPEED_BOOST) {
                        ball.speedUp();
                    }
                    
                    if (block.type == BLOCK_WITH_BONUS && !block.active) {
                        generateBonus(block.x + block.width/2, block.y);
                    }
                }
                
                break;
            }
        }
        
        // Удаление уничтоженых блоков
        for (int i = blocks.size() - 1; i >= 0; i--) {
            if (!blocks[i].active) {
                blocks.erase(blocks.begin() + i);
            }
        }
    }
    
    void generateBonus(float x, float y) {
        BonusType type = (BonusType)(rand() % 7);
        bonuses.push_back(Bonus(x, y, type));
    }
    
    void updateBonuses() {
        for (int i = 0; i < bonuses.size(); i++) {
            if (!bonuses[i].active) continue;
            
            bonuses[i].y += bonuses[i].speedY;
            
            if (bonuses[i].y + 10 >= paddleY && bonuses[i].y <= paddleY + paddleHeight &&
                bonuses[i].x + 10 >= paddleX && bonuses[i].x <= paddleX + paddleWidth) {
                
                applyBonus(bonuses[i].type);
                bonuses[i].active = false;
            }
            
            if (bonuses[i].y > WINDOW_HEIGHT) {
                bonuses[i].active = false;
            }
        }
        
        for (int i = bonuses.size() - 1; i >= 0; i--) {
            if (!bonuses[i].active) {
                bonuses.erase(bonuses.begin() + i);
            }
        }
    }
    
    void applyBonus(BonusType type) {
        switch(type) {
            case BONUS_ENLARGE_PADDLE:
                paddleWidth = min(paddleWidth + 30, 250.0);
                break;
            case BONUS_SHRINK_PADDLE:
                paddleWidth = max(paddleWidth - 30, 60.0);
                break;
            case BONUS_SPEED_UP:
                ball.speedUp();
                break;
            case BONUS_SLOW_DOWN:
                ball.slowDown();
                break;
            case BONUS_STICKY:
                ball.stuckToPaddle = true;
                break;
            case BONUS_EXTRA_LIFE:
                extraLifeActive = true;
                break;
            case BONUS_RANDOM_TRAJECTORY:
                ball.randomTrajectory();
                break;
            default:
                break;
        }
        score += 20;
    }
    
    void handleInput() {
        if (GetAsyncKeyState(VK_LEFT) & 32768) {
            paddleX -= paddleSpeed;
        }
        if (GetAsyncKeyState(VK_RIGHT) & 32768) {
            paddleX += paddleSpeed;
        }
        if (GetAsyncKeyState(VK_SPACE) & 32768) {
            if (ball.stuckToPaddle) {
                ball.stuckToPaddle = false;
            }
        }
        
        paddleX = max(0.0, min(WINDOW_WIDTH - paddleWidth, paddleX));
    }
    
    void drawRect(float x, float y, float w, float h, float r, float g, float b) {
        glColor3f(r, g, b);
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();
    }
    
    void drawBlock(const Block& block) {
        if (!block.active) return;
        
        switch(block.type) {
            case BLOCK_NORMAL:
                drawRect(block.x, block.y, block.width, block.height, 0.2, 0.6, 0.2);
                break;
            case BLOCK_INDESTRUCTIBLE:
                drawRect(block.x, block.y, block.width, block.height, 0.5, 0.5, 0.5);
                break;
            case BLOCK_SPEED_BOOST:
                drawRect(block.x, block.y, block.width, block.height, 1.0, 0.8, 0.0);
                break;
            case BLOCK_WITH_BONUS:
                drawRect(block.x, block.y, block.width, block.height, 0.0, 0.5, 0.8);
                break;
        }
        
        if (block.type != BLOCK_INDESTRUCTIBLE && block.health > 1) {
            glColor3f(1.0, 1.0, 1.0);
            glLineWidth(1.0);
            glBegin(GL_LINE_LOOP);
            glVertex2f(block.x + 5, block.y + 5);
            glVertex2f(block.x + block.width - 5, block.y + 5);
            glVertex2f(block.x + block.width - 5, block.y + block.height - 5);
            glVertex2f(block.x + 5, block.y + block.height - 5);
            glEnd();
        }
    }
    
    void drawBonus(const Bonus& bonus) {
        if (!bonus.active) return;
        
        switch(bonus.type) {
            case BONUS_ENLARGE_PADDLE:
                drawRect(bonus.x, bonus.y, 10, 10, 0.0, 1.0, 0.0);
                break;
            case BONUS_SHRINK_PADDLE:
                drawRect(bonus.x, bonus.y, 10, 10, 1.0, 0.0, 0.0);
                break;
            case BONUS_SPEED_UP:
                drawRect(bonus.x, bonus.y, 10, 10, 1.0, 1.0, 0.0);
                break;
            case BONUS_SLOW_DOWN:
                drawRect(bonus.x, bonus.y, 10, 10, 0.0, 0.0, 1.0);
                break;
            case BONUS_STICKY:
                drawRect(bonus.x, bonus.y, 10, 10, 1.0, 0.5, 0.0);
                break;
            case BONUS_EXTRA_LIFE:
                drawRect(bonus.x, bonus.y, 10, 10, 1.0, 0.0, 1.0);
                break;
            case BONUS_RANDOM_TRAJECTORY:
                drawRect(bonus.x, bonus.y, 10, 10, 0.0, 1.0, 1.0);
                break;
            default:
                break;
        }
    }
    
    void drawBall() {
        glColor3f(1.0, 1.0, 1.0);
        glBegin(GL_TRIANGLE_FAN);
        for (int i = 0; i <= 360; i += 20) {
            float rad = i * 3.14159 / 180.0;
            glVertex2f(ball.x + cos(rad) * ball.radius, 
                       ball.y + sin(rad) * ball.radius);
        }
        glEnd();
    }
    
    void drawPaddle() {
        drawRect(paddleX, paddleY, paddleWidth, paddleHeight, 0.3, 0.5, 0.8);
        
        if (extraLifeActive) {
            drawRect(paddleX, paddleY - 20, paddleWidth, 5, 1.0, 0.0, 1.0);
        }
    }
    
    void render() {
        glClear(GL_COLOR_BUFFER_BIT);
        
        drawPaddle();
        drawBall();
        
        for (const auto& block : blocks) {
            drawBlock(block);
        }
        
        for (const auto& bonus : bonuses) {
            drawBonus(bonus);
        }
        
        // Обновление заголовка со статистикой
        std::wstringstream wss;
        wss << L"Arkanoid | Score: " << score 
            << L" | Lives: " << lives 
            << L" | Blocks: " << blocks.size();
        SetWindowTextW(hwnd, wss.str().c_str());
        
        SwapBuffers(hdc);
    }
    
    void gameLoop() {
        while (gameRunning) {
            handleInput();
            updateBonuses();
            updateBall();
            
            render();
            
            if (blocks.empty()) {
                MessageBoxW(hwnd, L"You win! Great job!", L"Congratulations", MB_OK);
                gameRunning = false;
            }
            
            Sleep(10);
        }
        
        std::wstring finalMsg = L"Game Over!\nFinal Score: " + std::to_wstring(score);
        MessageBoxW(hwnd, finalMsg.c_str(), L"Game Over", MB_OK);
    }
    
    void initOpenGL() {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluOrtho2D(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0);
        glMatrixMode(GL_MODELVIEW);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    
    void createWindow() {
        WNDCLASSEXW wc = {0};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc = DefWindowProcW;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"ArkanoidWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        
        RegisterClassExW(&wc);
        
        hwnd = CreateWindowExW(0, wc.lpszClassName, L"Arkanoid",
                               WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                               100, 100, WINDOW_WIDTH, WINDOW_HEIGHT,
                               nullptr, nullptr, wc.hInstance, nullptr);
        
        hdc = GetDC(hwnd);
        
        PIXELFORMATDESCRIPTOR pfd = {
            sizeof(PIXELFORMATDESCRIPTOR), 1,
            PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
            PFD_TYPE_RGBA, 32, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 16, 0, 0, PFD_MAIN_PLANE, 0, 0, 0, 0
        };
        
        int pixelFormat = ChoosePixelFormat(hdc, &pfd);
        SetPixelFormat(hdc, pixelFormat, &pfd);
        
        hrc = wglCreateContext(hdc);
        wglMakeCurrent(hdc, hrc);
        
        initOpenGL();
    }
    
    void run() {
        createWindow();
        
        MessageBoxW(hwnd, 
                   L"=== ARKANOID GAME ===\n\n"
                   L"Controls:\n"
                   L"LEFT/RIGHT arrows - Move paddle\n"
                   L"SPACE - Launch ball\n\n"
                   L"Block types:\n"
                   L"Green - Normal block\n"
                   L"Gray - Indestructible\n"
                   L"Yellow - Speed boost\n"
                   L"Blue - Contains bonus\n\n"
                   L"Bonuses:\n"
                   L"Green + - Enlarge paddle\n"
                   L"Red - - Shrink paddle\n"
                   L"Yellow - Speed up ball\n"
                   L"Blue - Slow down ball\n"
                   L"Orange - Sticky paddle\n"
                   L"Purple - Extra life (one-time floor)\n"
                   L"Cyan - Random trajectory\n\n"
                   L"Click OK to start!",
                   L"Arkanoid", MB_OK);
        
        gameLoop();
        
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(hrc);
        ReleaseDC(hwnd, hdc);
        DestroyWindow(hwnd);
    }
};

int main() {
    Arkanoid game;
    game.run();
    return 0;
}