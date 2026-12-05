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

// Наш буфер (видеопамять)
unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

typedef struct { float x, y; int hp; int lastShot; } Player;
typedef struct { float x, y; int hp; } Enemy;
typedef struct { float x, y, dx, dy; int life; } Bullet;

Player player = { 240, 136, 100, 0 };
Enemy enemies[3] = { {100, 100, 1}, {380, 200, 1}, {240, 50, 1} };
Bullet bullets[30];
int bulletCount = 0;

// Карта (0 - пусто, 1 - стена)
int room[31][59];

void generateRoom() {
    for (int y = 0; y < 31; y++) {
        for (int x = 0; x < 59; x++) {
            if (x == 0 || x == 58 || y == 0 || y == 30) room[y][x] = 1;
            else room[y][x] = 0;
        }
    }
}

// Функция рисования прямоугольника (для стен)
void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

// Функция рисования круга (для игрока, врагов и пуль)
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
        
        // Очистка экрана (темный фон)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A1A2E;

        // 1. Движение (Стик)
        float moveX = 0, moveY = 0;
        if (pad.Lx < 64) moveX = -3.0f;
        if (pad.Lx > 192) moveX = 3.0f;
        if (pad.Ly < 64) moveY = -3.0f;
        if (pad.Ly > 192) moveY = 3.0f;

        if (!checkCollision(player.x + moveX, player.y)) player.x += moveX;
        if (!checkCollision(player.x, player.y + moveY)) player.y += moveY;

        // 2. Стрельба (Крестик)
        if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 30) {
            float angle = atan2f(moveY, moveX);
            bullets[bulletCount].x = player.x;
            bullets[bulletCount].y = player.y;
            bullets[bulletCount].dx = cosf(angle) * 7.0f;
            bullets[bulletCount].dy = sinf(angle) * 7.0f;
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
                    if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 14 && fabs(bullets[i].y - enemies[e].y) < 14) {
                        enemies[e].hp = 0;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--; break;
                    }
                }
            }
        }

        // 4. ИИ врагов (гонятся за игроком)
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
            }
        }

        // 5. Отрисовка
        // Стены (Серые блоки)
        for (int y = 0; y < 31; y++) {
            for (int x = 0; x < 59; x++) {
                if (room[y][x] == 1) {
                    drawRect(x * 8, y * 8, 8, 8, 0xFF444444); 
                }
            }
        }

        // Игрок (Белый круг)
        drawCircle((int)player.x, (int)player.y, 7, 0xFFFFFFFF);

        // Враги (Красные круги)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                drawCircle((int)enemies[e].x, (int)enemies[e].y, 7, 0xFFFF0000);
            }
        }

        // Пули (Желтые)
        for (int i = 0; i < bulletCount; i++) {
            drawCircle((int)bullets[i].x, (int)bullets[i].y, 3, 0xFFFFFF00);
        }

        // Отправляем картинку на экран
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
