#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

PSP_MODULE_INFO("RaycasterPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

// Карта
#define MAP_W 16
#define MAP_H 16
int map[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Игрок
float playerX = 2.0f;
float playerY = 2.0f;
float playerAngle = 0.0f;

// Враг (спрайт)
float enemyX = 6.5f;
float enemyY = 6.5f;
int enemyAlive = 1;

// Текстура кирпича (16x16)
#define TEX_SIZE 16
unsigned int texture[TEX_SIZE][TEX_SIZE];

// Функция генерации текстуры кирпича
void generateTexture() {
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            // Кирпичная кладка
            if (y % 8 < 2 || (x + (y/8)*4) % 8 < 2) {
                texture[y][x] = 0xFF333333; // Швы (темные)
            } else {
                texture[y][x] = 0xFFAA3333; // Кирпич (красный)
            }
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

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    generateTexture();
    
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        // Очистка (Небо и Земля)
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) {
            if (i < BUF_WIDTH * (SCREEN_H / 2)) frameBuffer[i] = 0xFF444444;
            else frameBuffer[i] = 0xFF222222;
        }

        // 1. Управление
        float moveSpeed = 0.05f;
        float rotSpeed = 0.05f;

        if (pad.Ly < 64) {
            float nextX = playerX + cosf(playerAngle) * moveSpeed;
            float nextY = playerY + sinf(playerAngle) * moveSpeed;
            if (map[(int)nextY][(int)nextX] == 0) {
                playerX = nextX;
                playerY = nextY;
            }
        }
        if (pad.Ly > 192) {
            float nextX = playerX - cosf(playerAngle) * moveSpeed;
            float nextY = playerY - sinf(playerAngle) * moveSpeed;
            if (map[(int)nextY][(int)nextX] == 0) {
                playerX = nextX;
                playerY = nextY;
            }
        }
        if (pad.Lx < 64) playerAngle -= rotSpeed;
        if (pad.Lx > 192) playerAngle += rotSpeed;
        
        if (pad.Buttons & PSP_CTRL_LTRIGGER) playerAngle -= rotSpeed;
        if (pad.Buttons & PSP_CTRL_RTRIGGER) playerAngle += rotSpeed;

        // 2. Raycasting и Текстуры
        for (int x = 0; x < SCREEN_W; x++) {
            float cameraX = 2 * x / (float)SCREEN_W - 1;
            float rayDirX = cosf(playerAngle) - sinf(playerAngle) * cameraX;
            float rayDirY = sinf(playerAngle) + cosf(playerAngle) * cameraX;
            
            int mapX = (int)playerX;
            int mapY = (int)playerY;
            
            float sideDistX;
            float sideDistY;
            float deltaDistX = fabsf(1 / rayDirX);
            float deltaDistY = fabsf(1 / rayDirY);
            int stepX, stepY;
            int hit = 0;
            int side;
            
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
            
            int lineHeight = (int)(SCREEN_H / perpWallDist);
            int drawStart = -lineHeight / 2 + SCREEN_H / 2;
            if(drawStart < 0) drawStart = 0;
            int drawEnd = lineHeight / 2 + SCREEN_H / 2;
            if(drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;
            
            // Координата X текстуры
            float wallX;
            if (side == 0) wallX = playerY + perpWallDist * rayDirY;
            else           wallX = playerX + perpWallDist * rayDirX;
            wallX -= floorf(wallX);
            
            int texX = (int)(wallX * (float)TEX_SIZE);
            if(side == 0 && rayDirX > 0) texX = TEX_SIZE - texX - 1;
            if(side == 1 && rayDirY < 0) texX = TEX_SIZE - texX - 1;
            
            // Рисуем текстурированную стену
            for (int y = drawStart; y < drawEnd; y++) {
                int d = y * 256 - SCREEN_H * 128 + lineHeight * 128;
                int texY = ((d * TEX_SIZE) / lineHeight) / 256;
                unsigned int color = texture[texY][texX];
                
                // Затемнение по расстоянию
                int intensity = (int)(255 / (perpWallDist * 0.5f));
                if (intensity > 255) intensity = 255;
                if (intensity < 0) intensity = 0;
                unsigned int r = (color >> 16) & 0xFF;
                unsigned int g = (color >> 8) & 0xFF;
                unsigned int b = color & 0xFF;
                color = 0xFF000000 | ((r * intensity / 255) << 16) | ((g * intensity / 255) << 8) | (b * intensity / 255);
                
                frameBuffer[y * BUF_WIDTH + x] = color;
            }
        }

        // 3. Рисуем врага (Спрайт)
        if (enemyAlive) {
            // Вектор от игрока к врагу
            float spriteX = enemyX - playerX;
            float spriteY = enemyY - playerY;

            // Инвертируем матрицу камеры
            float invDet = 1.0f / (cosf(playerAngle) * sinf(playerAngle + 1.5708f) - sinf(playerAngle) * cosf(playerAngle + 1.5708f)); // Примерно
            float transformX = invDet * (sinf(playerAngle) * spriteY - cosf(playerAngle) * spriteX);
            float transformY = invDet * (-cosf(playerAngle) * spriteY - sinf(playerAngle) * spriteX); // Глубина

            int spriteScreenX = (int)((SCREEN_W / 2) * (1 + transformX / transformY));
            
            // Размер спрайта
            int spriteHeight = abs((int)(SCREEN_H / transformY));
            int drawStartY = -spriteHeight / 2 + SCREEN_H / 2;
            if(drawStartY < 0) drawStartY = 0;
            int drawEndY = spriteHeight / 2 + SCREEN_H / 2;
            if(drawEndY >= SCREEN_H) drawEndY = SCREEN_H - 1;

            int spriteWidth = abs((int)(SCREEN_H / transformY));
            int drawStartX = -spriteWidth / 2 + spriteScreenX;
            if(drawStartX < 0) drawStartX = 0;
            int drawEndX = spriteWidth / 2 + spriteScreenX;
            if(drawEndX >= SCREEN_W) drawEndX = SCREEN_W - 1;

            // Рисуем (просто красный прямоугольник для простоты)
            if (transformY > 0) { // Если враг перед нами
                for (int stripe = drawStartX; stripe < drawEndX; stripe++) {
                    // Здесь должна быть проверка на Z-buffer (чтобы стены перекрывали врага)
                    // Для простоты рисуем поверх
                    for (int y = drawStartY; y < drawEndY; y++) {
                        // Рисуем голову и тело
                        if (y < drawStartY + spriteHeight / 3) {
                            frameBuffer[y * BUF_WIDTH + stripe] = 0xFF000000; // Волосы/шляпа
                        } else {
                            frameBuffer[y * BUF_WIDTH + stripe] = 0xFFFF0000; // Тело (красное)
                        }
                    }
                }
            }
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
