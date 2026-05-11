#include "raylib.h"
#include <vector>
#include <string>
using namespace std;

const int SCREEN_W = 960;
const int SCREEN_H = 640;
float iFrameTimer = 0.0f;
struct Pickup {
    Rectangle rect;
    bool      collected;
    string    label;
    int       value;
};

struct Door {
    Rectangle rect;
    bool      isOpen;
    string    destination;
};

struct Enemy {
    Rectangle rect;
    float     speed;
    float     dirX;
    int       damage;
    bool      alive;
};


int main() {
    InitWindow(SCREEN_W, SCREEN_H, "Dungeon Crawler");
    SetTargetFPS(60);
    Enemy patrol = {{500.0f, 300.0f, 36.0f, 48.0f}, 120.0f, 1.0f, 10, true};


    Rectangle player   = {100.0f, 300.0f, 32.0f, 48.0f};
    float     speed    = 200.0f;
    int       hp       = 100;
    int       maxHP    = 100;
    int       gold     = 0;

    Texture2D heroTex    = LoadTexture("assets/hero.png");
    int   frameWidth     = 32;
    int   frameHeight    = 48;
    int   totalFrames    = 4;
    int   currentFrame   = 0;
    float frameTimer     = 0.0f;
    float frameSpeed     = 0.12f;
    bool  facingRight    = true;
    bool  moving         = false;

    vector<Rectangle> walls = {
        {0,   0,   SCREEN_W, 40},
        {0,   SCREEN_H - 40, SCREEN_W, 40},
        {0,   0,   40, SCREEN_H},
        {SCREEN_W - 40, 0, 40, SCREEN_H},
        {200, 150, 20,  200},
        {740, 150, 20,  200},
        {350, 400, 260, 20},
    };

    vector<Pickup> pickups = {
        {{500, 200, 20, 20}, false, "Gold",   15},
        {{300, 480, 20, 20}, false, "Gold",   10},
        {{680, 480, 20, 20}, false, "Potion", 0},
    };

    Door exitDoor = {{440, 0, 80, 40}, false, "Room 2"};

    string message    = "";
    float  msgTimer   = 0.0f;

    while (!WindowShouldClose()) {
        float delta = GetFrameTime();

        moving = false;

        float prevX = player.x;
        float prevY = player.y;

        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) { player.x += speed * delta; facingRight = true;  moving = true; }
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  { player.x -= speed * delta; facingRight = false; moving = true; }

        for (Rectangle &w : walls)
            if (CheckCollisionRecs(player, w)) { player.x = prevX; break; }

        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  { player.y += speed * delta; moving = true; }
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    { player.y -= speed * delta; moving = true; }

        for (Rectangle &w : walls)
            if (CheckCollisionRecs(player, w)) { player.y = prevY; break; }

        if (moving) {
            frameTimer += delta;
            if (frameTimer >= frameSpeed) {
                frameTimer = 0.0f;
                currentFrame = (currentFrame + 1) % totalFrames;
            }
        } else {
            currentFrame = 0;
            frameTimer   = 0.0f;
        }

        if (msgTimer > 0) msgTimer -= delta;

        for (Pickup &p : pickups) {
            if (!p.collected && CheckCollisionRecs(player, p.rect)) {
                p.collected = true;
                if (p.label == "Gold") {
                    gold += p.value;
                    message  = "+" + to_string(p.value) + " Gold!";
                } else if (p.label == "Potion") {
                    hp = min(hp + 30, maxHP);
                    message  = "Potion! +30 HP";
                }
                msgTimer = 2.0f;
            }
        }
        bool allGoldCollected = true;
        for (Pickup &p : pickups)
            if (!p.collected && p.label == "Gold") allGoldCollected = false;

        exitDoor.isOpen = allGoldCollected;

        if (exitDoor.isOpen && CheckCollisionRecs(player, exitDoor.rect)) {
            message  = "Level Complete!";
            msgTimer = 999.0f;
        }

        if (patrol.alive) {
            patrol.rect.x += patrol.speed * patrol.dirX * delta;

            // Reverse at room boundaries
            if (patrol.rect.x < 60)              patrol.dirX =  1.0f;
            if (patrol.rect.x > SCREEN_W - 100)  patrol.dirX = -1.0f;

            for (Rectangle &w : walls)
                if (CheckCollisionRecs(patrol.rect, w)) { patrol.dirX *= -1.0f; break; }
        }

        if (iFrameTimer > 0) iFrameTimer -= delta;

        if (patrol.alive && iFrameTimer <= 0 && CheckCollisionRecs(player, patrol.rect)) {
            hp -= patrol.damage;
            if (hp < 0) hp = 0;
            iFrameTimer = 1.2f;
            message  = "-" + to_string(patrol.damage) + " HP!";
            msgTimer = 1.0f;
        }

        // Player death
        if (hp <= 0) {
            message  = "You died...";
            msgTimer = 999.0f;
        }

        BeginDrawing();

        if (patrol.alive) {
            DrawRectangleRec(patrol.rect, {180, 40, 40, 255});
            DrawRectangleLinesEx(patrol.rect, 1, RED);
            DrawText("!", (int)patrol.rect.x + 12, (int)patrol.rect.y - 18, 22, RED);
        }


        ClearBackground({20, 12, 8, 255});


        for (Rectangle &w : walls)
            DrawRectangleRec(w, DARKGRAY);

        Rectangle srcRect = {
            (float)(currentFrame * frameWidth),
            0.0f,
            facingRight ? (float)frameWidth : -(float)frameWidth,
            (float)frameHeight
        };
        if (iFrameTimer <= 0 || (int)(iFrameTimer * 10) % 2 == 0) {
            DrawTextureRec(heroTex, srcRect, {player.x, player.y}, WHITE);
        }

        // Debug: outline player bounding box (remove before final submit)
        DrawRectangleLinesEx(player, 1, {255, 255, 0, 100});

        for (Pickup &p : pickups) {
            if (!p.collected) {
                Color c = (p.label == "Gold") ? GOLD : GREEN;
                DrawCircle((int)p.rect.x + 10, (int)p.rect.y + 10, 10, c);
                DrawText(p.label.c_str(), (int)p.rect.x - 8, (int)p.rect.y - 16, 14, WHITE);
            }
        }

        if (msgTimer > 0)
            DrawText(message.c_str(), (int)player.x - 20, (int)player.y - 30, 20, YELLOW);


        Color doorColor = exitDoor.isOpen ? Color{60, 180, 60, 255} : Color{100, 60, 60, 255};
        DrawRectangleRec(exitDoor.rect, doorColor);
        DrawText(exitDoor.isOpen ? "EXIT" : "LOCKED", (int)exitDoor.rect.x + 8, (int)exitDoor.rect.y + 12, 14, WHITE);


        DrawRectangle(10, 8, 200, 22, DARKGRAY);
        int hpBarW = (int)(200.0f * hp / maxHP);

        Color hpColor = (hp > 50) ? Color{60, 180, 60, 255} : (hp > 25) ? ORANGE : RED;

        DrawRectangle(10, 8, hpBarW, 22, hpColor);
        DrawRectangleLines(10, 8, 200, 22, WHITE);
        DrawText(TextFormat("HP  %d / %d", hp, maxHP), 15, 10, 18, WHITE);

        DrawText(TextFormat("Gold: %d", gold), SCREEN_W - 130, 10, 20, GOLD);

        DrawRectangle(0, SCREEN_H - 30, SCREEN_W, 30, {0, 0, 0, 160});
        DrawText("WASD = move     collect gold to unlock the exit", 220, SCREEN_H - 22, 16, LIGHTGRAY);



        EndDrawing();
    }

    UnloadTexture(heroTex);
    CloseWindow();
    return 0;
}