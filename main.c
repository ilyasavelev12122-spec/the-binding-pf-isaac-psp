#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

PSP_MODULE_INFO("IsaacPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

typedef struct { float x, y; int hp; int lastShot; } Player;
typedef struct { float x, y; int hp; int lastHit; } Enemy;
typedef struct { float x, y, dx, dy; int life; } Bullet;

Player player = { 240, 136, 6, 0 }; // 6 HP (3 сердечка по 2 половинки)
Enemy enemies[3] = { {100, 100, 1, 0}, {380, 200, 1, 0}, {240, 50, 1, 0} };
Bullet bullets[30];
int bulletCount = 0;

int room[31][59];

void generateRoom() {
    for (int y = 0; y < 31; y++) {
        for (int x = 0; x < 59; x++) {
            if (x == 0 || x == 58 || y == 0 || y == 30) room[y][x] = 1;
            else room[y][x] = 0;
        }
    }
}

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Рисуем пиксельный круг (для врагов)
void drawCircle(int cx, int cy, int radius, unsigned int color) {
    for (int y = -radius; y <= radius; y++) {
        for (int x = -radius; x <= radius; x++) {
            if (x*x + y*y <= radius*radius) {
                int px = cx + x;
                int py = cy + y;
                if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                    frameBuffer[py * BUF_WIDTH + px] = color;
                }
            }
        }
    }
}

// Рисуем пиксельного человечка (Айзек)
void drawIsaac(int cx, int cy) {
    // Тело (телесный цвет)
    drawCircle(cx, cy + 2, 6, 0xFFF5CBA7); 
    // Голова (светлее)
    drawCircle(cx, cy - 4, 5, 0xFFFFE0B2);
    // Глаза (черные)
    drawRect(cx - 3, cy - 6, 2, 2, 0xFF000000);
    drawRect(cx + 2, cy - 6, 2, 2, 0xFF000000);
}

int checkCollision(float x, float y) {
    int cx = (int)(x / 8);
    int cy = (int)(y / 8);
    if (cx < 0 || cx >= 59 || cy < 0 || cy >= 31) return 1;
    if (room[cy][cx] == 1) return 1;
    return 0;
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    generateRoom();
    
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка экрана
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A1A2E;

        // 1. Движение (Стик)
        float moveX = 0, moveY = 0;
        if (pad.Lx < 64) moveX = -3.0f;
        if (pad.Lx > 192) moveX = 3.0f;
        if (pad.Ly < 64) moveY = -3.0f;
        if (pad.Ly > 192) moveY = 3.0f;

        if (!checkCollision(player.x + moveX, player.y)) player.x += moveX;
        if (!checkCollision(player.x, player.y + moveY)) player.y += moveY;

        // 2. Стрельба по кнопкам
        float shotDx = 0, shotDy = 0;
        int wantShoot = 0;
        if (pad.Buttons & PSP_CTRL_TRIANGLE) { shotDy = -7.0f; wantShoot = 1; } // Вверх
        if (pad.Buttons & PSP_CTRL_CROSS)    { shotDy = 7.0f;  wantShoot = 1; } // Вниз
        if (pad.Buttons & PSP_CTRL_SQUARE)   { shotDx = -7.0f; wantShoot = 1; } // Влево
        if (pad.Buttons & PSP_CTRL_CIRCLE)   { shotDx = 7.0f;  wantShoot = 1; } // Вправо

        if (wantShoot && player.lastShot <= 0 && bulletCount < 30) {
            bullets[bulletCount].x = player.x;
            bullets[bulletCount].y = player.y;
            bullets[bulletCount].dx = shotDx;
            bullets[bulletCount].dy = shotDy;
            bullets[bulletCount].life = 40;
            bulletCount++;
            player.lastShot = 15;
        }
        if (player.lastShot > 0) player.lastShot--;

        // 3. Пули
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || checkCollision(bullets[i].x, bullets[i].y)) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                for(int e = 0; e < 3; e++) {
                    if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 12 && fabs(bullets[i].y - enemies[e].y) < 12) {
                        enemies[e].hp = 0;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--; break;
                    }
                }
            }
        }

        // 4. ИИ Врагов (Мухи)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                float dx = player.x - enemies[e].x;
                float dy = player.y - enemies[e].y;
                float dist = sqrtf(dx*dx + dy*dy);
                if (dist > 0 && dist < 250) {
                    float angle = atan2f(dy, dx);
                    float nextX = enemies[e].x + cosf(angle) * 1.5f;
                    float nextY = enemies[e].y + sinf(angle) * 1.5f;
                    if (!checkCollision(nextX, enemies[e].y)) enemies[e].x = nextX;
                    if (!checkCollision(enemies[e].x, nextY)) enemies[e].y = nextY;
                }
                
                // Если муха касается игрока - урон
                if (dist < 15) {
                    if (enemies[e].lastHit <= 0) {
                        player.hp -= 1; // Отнимаем половинку сердечка
                        enemies[e].lastHit = 60; // Не бьет каждую секунду
                    }
                }
                if (enemies[e].lastHit > 0) enemies[e].lastHit--;
            }
        }

        // 5. Отрисовка
        // Стены
        for (int y = 0; y < 31; y++) {
            for (int x = 0; x < 59; x++) {
                if (room[y][x] == 1) {
                    drawRect(x * 8, y * 8, 8, 8, 0xFF444444); 
                }
            }
        }

        // Игрок
        drawIsaac((int)player.x, (int)player.y);

        // Враги (Мухи - черные с красными глазами)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                drawCircle((int)enemies[e].x, (int)enemies[e].y, 6, 0xFF000000);
                drawRect((int)enemies[e].x - 3, (int)enemies[e].y - 2, 2, 2, 0xFFFF0000);
                drawRect((int)enemies[e].x + 1, (int)enemies[e].y - 2, 2, 2, 0xFFFF0000);
            }
        }

        // Пули (Голубые слезы)
        for (int i = 0; i < bulletCount; i++) {
            drawCircle((int)bullets[i].x, (int)bullets[i].y, 3, 0xFF00FFFF);
        }

        // Интерфейс (Сердечки)
        int heartX = 10;
        for (int i = 0; i < 3; i++) {
            // Рисуем контур сердечка (красный)
            drawRect(heartX, 10, 8, 8, 0xFFFF0000);
            drawRect(heartX + 8, 10, 8, 8, 0xFFFF0000);
            drawRect(heartX + 2, 18, 12, 4, 0xFFFF0000);
            drawRect(heartX + 4, 22, 8, 4, 0xFFFF0000);
            drawRect(heartX + 6, 26, 4, 4, 0xFFFF0000);
            
            // Заливаем здоровье (черный цвет = пусто)
            // Если у нас 6 HP, то 3 сердечка по 2 половинки
            int currentHP = player.hp;
            int heartValue = 2;
            int thisHeart = currentHP - (i * 2);
            
            if (thisHeart <= 0) {
                // Сердечко пустое (закрашиваем черным)
                drawRect(heartX + 2, 12, 12, 6, 0xFF000000);
                drawRect(heartX + 4, 18, 8, 4, 0xFF000000);
            } else if (thisHeart == 1) {
                // Половина (закрашиваем правую часть)
                drawRect(heartX + 8, 12, 6, 6, 0xFF000000);
                drawRect(heartX + 6, 18, 6, 4, 0xFF000000);
            }
            heartX += 24;
        }

        // Проверка смерти
        if (player.hp <= 0) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88000000);
            drawRect(SCREEN_W/2 - 50, SCREEN_H/2 - 10, 100, 20, 0xFFFFFFFF);
            // Рестарт по кнопке START
            sceCtrlReadBufferPositive(&pad, 1);
            if (pad.Buttons & PSP_CTRL_START) {
                player.hp = 6; player.x = 240; player.y = 136;
                for(int e = 0; e < 3; e++) { enemies[e].hp = 1; }
                bulletCount = 0;
            }
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
