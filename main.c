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
typedef struct { float x, y; int hp; int lastHit; int isDead; int type; float jumpTimer; } Enemy;
typedef struct { float x, y, dx, dy; int life; } Bullet;

Player player = { 240, 136, 6, 0 }; 
Enemy enemies[10]; 
int enemyCount = 0; 
Bullet bullets[30];
int bulletCount = 0;

// 0 - пусто, 1 - стена, 2 - обычная дверь, 3 - камень, 4 - костер, 5 - желтая дверь
int room[31][59];
int currentRoom = 0;
int maxRooms = 0; 
int isTreasureRoom = 0;
int isBossRoom = 0;

int exitDoorDir = 0;
int enterDoorDir = 0;

void generateRoom() {
    for (int y = 0; y < 31; y++) {
        for (int x = 0; x < 59; x++) {
            if (x == 0 || x == 58 || y == 0 || y == 30) room[y][x] = 1;
            else room[y][x] = 0;
        }
    }
    
    exitDoorDir = rand() % 4;
    
    // Входная дверь
    if (currentRoom > 0) {
        if (enterDoorDir == 0) { room[15][0] = 2; room[16][0] = 2; } 
        if (enterDoorDir == 1) { room[15][58] = 2; room[16][58] = 2; } 
        if (enterDoorDir == 2) { room[0][29] = 2; room[0][30] = 2; } 
        if (enterDoorDir == 3) { room[30][29] = 2; room[30][30] = 2; } 
    }

    // Выходная дверь
    if (currentRoom < maxRooms - 1) {
        if (exitDoorDir == 0) { room[15][58] = 2; room[16][58] = 2; }
        if (exitDoorDir == 1) { room[15][0] = 2; room[16][0] = 2; }
        if (exitDoorDir == 2) { room[0][29] = 2; room[0][30] = 2; }
        if (exitDoorDir == 3) { room[30][29] = 2; room[30][30] = 2; }
    }

    // Контент
    isBossRoom = (currentRoom == maxRooms - 1); // Последняя комната - босс
    isTreasureRoom = (!isBossRoom && currentRoom > 0 && currentRoom % 3 == 0);

    if (isBossRoom) {
        // Комната босса пустая (босс появится через spawnEnemies)
    } else if (isTreasureRoom) {
        if (exitDoorDir == 0) { room[15][58] = 5; room[16][58] = 5; }
        if (exitDoorDir == 1) { room[15][0] = 5; room[16][0] = 5; }
        if (exitDoorDir == 2) { room[0][29] = 5; room[0][30] = 5; }
        if (exitDoorDir == 3) { room[30][29] = 5; room[30][30] = 5; }
        room[15][29] = 3;
    } else if (currentRoom > 0) {
        int numRocks = rand() % 3 + 1;
        for (int i = 0; i < numRocks; i++) {
            int rx = rand() % 50 + 5;
            int ry = rand() % 25 + 3;
            if (room[ry][rx] == 0) room[ry][rx] = 3;
        }
        if (rand() % 2 == 0) {
            int fx = rand() % 50 + 5;
            int fy = rand() % 25 + 3;
            if (room[fy][fx] == 0) room[fy][fx] = 4;
        }
    }
}

void spawnEnemies() {
    enemyCount = 0;
    if (isTreasureRoom || currentRoom == 0) return;

    if (isBossRoom) {
        enemyCount = 1;
        enemies[0].x = 300; enemies[0].y = 136;
        enemies[0].hp = 5; // Босс живучий
        enemies[0].lastHit = 0;
        enemies[0].isDead = 0;
        enemies[0].type = 2; // Тип 2 = Монстро
        enemies[0].jumpTimer = 0;
    } else {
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
}

void setPlayerPosition() {
    if (currentRoom == 0) { player.x = 60; player.y = 136; return; }
    if (enterDoorDir == 0) { player.x = 30; player.y = 136; }
    if (enterDoorDir == 1) { player.x = 450; player.y = 136; }
    if (enterDoorDir == 2) { player.x = 240; player.y = 30; }
    if (enterDoorDir == 3) { player.x = 240; player.y = 240; }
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
    // Тело
    drawCircle(cx, cy + 2, 7, 0xFFF5CBA7); 
    // Голова
    drawCircle(cx, cy - 5, 6, 0xFFFFE0B2);
    // Глаза
    drawRect(cx - 3, cy - 7, 2, 3, 0xFF000000);
    drawRect(cx + 2, cy - 7, 2, 3, 0xFF000000);
    // Рот (открыт)
    drawRect(cx - 1, cy - 2, 3, 2, 0xFF880000);
}

void drawFly(int cx, int cy) {
    drawCircle(cx - 5, cy - 5, 4, 0x88FFFFFF);
    drawCircle(cx + 5, cy - 5, 4, 0x88FFFFFF);
    drawCircle(cx, cy, 6, 0xFF000000);
    drawRect(cx - 3, cy - 3, 2, 2, 0xFFFF0000);
    drawRect(cx + 2, cy - 3, 2, 2, 0xFFFF0000);
}

void drawSpider(int cx, int cy) {
    // Лапки
    for(int i=0; i<4; i++) {
        drawRect(cx - 10 + i*6, cy - 8, 2, 16, 0xFF222222);
    }
    // Тело
    drawCircle(cx, cy, 6, 0xFF444444);
    // Глаза
    drawRect(cx - 3, cy - 2, 2, 2, 0xFFFF0000);
    drawRect(cx + 2, cy - 2, 2, 2, 0xFFFF0000);
}

void drawMonstro(int cx, int cy) {
    // Огромный рот
    drawCircle(cx, cy, 18, 0xFFF5CBA7);
    drawCircle(cx, cy + 2, 12, 0xFF880000); // Внутри рта
    // Зубы
    for(int i=0; i<6; i++) {
        drawRect(cx - 10 + i*4, cy + 2, 2, 4, 0xFFFFFFFF);
        drawRect(cx - 10 + i*4, cy + 10, 2, 4, 0xFFFFFFFF);
    }
    // Глаза
    drawRect(cx - 10, cy - 10, 4, 4, 0xFF000000);
    drawRect(cx + 6, cy - 10, 4, 4, 0xFF000000);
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
    
    maxRooms = rand() % 5 + 5; // 5-9 комнат, чтобы быстрее дойти до босса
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
        if (enemyCount == 0 || isTreasureRoom || isBossRoom) { // В комнате босса двери закрыты до убийства
            int cx = (int)(player.x / 8);
            int cy = (int)(player.y / 8);
            int wantExit = 0;
            
            if (exitDoorDir == 0 && cx >= 57 && pad.Lx > 192) wantExit = 1;
            if (exitDoorDir == 1 && cx <= 1 && pad.Lx < 64) wantExit = 1;
            if (exitDoorDir == 2 && cy <= 1 && pad.Ly < 64) wantExit = 1;
            if (exitDoorDir == 3 && cy >= 29 && pad.Ly > 192) wantExit = 1;

            if (wantExit) {
                currentRoom++;
                if (currentRoom >= maxRooms) {
                    currentRoom = 0;
                    maxRooms = rand() % 5 + 5; // Новый забег
                }
                
                // ИСПРАВЛЕНИЕ: Если вышли направо, заходим слева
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
                    if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 15 && fabs(bullets[i].y - enemies[e].y) < 15) {
                        enemies[e].hp -= 1;
                        if (enemies[e].hp <= 0) enemies[e].isDead = 1;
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

                if (enemies[e].type == 2) { // БОСС МОНСТРО
                    enemies[e].jumpTimer += 1.0f;
                    // Прыжок на игрока каждые 3 секунды
                    if (enemies[e].jumpTimer > 180) {
                        enemies[e].x = player.x;
                        enemies[e].y = player.y - 50;
                        enemies[e].jumpTimer = 0;
                    }
                    // Стреляет веером
                    if (enemies[e].jumpTimer > 30 && enemies[e].jumpTimer < 35) {
                        if (bulletCount < 20) {
                            for(int i=-2; i<=2; i++) {
                                bullets[bulletCount].x = enemies[e].x;
                                bullets[bulletCount].y = enemies[e].y;
                                bullets[bulletCount].dx = i * 2.0f;
                                bullets[bulletCount].dy = 4.0f;
                                bullets[bulletCount].life = 60;
                                bulletCount++;
                            }
                        }
                    }
                } else { // Обычные враги
                    float speed = (enemies[e].type == 1) ? 2.5f : 1.5f;
                    if (dist > 0 && dist < 250) {
                        float angle = atan2f(dy, dx);
                        float nextX = enemies[e].x + cosf(angle) * speed;
                        float nextY = enemies[e].y + sinf(angle) * speed;
                        if (!checkCollision(nextX, enemies[e].y)) enemies[e].x = nextX;
                        if (!checkCollision(enemies[e].x, nextY)) enemies[e].y = nextY;
                    }
                }
                
                if (dist < 20 && enemies[e].lastHit <= 0) {
                    player.hp -= 1;
                    enemies[e].lastHit = 60;
                }
                if (enemies[e].lastHit > 0) enemies[e].lastHit--;
            }
        }
        enemyCount = aliveEnemies; 

        // 6. Отрисовка
        // Пол
        for (int y = 1; y < 30; y++) {
            for (int x = 1; x < 58; x++) {
                if ((x + y) % 2 == 0) drawRect(x * 8, y * 8, 8, 8, 0xFF20202E);
            }
        }

        // Стены, двери, камни
        for (int y = 0; y < 31; y++) {
            for (int x = 0; x < 59; x++) {
                if (room[y][x] == 1) {
                    drawRect(x * 8, y * 8, 8, 8, 0xFF444444); 
                    drawRect(x * 8, y * 8, 8, 1, 0xFF666666);
                } else if (room[y][x] == 2 || room[y][x] == 5) {
                    // Дверь
                    unsigned int doorColor = (room[y][x] == 5) ? 0xFFFFD700 : ((enemyCount == 0) ? 0xFF222222 : 0xFF000000);
                    drawRect(x * 8, y * 8, 8, 8, doorColor);
                    if (room[y][x] == 2) {
                        // Петли
                        if (y == 15) drawRect(x*8+2, y*8+2, 2, 2, 0xFFAAAAAA);
                        if (y == 15) drawRect(x*8+2, y*8+6, 2, 2, 0xFFAAAAAA);
                    }
                } else if (room[y][x] == 3) {
                    // Камень (более реалистичный)
                    drawCircle(x * 8 + 4, y * 8 + 5, 6, 0xFF555555);
                    drawCircle(x * 8 + 3, y * 8 + 4, 3, 0xFF777777); // Блик
                    drawRect(x * 8 + 1, y * 8 + 7, 6, 1, 0xFF333333); // Тень
                } else if (room[y][x] == 4) {
                    // Костер
                    drawRect(x * 8 + 2, y * 8 + 6, 4, 2, 0xFF886644); // Дрова
                    drawCircle(x * 8 + 4, y * 8 + 4, 4, 0xFFFF8800); // Огонь
                    drawCircle(x * 8 + 4, y * 8 + 4, 2, 0xFFFFFF00); // Искра
                }
            }
        }

        // Кровь (под всеми)
        for (int e = 0; e < enemyCount; e++) {
            if (enemies[e].isDead) {
                drawCircle((int)enemies[e].x, (int)enemies[e].y, 10, 0xFF660000); 
            }
        }

        drawIsaac((int)player.x, (int)player.y);

        for (int e = 0; e < enemyCount; e++) {
            if (enemies[e].hp > 0) {
                if (enemies[e].type == 0) drawFly((int)enemies[e].x, (int)enemies[e].y);
                else if (enemies[e].type == 1) drawSpider((int)enemies[e].x, (int)enemies[e].y);
                else if (enemies[e].type == 2) drawMonstro((int)enemies[e].x, (int)enemies[e].y);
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
                maxRooms = rand() % 5 + 5; 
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
