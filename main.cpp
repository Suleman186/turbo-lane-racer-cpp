#include <windows.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <string>
#include <fstream>

class HighScoreManager {
private:
    int highScore;
    std::string filePath;

public:
    explicit HighScoreManager(const std::string& path = "highscore.txt")
        : highScore(0), filePath(path) {
        load();
    }

    void load() {
        std::ifstream in(filePath);
        int loaded = 0;
        if (in >> loaded && loaded > 0) {
            highScore = loaded;
        }
    }

    void save() const {
        std::ofstream out(filePath, std::ios::trunc);
        if (out.is_open()) {
            out << highScore;
        }
    }

    bool updateIfHigher(int candidateScore) {
        if (candidateScore > highScore) {
            highScore = candidateScore;
            save();
            return true;
        }
        return false;
    }

    int getHighScore() const {
        return highScore;
    }
};

class Car {
protected:
    int x;
    int y;
    int width;
    int height;
    COLORREF bodyColor;
    bool isEnemy;

public:
    Car(int startX, int startY, int w, int h, COLORREF color, bool enemy)
        : x(startX), y(startY), width(w), height(h), bodyColor(color), isEnemy(enemy) {}

    virtual ~Car() = default;

    virtual void update() = 0;

    void draw(HDC hdc, bool boosting = false) const {
        HBRUSH tireBrush = CreateSolidBrush(RGB(18, 18, 20));
        HBRUSH bodyBrush = CreateSolidBrush(bodyColor);
        HBRUSH cabinBrush = CreateSolidBrush(RGB(32, 38, 48));
        HBRUSH lightBrush = CreateSolidBrush(isEnemy ? RGB(255, 70, 70) : RGB(255, 245, 160));
        HPEN pen = CreatePen(PS_SOLID, 2, RGB(15, 15, 18));

        HGDIOBJ oldBrush = SelectObject(hdc, tireBrush);
        HGDIOBJ oldPen = SelectObject(hdc, pen);

        if (!isEnemy && boosting) {
            HBRUSH flameBrush = CreateSolidBrush(RGB(255, 145, 25));
            SelectObject(hdc, flameBrush);
            POINT flame[3] = {
                { x + width / 2 - 10, y + height + 2 },
                { x + width / 2 + 10, y + height + 2 },
                { x + width / 2, y + height + 22 }
            };
            Polygon(hdc, flame, 3);
            DeleteObject(flameBrush);
            SelectObject(hdc, tireBrush);
        }

        int wheelW = 6;
        int wheelH = 14;
        Rectangle(hdc, x - wheelW, y + 10, x, y + 10 + wheelH);
        Rectangle(hdc, x + width, y + 10, x + width + wheelW, y + 10 + wheelH);
        Rectangle(hdc, x - wheelW, y + height - 24, x, y + height - 10);
        Rectangle(hdc, x + width, y + height - 24, x + width + wheelW, y + height - 10);

        SelectObject(hdc, bodyBrush);
        RoundRect(hdc, x, y, x + width, y + height, 10, 10);

        SelectObject(hdc, cabinBrush);
        RoundRect(hdc, x + 6, y + 18, x + width - 6, y + height - 20, 6, 6);

        SelectObject(hdc, lightBrush);
        if (!isEnemy) {
            Rectangle(hdc, x + 5, y + 2, x + 13, y + 7);
            Rectangle(hdc, x + width - 13, y + 2, x + width - 5, y + 7);
        } else {
            Rectangle(hdc, x + 5, y + height - 7, x + 13, y + height - 2);
            Rectangle(hdc, x + width - 13, y + height - 7, x + width - 5, y + height - 2);
        }

        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(tireBrush);
        DeleteObject(bodyBrush);
        DeleteObject(cabinBrush);
        DeleteObject(lightBrush);
        DeleteObject(pen);
    }

    RECT getRect() const {
        return RECT{ x - 4, y, x + width + 4, y + height };
    }

    int getX() const { return x; }
    int getY() const { return y; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
};

class PlayerCar : public Car {
private:
    int minX;
    int maxX;
    int stepX;
    int boostFuel;
    bool boosting;

public:
    PlayerCar(int startX, int startY, int leftLimit, int rightLimit, int laneStep)
        : Car(startX, startY, 44, 78, RGB(225, 45, 45), false),
          minX(leftLimit),
          maxX(rightLimit),
          stepX(laneStep),
          boostFuel(100),
          boosting(false) {}

    void moveLeft() {
        if (x - stepX >= minX) {
            x -= stepX;
        }
    }

    void moveRight() {
        if (x + width + stepX <= maxX) {
            x += stepX;
        }
    }

    void setBoostInput(bool wantsBoost) {
        if (wantsBoost && boostFuel > 4) {
            boosting = true;
        } else if (!wantsBoost || boostFuel <= 0) {
            boosting = false;
        }
    }

    void updateBoost() {
        if (boosting) {
            boostFuel -= 2;
            if (boostFuel <= 0) {
                boostFuel = 0;
                boosting = false;
            }
        } else if (boostFuel < 100) {
            boostFuel += 1;
            if (boostFuel > 100) boostFuel = 100;
        }
    }

    bool isBoosting() const { return boosting; }
    int getBoostFuel() const { return boostFuel; }

    void update() override {
        updateBoost();
    }
};

class EnemyCar : public Car {
private:
    int speed;
    bool scored;

public:
    EnemyCar(int startX, int startY, int spd, COLORREF color)
        : Car(startX, startY, 44, 78, color, true),
          speed(spd),
          scored(false) {}

    void setSpeed(int spd) { speed = spd; }

    void update() override {
        y += speed;
    }

    bool isOffScreen(int windowHeight) const {
        return y > windowHeight + 30;
    }

    bool shouldScore(int playerY) {
        if (!scored && y > playerY) {
            scored = true;
            return true;
        }
        return false;
    }
};

class ConeObstacle {
private:
    int x;
    int y;
    int size;
    int speed;
    bool scored;

public:
    ConeObstacle(int startX, int startY, int spd)
        : x(startX), y(startY), size(22), speed(spd), scored(false) {}

    void setSpeed(int spd) { speed = spd; }

    void update() {
        y += speed;
    }

    void draw(HDC hdc) const {
        HBRUSH coneBrush = CreateSolidBrush(RGB(255, 125, 20));
        HBRUSH stripeBrush = CreateSolidBrush(RGB(245, 245, 245));
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(40, 25, 10));

        HGDIOBJ oldBrush = SelectObject(hdc, coneBrush);
        HGDIOBJ oldPen = SelectObject(hdc, pen);

        POINT tri[3] = {
            { x + size / 2, y },
            { x, y + size },
            { x + size, y + size }
        };
        Polygon(hdc, tri, 3);

        SelectObject(hdc, stripeBrush);
        Rectangle(hdc, x + 5, y + size / 2, x + size - 5, y + size / 2 + 4);

        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(coneBrush);
        DeleteObject(stripeBrush);
        DeleteObject(pen);
    }

    RECT getRect() const {
        return RECT{ x + 2, y + 2, x + size - 2, y + size };
    }

    int getY() const { return y; }

    bool isOffScreen(int windowHeight) const {
        return y > windowHeight + 30;
    }

    bool shouldScore(int playerY) {
        if (!scored && y > playerY) {
            scored = true;
            return true;
        }
        return false;
    }
};

class Road {
private:
    int left;
    int width;
    int height;
    int stripeOffset;
    int scrollSpeed;

public:
    Road(int roadLeft, int roadWidth, int winHeight, int speed)
        : left(roadLeft), width(roadWidth), height(winHeight),
          stripeOffset(0), scrollSpeed(speed) {}

    void setSpeed(int speed) {
        scrollSpeed = speed;
    }

    void update() {
        stripeOffset = (stripeOffset + scrollSpeed) % 80;
        if (stripeOffset < 0) stripeOffset += 80;
    }

    void draw(HDC hdc) const {
        HBRUSH grassBrush = CreateSolidBrush(RGB(40, 120, 58));
        RECT fullRect{ 0, 0, left * 2 + width, height };
        FillRect(hdc, &fullRect, grassBrush);
        DeleteObject(grassBrush);

        HBRUSH roadBrush = CreateSolidBrush(RGB(52, 56, 64));
        HBRUSH edgeBrush = CreateSolidBrush(RGB(235, 235, 235));
        RECT roadRect{ left, 0, left + width, height };
        FillRect(hdc, &roadRect, roadBrush);

        RECT leftBorder{ left - 8, 0, left, height };
        RECT rightBorder{ left + width, 0, left + width + 8, height };
        FillRect(hdc, &leftBorder, edgeBrush);
        FillRect(hdc, &rightBorder, edgeBrush);

        HBRUSH dashBrush = CreateSolidBrush(RGB(245, 205, 65));
        int laneWidth = width / 3;
        for (int lane = 1; lane <= 2; ++lane) {
            int dashX = left + lane * laneWidth - 3;
            for (int y = -80 + stripeOffset; y < height + 80; y += 80) {
                RECT dash{ dashX, y, dashX + 6, y + 40 };
                FillRect(hdc, &dash, dashBrush);
            }
        }

        DeleteObject(roadBrush);
        DeleteObject(edgeBrush);
        DeleteObject(dashBrush);
    }

    int getLeft() const { return left; }
    int getWidth() const { return width; }
};

class RacingGame {
private:
    enum class ScreenState {
        StartMenu,
        Playing,
        GameOver
    };

    static constexpr int WIN_W = 540;
    static constexpr int WIN_H = 720;
    static constexpr int ROAD_W = 270;

    ScreenState state;
    HighScoreManager highScoreMgr;
    Road road;
    PlayerCar player;
    std::vector<EnemyCar> enemies;
    std::vector<ConeObstacle> cones;
    int score;
    int level;
    int spawnCounter;
    bool newHighScoreThisRun;

    int laneCenterX(int laneIndex, int itemWidth) const {
        int laneWidth = ROAD_W / 3;
        return road.getLeft() + laneIndex * laneWidth + (laneWidth - itemWidth) / 2;
    }

    COLORREF randomEnemyColor() const {
        COLORREF palette[4] = {
            RGB(55, 135, 235),
            RGB(240, 175, 35),
            RGB(145, 85, 225),
            RGB(40, 185, 165)
        };
        return palette[std::rand() % 4];
    }

    int currentHazardSpeed() const {
        int baseSpeed = 6 + (level - 1) + (player.isBoosting() ? 5 : 0);
        if (baseSpeed > 20) baseSpeed = 20;
        return baseSpeed;
    }

    void spawnHazard() {
        int lane = std::rand() % 3;
        int spd = currentHazardSpeed();

        if (level >= 2 && (std::rand() % 4 == 0)) {
            cones.emplace_back(laneCenterX(lane, 22), -35, spd);
        } else {
            enemies.emplace_back(laneCenterX(lane, 44), -90, spd, randomEnemyColor());
        }
    }

    void drawBoostBar(HDC hdc) const {
        int barX = 14;
        int barY = 108;
        int barW = 112;
        int barH = 14;

        HBRUSH bgBrush = CreateSolidBrush(RGB(30, 34, 40));
        RECT bgRect{ barX, barY, barX + barW, barY + barH };
        FillRect(hdc, &bgRect, bgBrush);
        DeleteObject(bgBrush);

        int fuel = player.getBoostFuel();
        int fillW = (barW * fuel) / 100;
        COLORREF fillColor = player.isBoosting()
            ? RGB(255, 150, 30)
            : (fuel > 25 ? RGB(55, 200, 115) : RGB(220, 75, 75));

        HBRUSH fillBrush = CreateSolidBrush(fillColor);
        RECT fillRect{ barX, barY, barX + fillW, barY + barH };
        FillRect(hdc, &fillRect, fillBrush);
        DeleteObject(fillBrush);

        HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(230, 235, 240));
        HGDIOBJ oldPen = SelectObject(hdc, borderPen);
        HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, barX, barY, barX + barW, barY + barH);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(borderPen);
    }

    void drawStartMenu(HDC hdc) const {
        HBRUSH overlayBrush = CreateSolidBrush(RGB(18, 22, 28));
        RECT panel{ 75, 150, WIN_W - 75, WIN_H - 170 };
        FillRect(hdc, &panel, overlayBrush);
        DeleteObject(overlayBrush);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 215, 70));
        std::wstring title = L"TURBO LANE RACER";
        TextOutW(hdc, 185, 190, title.c_str(), static_cast<int>(title.size()));

        SetTextColor(hdc, RGB(120, 235, 165));
        std::wstring bestText = L"High Score: " + std::to_wstring(highScoreMgr.getHighScore());
        TextOutW(hdc, 205, 235, bestText.c_str(), static_cast<int>(bestText.size()));

        SetTextColor(hdc, RGB(235, 240, 245));
        std::wstring c1 = L"Steer: Left/Right or A/D";
        std::wstring c2 = L"Boost: Hold Space or Shift";
        std::wstring c3 = L"Dodge cars & cones to level up";
        TextOutW(hdc, 145, 295, c1.c_str(), static_cast<int>(c1.size()));
        TextOutW(hdc, 145, 325, c2.c_str(), static_cast<int>(c2.size()));
        TextOutW(hdc, 145, 355, c3.c_str(), static_cast<int>(c3.size()));

        SetTextColor(hdc, RGB(255, 115, 115));
        std::wstring startPrompt = L"Press ENTER or SPACE to Start";
        TextOutW(hdc, 150, 430, startPrompt.c_str(), static_cast<int>(startPrompt.size()));
    }

    void drawGameOverOverlay(HDC hdc) const {
        HBRUSH overlayBrush = CreateSolidBrush(RGB(22, 18, 20));
        RECT panel{ 90, 235, WIN_W - 90, 445 };
        FillRect(hdc, &panel, overlayBrush);
        DeleteObject(overlayBrush);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 95, 95));
        std::wstring overText = L"CRASH! GAME OVER";
        TextOutW(hdc, 195, 265, overText.c_str(), static_cast<int>(overText.size()));

        SetTextColor(hdc, RGB(255, 255, 255));
        std::wstring finalScoreText = L"Final Score: " + std::to_wstring(score);
        TextOutW(hdc, 205, 305, finalScoreText.c_str(), static_cast<int>(finalScoreText.size()));

        SetTextColor(hdc, newHighScoreThisRun ? RGB(255, 220, 75) : RGB(150, 220, 175));
        std::wstring highText = newHighScoreThisRun
            ? (L"NEW HIGH SCORE: " + std::to_wstring(highScoreMgr.getHighScore()))
            : (L"High Score: " + std::to_wstring(highScoreMgr.getHighScore()));
        TextOutW(hdc, 185, 335, highText.c_str(), static_cast<int>(highText.size()));

        SetTextColor(hdc, RGB(230, 235, 240));
        std::wstring restartText = L"Press R to Restart";
        TextOutW(hdc, 200, 385, restartText.c_str(), static_cast<int>(restartText.size()));
    }

public:
    RacingGame()
        : state(ScreenState::StartMenu),
          highScoreMgr("highscore.txt"),
          road((WIN_W - ROAD_W) / 2, ROAD_W, WIN_H, 7),
          player(laneCenterX(1, 44), WIN_H - 125,
                 road.getLeft(), road.getLeft() + ROAD_W, ROAD_W / 3),
          score(0),
          level(1),
          spawnCounter(0),
          newHighScoreThisRun(false) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
    }

    void startNewRun() {
        enemies.clear();
        cones.clear();
        score = 0;
        level = 1;
        spawnCounter = 0;
        newHighScoreThisRun = false;
        road.setSpeed(7);
        player = PlayerCar(laneCenterX(1, 44), WIN_H - 125,
                           road.getLeft(), road.getLeft() + ROAD_W, ROAD_W / 3);
        state = ScreenState::Playing;
    }

    void handleKeyDown(WPARAM key) {
        if (state == ScreenState::StartMenu) {
            if (key == VK_RETURN || key == VK_SPACE) {
                startNewRun();
            }
            return;
        }

        if (state == ScreenState::GameOver) {
            if (key == 'R') {
                startNewRun();
            }
            return;
        }

        if (key == VK_LEFT || key == 'A') {
            player.moveLeft();
        } else if (key == VK_RIGHT || key == 'D') {
            player.moveRight();
        }
    }

    void tick() {
        if (state != ScreenState::Playing) return;

        bool boostHeld = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0 ||
                         (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        player.setBoostInput(boostHeld);
        player.update();

        level = 1 + (score / 60);
        int roadSpeed = 7 + (level - 1) + (player.isBoosting() ? 7 : 0);
        if (roadSpeed > 22) roadSpeed = 22;
        road.setSpeed(roadSpeed);
        road.update();

        int spawnInterval = 40 - (level - 1) * 3 - (player.isBoosting() ? 6 : 0);
        if (spawnInterval < 14) spawnInterval = 14;

        ++spawnCounter;
        if (spawnCounter >= spawnInterval) {
            spawnCounter = 0;
            spawnHazard();
        }

        int hazardSpd = currentHazardSpeed();
        RECT playerRect = player.getRect();

        for (size_t i = 0; i < enemies.size(); ) {
            enemies[i].setSpeed(hazardSpd);
            enemies[i].update();

            if (enemies[i].shouldScore(player.getY())) {
                score += player.isBoosting() ? 20 : 10;
                if (highScoreMgr.updateIfHigher(score)) {
                    newHighScoreThisRun = true;
                }
            }

            RECT enemyRect = enemies[i].getRect();
            RECT overlap;
            if (IntersectRect(&overlap, &playerRect, &enemyRect)) {
                highScoreMgr.updateIfHigher(score);
                state = ScreenState::GameOver;
                break;
            }

            if (enemies[i].isOffScreen(WIN_H)) {
                enemies.erase(enemies.begin() + static_cast<long>(i));
            } else {
                ++i;
            }
        }

        if (state != ScreenState::Playing) return;

        for (size_t i = 0; i < cones.size(); ) {
            cones[i].setSpeed(hazardSpd);
            cones[i].update();

            if (cones[i].shouldScore(player.getY())) {
                score += player.isBoosting() ? 25 : 15;
                if (highScoreMgr.updateIfHigher(score)) {
                    newHighScoreThisRun = true;
                }
            }

            RECT coneRect = cones[i].getRect();
            RECT overlap;
            if (IntersectRect(&overlap, &playerRect, &coneRect)) {
                highScoreMgr.updateIfHigher(score);
                state = ScreenState::GameOver;
                break;
            }

            if (cones[i].isOffScreen(WIN_H)) {
                cones.erase(cones.begin() + static_cast<long>(i));
            } else {
                ++i;
            }
        }
    }

    void render(HWND hwnd, HDC hdc) const {
        (void)hwnd;
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBitmap = CreateCompatibleBitmap(hdc, WIN_W, WIN_H);
        HGDIOBJ oldBitmap = SelectObject(memDC, memBitmap);

        road.draw(memDC);
        for (const auto& cone : cones) {
            cone.draw(memDC);
        }
        for (const auto& enemy : enemies) {
            enemy.draw(memDC);
        }
        player.draw(memDC, state == ScreenState::Playing && player.isBoosting());

        SetBkMode(memDC, TRANSPARENT);
        SetTextColor(memDC, RGB(255, 255, 255));
        std::wstring scoreText = L"Score: " + std::to_wstring(score);
        std::wstring highText = L"Best: " + std::to_wstring(highScoreMgr.getHighScore());
        std::wstring levelText = L"Level: " + std::to_wstring(level);
        std::wstring boostLabel = L"Boost (Space)";

        TextOutW(memDC, 14, 14, scoreText.c_str(), static_cast<int>(scoreText.size()));
        TextOutW(memDC, 14, 36, highText.c_str(), static_cast<int>(highText.size()));
        TextOutW(memDC, 14, 58, levelText.c_str(), static_cast<int>(levelText.size()));
        TextOutW(memDC, 14, 86, boostLabel.c_str(), static_cast<int>(boostLabel.size()));
        drawBoostBar(memDC);

        if (state == ScreenState::StartMenu) {
            drawStartMenu(memDC);
        } else if (state == ScreenState::GameOver) {
            drawGameOverOverlay(memDC);
        }

        BitBlt(hdc, 0, 0, WIN_W, WIN_H, memDC, 0, 0, SRCCOPY);

        SelectObject(memDC, oldBitmap);
        DeleteObject(memBitmap);
        DeleteDC(memDC);
    }
};

RacingGame g_game;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, 1, 20, nullptr);
        return 0;
    case WM_TIMER:
        g_game.tick();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_KEYDOWN:
        g_game.handleKeyDown(wParam);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        g_game.render(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"OopCarRacingTurbo";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"OOP Car Racing - Start Menu, High Score & Boost",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 540, 720,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
