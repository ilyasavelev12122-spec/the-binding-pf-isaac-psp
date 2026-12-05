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

float playerX = 2.0f;
float playerY = 2.0f;
float playerAngle = 0.0f;

float enemyX = 6.5f;
float enemyY = 6.5f;
int enemyAlive = 1;
float enemyDir = 1.0f;
float enemyTimer = 0.0f;

#define TEX_SIZE 16
unsigned int texture[TEX_SIZE][TEX_SIZE];

// Спрайт врага (Охранник)
unsigned char enemySprite[16][16] = {
    {0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,1,1,3,3,3,1,1,0,0,0,0,0,0},
    {0,0,1,1,3,1,3,1,3,1,1,0,0,0,0,0},
    {0,0,1,1,3,3,3,3,3,1,1,0,0,0,0,0},
    {0,0,1,1,1,3,3,3,1,1,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,1,2,2,2,1,0,0,0,0,0,0,0},
    {0,0,0,1,2,2,2,2,2,1,0,0,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,2,1,0,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,2,1,0,0,0,0,0},
    {0,0,1,2,2,1,1,1,2,2,1,0,0,0,0,0},
    {0,0,1,2,2,1,0,1,2,2,1,0,0,0,0,0},
    {0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

float zBuffer[SCREEN_W];

void generateTexture() {
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            // Кирпичная стена (правильная кладка)
            if (y == 0 || y == 8 || (x == 0 && y < 8) || (x == 8 && y >= 8)) {
                texture[y][x] = 0xFF333333; // Швы (темные)
            } else {
                texture[y][x] = 0xFFAA4444; // Кирпич (красный)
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
            if (map[(int)nextY][(int)nextX] == 0) { playerX = nextX; playerY = nextY; }
        }
        if (pad.Ly > 192) {
            float nextX = playerX - cosf(playerAngle) * moveSpeed;
            float nextY = playerY - sinf(playerAngle) * moveSpeed;
            if (map[(int)nextY][(int)nextX] == 0) { playerX = nextX; playerY = nextY; }
        }
        if (pad.Lx < 64) playerAngle -= rotSpeed;
        if (pad.Lx > 192) playerAngle += rotSpeed;
        if (pad.Buttons & PSP_CTRL_LTRIGGER) playerAngle -= rotSpeed;
        if (pad.Buttons & PSP_CTRL_RTRIGGER) playerAngle += rotSpeed;

        // 2. ИИ Врага (с коллизией)
        if (enemyAlive) {
            enemyTimer += 0.01f;
            if (enemyTimer > 3.0f) { enemyDir *= -1.0f; enemyTimer = 0.0f; }
            
            float nextEnemyX = enemyX + enemyDir * 0.02f;
            // Проверка на стену для врага
            if (map[(int)enemyY][(int)nextEnemyX] == 0) {
                enemyX = nextEnemyX;
            } else {
                enemyDir *= -1.0f; // Развернуться, если стена
                enemyTimer = 0.0f;
            }
        }

        // 3. Raycasting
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
            
            float wallX;
            if (side == 0) wallX = playerY + perpWallDist * rayDirY;
            else           wallX = playerX + perpWallDist * rayDirX;
            wallX -= floorf(wallX);
            
            int texX = (int)(wallX * (float)TEX_SIZE);
            if(side == 0 && rayDirX > 0) texX = TEX_SIZE - texX - 1;
            if(side == 1 && rayDirY < 0) texX = TEX_SIZE - texX - 1;
            
            for (int y = drawStart; y < drawEnd; y++) {
                // ИСПРАВЛЕНИЕ ТЕКСТУРЫ: расчет texY от начала стены
                int d = y - drawStart;
                int texY = (d * TEX_SIZE) / lineHeight;
                
                unsigned int color = texture[texY][texX];
                
                int intensity = (int)(255 / (perpWallDist * 0.8f));
                if (intensity > 255) intensity = 255;
                if (intensity < 0) intensity = 0;
                unsigned int r = (color >> 16) & 0xFF;
                unsigned int g = (color >> 8) & 0xFF;
                unsigned int b = color & 0xFF;
                color = 0xFF000000 | ((r * intensity / 255) << 16) | ((g * intensity / 255) << 8) | (b * intensity / 255);
                
                frameBuffer[y * BUF_WIDTH + x] = color;
            }
        }

        // 4. Враг
        if (enemyAlive) {
            float spriteX = enemyX - playerX;
            float spriteY = enemyY - playerY;

            float invDet = 1.0f / (cosf(playerAngle) * sinf(playerAngle + 1.5708f) - sinf(playerAngle) * cosf(playerAngle + 1.5708f));
            float transformX = invDet * (sinf(playerAngle) * spriteY - cosf(playerAngle) * spriteX);
            float transformY = invDet * (-cosf(playerAngle) * spriteY - sinf(playerAngle) * spriteX);

            if (transformY > 0) {
                int spriteScreenX = (int)((SCREEN_W / 2) * (1 + transformX / transformY));
                
                int spriteHeight = abs((int)(SCREEN_H / transformY));
                int drawStartY = -spriteHeight / 2 + SCREEN_H / 2;
                int drawEndY = spriteHeight / 2 + SCREEN_H / 2;

                int spriteWidth = abs((int)(SCREEN_H / transformY));
                int drawStartX = -spriteWidth / 2 + spriteScreenX;
                int drawEndX = spriteWidth / 2 + spriteScreenX;

                for (int stripe = drawStartX; stripe < drawEndX; stripe++) {
                    if (stripe < 0 || stripe >= SCREEN_W) continue;
                    if (transformY < zBuffer[stripe]) {
                        int texX = (int)((stripe - (-spriteWidth / 2 + spriteScreenX)) * TEX_SIZE / spriteWidth);
                        if(texX < 0 || texX >= TEX_SIZE) continue;

                        for (int y = drawStartY; y < drawEndY; y++) {
                            if (y < 0 || y >= SCREEN_H) continue;
                            
                            int d = y - drawStartY;
                            int texY = (d * TEX_SIZE) / spriteHeight;
                            if(texY < 0 || texY >= TEX_SIZE) continue;

                            int pixel = enemySprite[texY][texX];
                            if (pixel != 0) {
                                unsigned int color = 0xFFFFFFFF;
                                if (pixel == 1) color = 0xFF222222; // Одежда
                                if (pixel == 2) color = 0xFF4444AA; // Кобальтовый
                                if (pixel == 3) color = 0xFFF5CBA7; // Кожа
                                
                                int intensity = (int)(255 / (transformY * 0.8f));
                                if (intensity > 255) intensity = 255;
                                if (intensity < 0) intensity = 0;
                                unsigned int r = (color >> 16) & 0xFF;
                                unsigned int g = (color >> 8) & 0xFF;
                                unsigned int b = color & 0xFF;
                                color = 0xFF000000 | ((r * intensity / 255) << 16) | ((g * intensity / 255) << 8) | (b * intensity / 255);

                                frameBuffer[y * BUF_WIDTH + stripe] = color;
                            }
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
