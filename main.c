#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

PSP_MODULE_INFO("IsaacPSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define printf pspDebugScreenPrintf
#define SCREEN_W 480
#define SCREEN_H 272

// Размеры сетки комнаты (в символах)
#define ROOM_W 59
#define ROOM_H 31

typedef struct { float x, y; int hp; int lastShot; } Player;
typedef struct { float x, y; int hp; int dir; } Enemy;
typedef struct { float x, y, dx, dy; int life; } Bullet;

Player player = { 240, 136, 100, 0 };
Enemy enemies[3] = { {100, 100, 1, 0}, {380, 200, 1, 0}, {240, 50, 1, 0} };
Bullet bullets[30];
int bulletCount = 0;

// Карта комнаты (0 - пусто, 1 - стена, 2 - дверь)
int room[ROOM_H][ROOM_W];

void generateRoom() {
    for (int y = 0; y < ROOM_H; y++) {
        for (int x = 0; x < ROOM_W; x++) {
            if (x == 0 || x == ROOM_W - 1 || y == 0 || y == ROOM_H - 1) {
                room[y][x] = 1; // Стены по краям
            } else {
                room[y][x] = 0; // Пустота
            }
        }
    }
    // Делаем дверь внизу и вверху
    room[ROOM_H - 1][ROOM_W / 2] = 2;
    room[0][ROOM_W / 2] = 2;
}

int checkCollision(float x, float y) {
    int cx = (int)(x / 8);
    int cy = (int)(y / 8);
    if (cx < 0 || cx >= ROOM_W || cy < 0 || cy >= ROOM_H) return 1;
    if (room[cy][cx] == 1) return 1; // Стена
    return 0;
}

int main() {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    
    generateRoom();
    
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        pspDebugScreenClear();
        
        // 1. Движение (Стик)
        float moveX = 0, moveY = 0;
        if (pad.Lx < 64) moveX = -2.5f;
        if (pad.Lx > 192) moveX = 2.5f;
        if (pad.Ly < 64) moveY = -2.5f;
        if (pad.Ly > 192) moveY = 2.5f;

        if (!checkCollision(player.x + moveX, player.y)) player.x += moveX;
        if (!checkCollision(player.x, player.y + moveY)) player.y += moveY;

        // 2. Стрельба (Крестик) - стреляем в сторону движения
        if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 30) {
            float angle = atan2f(moveY, moveX);
            bullets[bulletCount].x = player.x;
            bullets[bulletCount].y = player.y;
            bullets[bulletCount].dx = cosf(angle) * 6.0f;
            bullets[bulletCount].dy = sinf(angle) * 6.0f;
            bullets[bulletCount].life = 40;
            bulletCount++;
            player.lastShot = 15;
        }
        if (player.lastShot > 0) player.lastShot--;

        // 3. Логика пуль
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

        // 4. ИИ Врагов (простое движение к игроку)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                float dx = player.x - enemies[e].x;
                float dy = player.y - enemies[e].y;
                float dist = sqrtf(dx*dx + dy*dy);
                
                if (dist > 0 && dist < 200) {
                    float angle = atan2f(dy, dx);
                    float nextX = enemies[e].x + cosf(angle) * 1.0f;
                    float nextY = enemies[e].y + sinf(angle) * 1.0f;
                    if (!checkCollision(nextX, enemies[e].y)) enemies[e].x = nextX;
                    if (!checkCollision(enemies[e].x, nextY)) enemies[e].y = nextY;
                }
            }
        }

        // 5. Отрисовка
        pspDebugScreenSetTextColor(0xFFFFFF);
        pspDebugScreenSetXY(0, 0);
        printf("HP: %d | Isaac PSP", player.hp);

        // Отрисовка комнаты
        for (int y = 0; y < ROOM_H; y++) {
            for (int x = 0; x < ROOM_W; x++) {
                pspDebugScreenSetXY(x, y + 2);
                if (room[y][x] == 1) {
                    pspDebugScreenSetTextColor(0x888888); // Серые стены
                    printf("#");
                } else if (room[y][x] == 2) {
                    pspDebugScreenSetTextColor(0x00FF00); // Зеленая дверь
                    printf("D");
                } else {
                    printf(" ");
                }
            }
        }

        // Игрок (Круг)
        pspDebugScreenSetTextColor(0xFFFFFF);
        pspDebugScreenSetXY((int)(player.x / 8), (int)(player.y / 8) + 2);
        printf("O");

        // Враги (Красные)
        pspDebugScreenSetTextColor(0xFF0000);
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                pspDebugScreenSetXY((int)(enemies[e].x / 8), (int)(enemies[e].y / 8) + 2);
                printf("E");
            }
        }

        // Пули (Желтые)
        pspDebugScreenSetTextColor(0xFFFF00);
        for (int i = 0; i < bulletCount; i++) {
            pspDebugScreenSetXY((int)(bullets[i].x / 8), (int)(bullets[i].y / 8) + 2);
            printf("*");
        }

        // Смерть
        if (player.hp <= 0) {
            pspDebugScreenClear();
            pspDebugScreenSetXY(20, 15);
            pspDebugScreenSetTextColor(0xFF0000);
            printf("GAME OVER! Press START");
            sceDisplayWaitVblankStart();
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            
            // Рестарт
            player.hp = 100; player.x = 240; player.y = 136;
            for(int e = 0; e < 3; e++) { enemies[e].hp = 1; }
            bulletCount = 0;
            generateRoom();
        }

        sceDisplayWaitVblankStart();
    }
    return 0;
}
