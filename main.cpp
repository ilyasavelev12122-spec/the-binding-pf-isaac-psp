#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

PSP_MODULE_INFO("LastOfUs3D", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define MAP_W 24
#define MAP_H 24

// Карта (1 - стена, 0 - пусто)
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

void drawRect(int x, int y, int w, int h, unsigned int color) {
    for (int i = y; i < y + h; i++) {
        for (int j = x; j < x + w; j++) {
            if (i >= 0 && i < SCREEN_H && j >= 0 && j < SCREEN_W) {
                frameBuffer[i * BUF_WIDTH + j] = color;
            }
        }
    }
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);

        // Очистка (Небо и Земля)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) {
            if (i < BUF_WIDTH * (SCREEN_H / 2)) frameBuffer[i] = 0xFF222222;
            else frameBuffer[i] = 0xFF111111;
        }

        // 1. Управление
        float moveSpeed = 0.05f;
        float rotSpeed = 0.05f;
        float moveX = 0, moveY = 0;

        if (pad.Ly < 64) { moveX = cosf(playerAngle) * moveSpeed; moveY = sinf(playerAngle) * moveSpeed; }
        if (pad.Ly > 192) { moveX = -cosf(playerAngle) * moveSpeed; moveY = -sinf(playerAngle) * moveSpeed; }
        if (pad.Lx < 64) playerAngle -= rotSpeed;
        if (pad.Lx > 192) playerAngle += rotSpeed;

        // ЖЕСТКИЕ КОЛЛИЗИИ (проверяем следующую позицию по X и Y отдельно)
        float nextX = playerX + moveX;
        float nextY = playerY + moveY;
        
        // Проверка по X
        if (map[(int)playerY][(int)nextX] == 0) playerX = nextX;
        // Проверка по Y
        if (map[(int)nextY][(int)playerX] == 0) playerY = nextY;

        // --- ТРЮК ДЛЯ ТРЕТЬЕГО ЛИЦА ---
        // Камера сзади и чуть сверху
        float cameraDist = 1.8f; // Отодвигаем камеру
        float cameraHeight = 0.5f; // Поднимаем камеру (эффект наклона)
        
        float cameraX = playerX - cosf(playerAngle) * cameraDist;
        float cameraY = playerY - sinf(playerAngle) * cameraDist;

        // 2. Raycasting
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

            // Эффект высоты камеры (наклон)
            int lineHeight = (int)(SCREEN_H / perpWallDist);
            int drawStart = -lineHeight / 2 + SCREEN_H / 2 + (int)(cameraHeight * 100 / perpWallDist);
            if(drawStart < 0) drawStart = 0;
            int drawEnd = lineHeight / 2 + SCREEN_H / 2 + (int)(cameraHeight * 100 / perpWallDist);
            if(drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;

            // ТЕКСТУРЫ (Кирпичи)
            unsigned int color1 = 0xFFAAAAAA; // Светлый
            unsigned int color2 = 0xFF777777; // Темный
            if (side == 1) { color1 = 0xFF666666; color2 = 0xFF444444; } // Другая сторона
            
            // Рисуем полосами (имитация кирпича)
            for (int y = drawStart; y < drawEnd; y++) {
                if ((y / 8) % 2 == 0) frameBuffer[y * BUF_WIDTH + x] = color1;
                else frameBuffer[y * BUF_WIDTH + x] = color2;
                
                // Затемнение вдали
                if (perpWallDist > 4) frameBuffer[y * BUF_WIDTH + x] = 0xFF222222;
            }
        }

        // 3. Отрисовка Джоэла (Спиной к нам, в центре)
        // Чем дальше камера, тем меньше Джоэл (масштабируем)
        int joelW = 40;
        int joelH = 50;
        int px = SCREEN_W / 2 - joelW / 2;
        int py = SCREEN_H - joelH + 10;

        // Рюкзак (коричневый)
        drawRect(px + 5, py, 30, 30, 0xFF4A2A1A);
        // Тело (куртка)
        drawRect(px, py + 25, 40, 25, 0xFF336633);
        // Голова
        drawRect(px + 12, py - 10, 16, 15, 0xFF8B4513);
        // Руки
        drawRect(px - 5, py + 25, 10, 20, 0xFF336633);
        drawRect(px + 35, py + 25, 10, 20, 0xFF336633);

        // Вывод
        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
