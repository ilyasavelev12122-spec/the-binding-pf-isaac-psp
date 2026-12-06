#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

PSP_MODULE_INFO("TheLastOfUs_3D", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define MAP_W 24
#define MAP_H 24

// Карта: 1 - кирпич, 2 - бетон
int map[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,1},
    {1,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,1},
    {1,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,1},
    {1,0,0,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,1},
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
float zBuffer[SCREEN_W];

float playerX = 12.0f, playerY = 12.0f;
float playerAngle = 0.0f;
int playerHealth = 100;
int ammo = 15;
float walkTimer = 0.0f;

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

// --- АНИМИРОВАННЫЙ ДЖОЭЛ ---
void drawJoelSprite(int x, int y, int size, int isMoving) {
    if (size < 5) return;
    
    // Тень
    drawRect(x - size/4, y + size/2, size/2, size/10, 0xFF000000);
    
    // Ноги (Анимация)
    int legOffset = isMoving ? (int)(sinf(walkTimer) * size/4) : 0;
    drawRect(x - size/4, y + size/4, size/8, size/4 + legOffset, 0xFF1A1A1A); // Левая
    drawRect(x + size/8, y + size/4, size/8, size/4 - legOffset, 0xFF1A1A1A); // Правая

    // Рюкзак
    drawRect(x - size/4, y - size/4, size/2, size/2, 0xFF3B2612);
    // Куртка
    drawRect(x - size/2, y, size, size/2, 0xFF2E4C2E);
    // Руки
    drawRect(x - size/2 - size/8, y, size/8, size/2, 0xFF2E4C2E);
    drawRect(x + size/2, y, size/8, size/2, 0xFF2E4C2E);
    // Голова
    drawRect(x - size/4, y - size/2, size/2, size/4, 0xFFB07A55);
    // Волосы
    drawRect(x - size/4, y - size/2 - size/8, size/2, size/8, 0xFF3B2612);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    for (int i = 0; i < 10; i++) bullets[i].life = 0;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);

        // Скайбокс
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) {
            if (i < BUF_WIDTH * (SCREEN_H / 2)) frameBuffer[i] = 0xFF1A1A2A;
            else frameBuffer[i] = 0xFF111111;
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

        // Анимация ходьбы
        if (isMoving) walkTimer += 0.2f;
        else walkTimer = 0;

        // Коллизии
        if (map[(int)playerY][(int)(playerX + moveX)] == 0) playerX += moveX;
        if (map[(int)(playerY + moveY)][(int)playerX] == 0) playerY += moveY;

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

        // Враги
        for (int i = 0; i < 3; i++) {
            if (enemies[i].alive) {
                float dx = playerX - enemies[i].x;
                float dy = playerY - enemies[i].y;
                float dist = sqrtf(dx*dx + dy*dy);
                if (dist < 6.0f) {
                    enemies[i].x += (dx / dist) * 0.01f;
                    enemies[i].y += (dy / dist) * 0.01f;
                }
                if (dist < 0.8f) playerHealth -= 1;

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
        for (int x = 0; x < SCREEN_W; x++) {
            float cameraX = 2 * x / (float)SCREEN_W - 1;
            float rayDirX = cosf(playerAngle) - sinf(playerAngle) * cameraX;
            float rayDirY = sinf(playerAngle) + cosf(playerAngle) * cameraX;

            int mapX = (int)playerX;
            int mapY = (int)playerY;
            float sideDistX, sideDistY;
            float deltaDistX = fabsf(1 / rayDirX);
            float deltaDistY = fabsf(1 / rayDirY);
            int stepX, stepY, hit = 0, side;

            if (rayDirX < 0) { stepX = -1; sideDistX = (playerX - mapX) * deltaDistX; }
            else { stepX = 1; sideDistX = (mapX + 1.0f - playerX) * deltaDistX; }
            if (rayDirY < 0) { stepY = -1; sideDistY = (playerY - mapY) * deltaDistY; }
            else { stepY = 1; sideDistY = (mapY + 1.0f - playerY) * deltaDistY; }

            while (hit == 0) {
                if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
                else { sideDistY += deltaDistY; mapY += stepY; side = 1; }
                if (map[mapY][mapX] > 0) hit = 1;
            }

            float perpWallDist;
            if (side == 0) perpWallDist = (mapX - playerX + (1 - stepX) / 2) / rayDirX;
            else           perpWallDist = (mapY - playerY + (1 - stepY) / 2) / rayDirY;

            zBuffer[x] = perpWallDist;

            int lineHeight = (int)(SCREEN_H / perpWallDist);
            int drawStart = -lineHeight / 2 + SCREEN_H / 2;
            if(drawStart < 0) drawStart = 0;
            int drawEnd = lineHeight / 2 + SCREEN_H / 2;
            if(drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;

            for (int y = drawStart; y < drawEnd; y++) {
                if (y % 8 == 0 || (x + (y / 8) * 4) % 8 == 0) {
                    frameBuffer[y * BUF_WIDTH + x] = 0xFF222222;
                } else {
                    frameBuffer[y * BUF_WIDTH + x] = 0xFFAA8888;
                }
            }
        }

        // Отрисовка врагов (Z-Buffer)
        for (int i = 0; i < 3; i++) {
            if (enemies[i].alive) {
                float dx = enemies[i].x - playerX;
                float dy = enemies[i].y - playerY;
                float dist = sqrtf(dx*dx + dy*dy);
                
                float angleToEnemy = atan2f(dy, dx) - playerAngle;
                while (angleToEnemy > M_PI) angleToEnemy -= 2*M_PI;
                while (angleToEnemy < -M_PI) angleToEnemy += 2*M_PI;

                if (fabs(angleToEnemy) < 0.8f && dist > 0.2f) {
                    int screenX = SCREEN_W / 2 + (int)(angleToEnemy * SCREEN_W / 1.2f);
                    int spriteHeight = (int)(SCREEN_H / dist);
                    int spriteWidth = spriteHeight;

                    for (int sx = screenX - spriteWidth/2; sx < screenX + spriteWidth/2; sx++) {
                        if (sx >= 0 && sx < SCREEN_W) {
                            if (dist < zBuffer[sx]) {
                                // Рисуем зараженного
                                drawRect(sx, SCREEN_H/2 - spriteHeight/2, 1, spriteHeight, 0xFF0000AA);
                            }
                        }
                    }
                }
            }
        }

        // Джоэл (в центре)
        drawJoelSprite(SCREEN_W / 2, SCREEN_H / 2 + 40, 100, isMoving);

        // Интерфейс
        drawRect(10, 10, playerHealth * 2, 10, 0xFF0000FF);
        drawRect(10, 25, ammo * 5, 10, 0xFF00FFFF);

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
