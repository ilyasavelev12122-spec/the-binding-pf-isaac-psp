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
typedef struct { float x, y; int hp; int lastHit; int isDead; int type; } Enemy;
typedef struct { float x, y, dx, dy; int life; } Bullet;

Player player = { 240, 136, 6, 0 }; 
Enemy enemies[5]; 
int enemyCount = 0; 
Bullet bullets[30];
int bulletCount = 0;

// 0 - пусто, 1 - стена, 2 - обычная дверь, 3 - камень, 4 - костер, 5 - желтая дверь
int room[31][59];
int currentRoom = 0;
int maxRooms = 0; // Всего комнат (от 7 до 15)
int isTreasureRoom = 0;

// Направления дверей (0 - право, 1 - лево, 2 - верх, 3 - низ)
int exitDoorDir = 0;
int enterDoorDir = 0; // Откуда мы пришли

void generateRoom() {
    for (int y = 0; y < 31; y++) {
        for (int x = 0; x < 59; x++) {
            if (x == 0 || x == 58 || y == 0 || y == 30) room[y][x] = 1;
            else room[y][x] = 0;
        }
    }
    
    // Сбрасываем старые двери
    exitDoorDir = rand() % 4;
    
    // Ставим двери (вход и выход)
    if (currentRoom > 0) {
        // Входная дверь (откуда пришли)
        if (enterDoorDir == 0) { room[15][0] = 2; room[16][0] = 2; } // Слева
        if (enterDoorDir == 1) { room[15][58] = 2; room[16][58] = 2; } // Справа
        if (enterDoorDir == 2) { room[0][29] = 2; room[0][30] = 2; } // Сверху
        if (enterDoorDir == 3) { room[30][29] = 2; room[30][30] = 2; } // Снизу
    }

    // Выходная дверь
    if (currentRoom < maxRooms - 1) {
        if (exitDoorDir == 0) { room[15][58] = 2; room[16][58] = 2; } // Справа
        if (exitDoorDir == 1) { room[15][0] = 2; room[16][0] = 2; } // Слева
        if (exitDoorDir == 2) { room[0][29] = 2; room[0][30] = 2; } // Сверху
        if (exitDoorDir == 3) { room[30][29] = 2; room[30][30] = 2; } // Снизу
    }

    // Контент
    if (currentRoom == 0) {
        isTreasureRoom = 0;
    } else if (currentRoom % 3 == 0) {
        isTreasureRoom = 1;
        // Желтая дверь на месте выхода
        if (exitDoorDir == 0) { room[15][58] = 5; room[16][58] = 5; }
        if (exitDoorDir == 1) { room[15][0] = 5; room[16][0] = 5; }
        if (exitDoorDir == 2) { room[0][29] = 5; room[0][30] = 5; }
        if (exitDoorDir == 3) { room[30][29] = 5; room[30][30] = 5; }
        
        // Камень по центру
        room[15][29] = 3;
    } else {
        isTreasureRoom = 0;
        int numRocks = rand() % 3 + 1;
        for (int i = 0; i < numRocks; i++) {
            int rx = rand() % 50 + 5;
            int ry = rand() % 25 + 3;
            if (room[ry][rx] == 0) room[ry][rx] = 3;
        }
    }
}

void spawnEnemies() {
    enemyCount = 0;
    if (isTreasureRoom || currentRoom == 0) return;

    enemyCount = rand() % 3 + 1;
    for (int i = 0; i < enemyCount; i++) {
        enemies[i].x = rand() % 300 + 100;
        enemies[i].y = rand() % 150 + 50;
        enemies[i].hp = 1;
        enemies[i].lastHit = 0;
        enemies[i].isDead = 0;
        enemies[i].type = rand() % 2;
    }
}

// Функция для установки позиции игрока при входе в комнату
void setPlayerPosition() {
    if (currentRoom == 0) {
        player.x = 60; player.y = 136;
        return;
    }
    // Появляемся у входной двери
    if (enterDoorDir == 0) { player.x = 30; player.y = 136; } // Слева
    if (enterDoorDir == 1) { player.x = 450; player.y = 136; } // Справа
    if (enterDoorDir == 2) { player.x = 240; player.y = 30; } // Сверху
    if (enterDoorDir == 3) { player.x = 240; player.y = 240; } // Снизу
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

void drawIsaac(int cx, int cy) {
    drawCircle(cx, cy + 2, 6, 0xFFF5CBA7); 
    drawCircle(cx, cy - 4, 5, 0xFFFFE0B2);
    drawRect(cx - 3, cy - 6, 2, 2, 0xFF000000);
    drawRect(cx + 2, cy - 6, 2, 2, 0xFF000000);
}

void drawFly(int cx, int cy) {
    drawCircle(cx - 4, cy - 4, 3, 0x88FFFFFF);
    drawCircle(cx + 4, cy - 4, 3, 0x88FFFFFF);
    drawCircle(cx, cy, 5, 0xFF000000);
    drawRect(cx - 2, cy - 2, 2, 2, 0xFFFF0000);
    drawRect(cx + 1, cy - 2, 2, 2, 0xFFFF0000);
}

void drawSpider(int cx, int cy) {
    drawCircle(cx, cy, 5, 0xFF222222);
    drawRect(cx - 8, cy - 2, 16, 2, 0xFF222222);
    drawRect(cx - 2, cy - 8, 2, 16, 0xFF222222);
    drawRect(cx - 3, cy - 3, 2, 2, 0xFFFF0000);
    drawRect(cx + 1, cy - 3, 2, 2, 0xFFFF0000);
}

int checkCollision(float x, float y) {
    int cx = (int)(x / 8);
    int cy = (int)(y / 8);
    if (cx < 0 || cx >= 59 || cy < 0 || cy >= 31) return 1;
    if (room[cy][cx] == 1 || room[cy][cx] == 3) return 1;
    return 0;
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    
    maxRooms = rand() % 9 + 7; // Случайно от 7 до 15
    generateRoom();
    spawnEnemies();
    setPlayerPosition();
    
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        
        for (int i = 0; i < BUF_WIDTH * SCREEN_H; i++) frameBuffer[i] = 0xFF1A1A2E;

        // 1. Движение
        float moveX = 0, moveY = 0;
        if (pad.Lx < 64) moveX = -3.0f;
        if (pad.Lx > 192) moveX = 3.0f;
        if (pad.Ly < 64) moveY = -3.0f;
        if (pad.Ly > 192) moveY = 3.0f;

        if (!checkCollision(player.x + moveX, player.y)) player.x += moveX;
        if (!checkCollision(player.x, player.y + moveY)) player.y += moveY;

        // 2. Переход через дверь
        if (enemyCount == 0 || isTreasureRoom) {
            int cx = (int)(player.x / 8);
            int cy = (int)(player.y / 8);
            int wantExit = 0;
            
            // Проверяем, у какой двери мы стоим и куда жмем
            if (exitDoorDir == 0 && cx >= 57 && pad.Lx > 192) wantExit = 1;
            if (exitDoorDir == 1 && cx <= 1 && pad.Lx < 64) wantExit = 1;
            if (exitDoorDir == 2 && cy <= 1 && pad.Ly < 64) wantExit = 1;
            if (exitDoorDir == 3 && cy >= 29 && pad.Ly > 192) wantExit = 1;

            if (wantExit) {
                currentRoom++;
                if (currentRoom >= maxRooms) {
                    // Победа! (Перезапуск для простоты)
                    currentRoom = 0;
                    maxRooms = rand() % 9 + 7;
                }
                
                // Вход в новую комнату осуществляется с противоположной стороны от выхода
                enterDoorDir = (exitDoorDir + 2) % 4; 
                
                generateRoom(); 
                spawnEnemies(); 
                setPlayerPosition();
            }
        }

        // 3. Стрельба
        float shotDx = 0, shotDy = 0;
        int wantShoot = 0;
        if (pad.Buttons & PSP_CTRL_TRIANGLE) { shotDy = -7.0f; wantShoot = 1; }
        if (pad.Buttons & PSP_CTRL_CROSS)    { shotDy = 7.0f;  wantShoot = 1; }
        if (pad.Buttons & PSP_CTRL_SQUARE)   { shotDx = -7.0f; wantShoot = 1; }
        if (pad.Buttons & PSP_CTRL_CIRCLE)   { shotDx = 7.0f;  wantShoot = 1; }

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

        // 4. Пули
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || checkCollision(bullets[i].x, bullets[i].y)) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                for(int e = 0; e < enemyCount; e++) {
                    if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 12 && fabs(bullets[i].y - enemies[e].y) < 12) {
                        enemies[e].hp = 0;
                        enemies[e].isDead = 1;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--; break;
                    }
                }
            }
        }

        // 5. Враги
        int aliveEnemies = 0;
        for (int e = 0; e < enemyCount; e++) {
            if (enemies[e].hp > 0) {
                aliveEnemies++;
                float dx = player.x - enemies[e].x;
                float dy = player.y - enemies[e].y;
                float dist = sqrtf(dx*dx + dy*dy);
                float speed = (enemies[e].type == 1) ? 2.5f : 1.5f;

                if (dist > 0 && dist < 250) {
                    float angle = atan2f(dy, dx);
                    float nextX = enemies[e].x + cosf(angle) * speed;
                    float nextY = enemies[e].y + sinf(angle) * speed;
                    if (!checkCollision(nextX, enemies[e].y)) enemies[e].x = nextX;
                    if (!checkCollision(enemies[e].x, nextY)) enemies[e].y = nextY;
                }
                if (dist < 15 && enemies[e].lastHit <= 0) {
                    player.hp -= 1;
                    enemies[e].lastHit = 60;
                }
                if (enemies[e].lastHit > 0) enemies[e].lastHit--;
            }
        }
        enemyCount = aliveEnemies; 

        // 6. Отрисовка
        // Пол (Плитка)
        for (int y = 1; y < 30; y++) {
            for (int x = 1; x < 58; x++) {
                if ((x + y) % 2 == 0) drawRect(x * 8, y * 8, 8, 8, 0xFF20202E);
            }
        }

        // Кровь
        for (int e = 0; e < enemyCount; e++) {
            if (enemies[e].isDead) {
                drawCircle((int)enemies[e].x, (int)enemies[e].y, 8, 0xFF880000); 
            }
        }

        // Стены, двери и препятствия
        for (int y = 0; y < 31; y++) {
            for (int x = 0; x < 59; x++) {
                if (room[y][x] == 1) {
                    drawRect(x * 8, y * 8, 8, 8, 0xFF444444); 
                    drawRect(x * 8, y * 8, 8, 1, 0xFF666666); // Обводка сверху
                } else if (room[y][x] == 2) {
                    unsigned int doorColor = (enemyCount == 0) ? 0xFF222222 : 0xFF000000; 
                    drawRect(x * 8, y * 8, 8, 8, doorColor);
                    // Ручка двери
                    drawRect(x * 8 + (x < 59/2 ? 6 : 1), y * 8 + 3, 1, 2, 0xFFFFD700);
                } else if (room[y][x] == 5) {
                    drawRect(x * 8, y * 8, 8, 8, 0xFFFFD700); 
                    drawRect(x * 8 + (x < 59/2 ? 6 : 1), y * 8 + 3, 1, 2, 0xFF000000);
                } else if (room[y][x] == 3) {
                    drawCircle(x * 8 + 4, y * 8 + 4, 6, 0xFF666666);
                    drawRect(x * 8 + 2, y * 8 + 2, 2, 2, 0xFF888888); // Блик на камне
                } else if (room[y][x] == 4) {
                    drawCircle(x * 8 + 4, y * 8 + 4, 6, 0xFFFF8800);
                    drawCircle(x * 8 + 4, y * 8 + 4, 3, 0xFFFFFF00);
                }
            }
        }

        drawIsaac((int)player.x, (int)player.y);

        for (int e = 0; e < enemyCount; e++) {
            if (enemies[e].hp > 0) {
                if (enemies[e].type == 0) drawFly((int)enemies[e].x, (int)enemies[e].y);
                else drawSpider((int)enemies[e].x, (int)enemies[e].y);
            }
        }

        for (int i = 0; i < bulletCount; i++) {
            drawCircle((int)bullets[i].x, (int)bullets[i].y, 3, 0xFF00FFFF);
        }

        // Интерфейс (Сердечки)
        int heartX = 10;
        for (int i = 0; i < 3; i++) {
            drawRect(heartX, 10, 8, 8, 0xFFFF0000);
            drawRect(heartX + 8, 10, 8, 8, 0xFFFF0000);
            drawRect(heartX + 2, 18, 12, 4, 0xFFFF0000);
            drawRect(heartX + 4, 22, 8, 4, 0xFFFF0000);
            drawRect(heartX + 6, 26, 4, 4, 0xFFFF0000);
            
            int thisHeart = player.hp - (i * 2);
            if (thisHeart <= 0) {
                drawRect(heartX + 2, 12, 12, 6, 0xFF000000);
                drawRect(heartX + 4, 18, 8, 4, 0xFF000000);
            } else if (thisHeart == 1) {
                drawRect(heartX + 8, 12, 6, 6, 0xFF000000);
                drawRect(heartX + 6, 18, 6, 4, 0xFF000000);
            }
            heartX += 24;
        }

        // Смерть
        if (player.hp <= 0) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88000000);
            if (pad.Buttons & PSP_CTRL_START) {
                player.hp = 6; 
                currentRoom = 0;
                maxRooms = rand() % 9 + 7; // Новый забег
                generateRoom();
                spawnEnemies();
                setPlayerPosition();
                bulletCount = 0;
            }
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
