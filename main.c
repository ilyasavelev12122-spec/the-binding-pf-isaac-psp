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
typedef struct { float x, y; int hp; int lastHit; int isDead; } Enemy;
typedef struct { float x, y, dx, dy; int life; } Bullet;
// Новые структуры для препятствий
typedef struct { float x, y; } Rock;
typedef struct { float x, y; } Fire;

Player player = { 240, 136, 6, 0 }; 
Enemy enemies[3]; 
int enemyCount = 0; 

// Массивы препятствий
Rock rocks[5];
int rockCount = 0;
Fire fires[3];
int fireCount = 0;

Bullet bullets[30];
int bulletCount = 0;

// 0 - пусто, 1 - стена, 2 - дверь, 3 - камень, 4 - костер
int room[31][59];
int currentRoom = 0;

void generateRoom() {
    for (int y = 0; y < 31; y++) {
        for (int x = 0; x < 59; x++) {
            if (x == 0 || x == 58 || y == 0 || y == 30) room[y][x] = 1;
            else room[y][x] = 0;
        }
    }
    room[15][58] = 2;
    room[16][58] = 2;
    
    player.x = 60;
    player.y = 136;
    
    // Генерация препятствий (только если это не первая комната)
    rockCount = 0;
    fireCount = 0;
    
    if (currentRoom > 0) {
        // Камни (2 штуки)
        rocks[0].x = 150; rocks[0].y = 100; room[100/8][150/8] = 3;
        rocks[1].x = 350; rocks[1].y = 180; room[180/8][350/8] = 3;
        rockCount = 2;
        
        // Костер (1 штука)
        fires[0].x = 250; fires[0].y = 136; room[136/8][250/8] = 4;
        fireCount = 1;
    }
}

void spawnEnemies() {
    enemyCount = 0;
    if (currentRoom == 0) {
        enemyCount = 0;
    } else {
        enemyCount = 3;
        enemies[0].x = 200; enemies[0].y = 100; enemies[0].hp = 1; enemies[0].lastHit = 0; enemies[0].isDead = 0;
        enemies[1].x = 450; enemies[1].y = 200; enemies[1].hp = 1; enemies[1].lastHit = 0; enemies[1].isDead = 0;
        enemies[2].x = 400; enemies[2].y = 80;  enemies[2].hp = 1; enemies[2].lastHit = 0; enemies[2].isDead = 0;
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

int checkCollision(float x, float y) {
    int cx = (int)(x / 8);
    int cy = (int)(y / 8);
    if (cx < 0 || cx >= 59 || cy < 0 || cy >= 31) return 1;
    if (room[cy][cx] == 1 || room[cy][cx] == 3) return 1; // Стены и камни
    return 0;
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    srand(time(NULL));
    
    generateRoom();
    spawnEnemies();
    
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

        // Проверка перехода в дверь (только если врагов нет)
        if (enemyCount == 0) {
            int cx = (int)(player.x / 8);
            int cy = (int)(player.y / 8);
            if (cx >= 57 && (pad.Lx > 192 || (pad.Buttons & PSP_CTRL_CIRCLE))) {
                currentRoom++;
                generateRoom(); 
                spawnEnemies(); 
                player.x = 30; 
                player.y = 136;
            }
        }

        // 2. Стрельба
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
                        enemies[e].isDead = 1;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--; break;
                    }
                }
            }
        }

        // 4. Враги (Мухи)
        int aliveEnemies = 0;
        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) {
                aliveEnemies++;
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
                if (dist < 15 && enemies[e].lastHit <= 0) {
                    player.hp -= 1;
                    enemies[e].lastHit = 60;
                }
                if (enemies[e].lastHit > 0) enemies[e].lastHit--;
            }
        }
        enemyCount = aliveEnemies; 

        // 5. Отрисовка
        // Кровь (Красная)
        for (int e = 0; e < 3; e++) {
            if (enemies[e].isDead) {
                drawCircle((int)enemies[e].x, (int)enemies[e].y, 8, 0xFF880000); 
            }
        }

        // Стены, двери и препятствия
        for (int y = 0; y < 31; y++) {
            for (int x = 0; x < 59; x++) {
                if (room[y][x] == 1) {
                    drawRect(x * 8, y * 8, 8, 8, 0xFF444444); 
                } else if (room[y][x] == 2) {
                    unsigned int doorColor = (enemyCount == 0) ? 0xFF222222 : 0xFF000000; 
                    drawRect(x * 8, y * 8, 8, 8, doorColor);
                } else if (room[y][x] == 3) {
                    // Камень (Серый квадрат с неровными краями)
                    drawCircle(x * 8 + 4, y * 8 + 4, 6, 0xFF666666);
                } else if (room[y][x] == 4) {
                    // Костер (Оранжевый круг с красными искрами)
                    drawCircle(x * 8 + 4, y * 8 + 4, 6, 0xFFFF8800);
                    drawCircle(x * 8 + 4, y * 8 + 4, 3, 0xFFFFFF00);
                }
            }
        }

        drawIsaac((int)player.x, (int)player.y);

        for (int e = 0; e < 3; e++) {
            if (enemies[e].hp > 0) drawFly((int)enemies[e].x, (int)enemies[e].y);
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
                player.hp = 6; player.x = 60; player.y = 136;
                currentRoom = 0;
                generateRoom();
                spawnEnemies();
                bulletCount = 0;
            }
        }

        sceDisplaySetFrameBuf(frameBuffer, BUF_WIDTH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
        sceDisplayWaitVblankStart();
    }
    return 0;
}
