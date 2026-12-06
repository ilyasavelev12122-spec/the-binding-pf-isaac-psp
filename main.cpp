#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

PSP_MODULE_INFO("TheLastOfUs_Prologue", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define MAP_W 24
#define MAP_H 24

int map[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

float playerX = 12.0f, playerY = 12.0f;
float playerAngle = 0.0f;
int playerHealth = 100;
int ammo = 15;
float bobTimer = 0.0f; // Для покачивания камеры

struct Enemy { float x, y; int alive; };
Enemy enemies[3] = { {5, 5, 1}, {18, 18, 1}, {20, 5, 1} };

struct Bullet { float x, y, dx, dy; int life; };
Bullet bullets[10];

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

void drawJoel(int px, int py) {
    drawRect(px + 8, py, 24, 30, 0xFF2B1B10); // Рюкзак
    drawRect(px, py + 25, 40, 25, 0xFF3E5C3E); // Куртка
    drawRect(px + 35, py + 25, 10, 20, 0xFF3E5C3E); // Рукав
    drawRect(px + 12, py - 12, 16, 15, 0xFF4A3B2A); // Голова
    drawRect(px + 15, py - 2, 10, 5, 0xFFD2A679); // Шея
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    for (int i = 0; i < 10; i++) bullets[i].life = 0;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);

        // Скайбокс
        for (int y = 0; y < SCREEN_H / 2; y++) {
            for (int x = 0; x < SCREEN_W; x++) {
                unsigned int c = 0xFF1A1A1A + (y * 2);
                frameBuffer[y * BUF_WIDTH + x] = c;
            }
        }
        for (int y = SCREEN_H / 2; y < SCREEN_H; y++) {
            for (int x = 0; x < SCREEN_W; x++) {
                frameBuffer[y * BUF_WIDTH + x] = 0xFF111111;
            }
        }

        // Управление
        float moveSpeed = 0.04f;
        float rotSpeed = 0.04f;
        float moveX = 0, moveY = 0;
        int isMoving = 0;

        if (pad.Ly < 64) { moveX = cosf(playerAngle) * moveSpeed; moveY = sinf(playerAngle) * moveSpeed; isMoving = 1; }
        if (pad.Ly > 192) { moveX = -cosf(playerAngle) * moveSpeed; moveY = -sinf(playerAngle) * moveSpeed; isMoving = 1; }
        if (pad.Lx < 64) playerAngle -= rotSpeed;
        if (pad.Lx > 192) playerAngle += rotSpeed;

        // Покачивание камеры (Bobbing)
        if (isMoving) bobTimer += 0.2f;
        float cameraBob = sinf(bobTimer) * 2.0f; // Смещение по Y

        // Коллизии
        float nextX = playerX + moveX;
        float nextY = playerY + moveY;
        if (map[(int)playerY][(int)nextX] == 0) playerX = nextX;
        if (map[(int)nextY][(int)playerX] == 0) playerY = nextY;

        // Стрельба
        static int shotTimer = 0;
        if ((pad.Buttons & PSP_CTRL_CROSS) && ammo > 0 && shotTimer <= 0) {
            for (int i = 0; i < 10; i++) {
                if (bullets[i].life <= 0) {
                    bullets[i].x = playerX;
                    bullets[i].y = playerY;
                    bullets[i].dx = cosf(playerAngle) * 0.15f;
                    bullets[i].dy = sinf(playerAngle) * 0.15f;
                    bullets[i].life = 20;
                    ammo--;
                    break;
                }
            }
            shotTimer = 10;
        }
        if (shotTimer > 0) shotTimer--;

        // Пули
        for (int i = 0; i < 10; i++) {
            if (bullets[i].life > 0) {
                bullets[i].x += bullets[i].dx;
                bullets[i].y += bullets[i].dy;
                bullets[i].life--;
            }
        }

        // Враги (ИИ)
        for (int i = 0; i < 3; i++) {
            if (enemies[i].alive) {
                float dx = playerX - enemies[i].x;
                float dy = playerY - enemies[i].y;
                float dist = sqrtf(dx*dx + dy*dy);
                if (dist < 6.0f) {
                    enemies[i].x += (dx / dist) * 0.015f;
                    enemies[i].y += (dy / dist) * 0.015f;
                }
                if (dist < 0.8f) playerHealth -= 1;

                // Попадание пули
                for (int b = 0; b < 10; b++) {
                    if (bullets[b].life > 0) {
                        if (fabs(bullets[b].x - enemies[i].x) < 0.5f && fabs(bullets[b].y - enemies[i].y) < 0.5f) {
                            enemies[i].alive = 0;
                            bullets[b].life = 0;
                        }
                    }
                }
            }
        }

        // Рендер стен
        float cameraX = playerX - cosf(playerAngle) * 1.5f;
        float cameraY = playerY - sinf(playerAngle) * 1.5f;
        float horizonY = SCREEN_H / 2 + cameraBob; // Смещение горизонта

        for (int x = 0; x < SCREEN_W; x++) {
            float camPlane = 2 * x / (float)SCREEN_W - 1;
            float rayDirX = cosf(playerAngle) - sinf(playerAngle) * camPlane;
            float rayDirY = sinf(playerAngle) + cosf(playerAngle) * camPlane;

            int mapX = (int)cameraX;
            int mapY = (int)cameraY;
            float sideDistX, sideDistY;
            float deltaDistX = fabsf(1 / rayDirX);
            float deltaDistY = fabsf(1 / rayDirY);
            int stepX, stepY, hit = 0, side;

            if (rayDirX < 0) { stepX = -1; sideDistX = (cameraX - mapX) * deltaDistX; }
            else { stepX = 1; sideDistX = (mapX + 1.0f - cameraX) * deltaDistX; }
            if (rayDirY < 0) { stepY = -1; sideDistY = (cameraY - mapY) * deltaDistY; }
            else { stepY = 1; sideDistY = (mapY + 1.0f - cameraY) * deltaDistY; }

            while (hit == 0) {
                if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
                else { sideDistY += deltaDistY; mapY += stepY; side = 1; }
                if (map[mapY][mapX] > 0) hit = 1;
            }

            float perpWallDist;
            if (side == 0) perpWallDist = (mapX - cameraX + (1 - stepX) / 2) / rayDirX;
            else           perpWallDist = (mapY - cameraY + (1 - stepY) / 2) / rayDirY;

            int lineHeight = (int)(SCREEN_H / perpWallDist);
            int drawStart = -lineHeight / 2 + (int)horizonY + (int)(0.3f * 100 / perpWallDist);
            if(drawStart < 0) drawStart = 0;
            int drawEnd = lineHeight / 2 + (int)horizonY + (int)(0.3f * 100 / perpWallDist);
            if(drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;

            unsigned int baseColor = (side == 0) ? 0xFFAA8888 : 0xFF886666;
            if (perpWallDist > 5) baseColor = 0xFF443333;
            
            for (int y = drawStart; y < drawEnd; y++) {
                if (y % 8 == 0 || (x + (y / 8) * 4) % 8 == 0) {
                    frameBuffer[y * BUF_WIDTH + x] = 0xFF222222;
                } else {
                    frameBuffer[y * BUF_WIDTH + x] = baseColor;
                }
            }
        }

        // Отрисовка врагов (Проекция)
        for (int i = 0; i < 3; i++) {
            if (enemies[i].alive) {
                float dx = enemies[i].x - cameraX;
                float dy = enemies[i].y - cameraY;
                float dist = sqrtf(dx*dx + dy*dy);
                
                float angleToEnemy = atan2f(dy, dx) - playerAngle;
                // ИСПОЛЬЗУЕМ M_PI ВМЕСТО PI
                while (angleToEnemy > M_PI) angleToEnemy -= 2*M_PI;
                while (angleToEnemy < -M_PI) angleToEnemy += 2*M_PI;

                if (fabs(angleToEnemy) < 0.8f && dist > 0.2f) {
                    int screenX = SCREEN_W / 2 + (int)(angleToEnemy * SCREEN_W / 1.2f);
                    int spriteHeight = (int)(SCREEN_H / dist);
                    int spriteWidth = spriteHeight;

                    // Рисуем врага
                    drawRect(screenX - spriteWidth/2, (int)horizonY - spriteHeight/2, spriteWidth, spriteHeight, 0xFF0000AA);
                }
            }
        }

        // Интерфейс
        drawRect(10, 10, playerHealth * 2, 10, 0xFF0000FF);
        drawRect(10, 25, ammo * 5, 10, 0xFF00FFFF);

        // Джоэл
        drawJoel(SCREEN_W/2 - 20, SCREEN_H - 60 + (int)cameraBob);

        // Кровь
        if (playerHealth < 30) {
            for (int i = 0; i < 100; i++) {
                int rx = rand() % SCREEN_W;
                int ry = rand() % SCREEN_H;
                frameBuffer[ry * BUF_WIDTH + rx] = 0xFF0000FF;
            }
        }

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
