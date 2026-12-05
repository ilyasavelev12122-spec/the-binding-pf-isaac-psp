#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <math.h>

PSP_MODULE_INFO("HotlinePSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define printf pspDebugScreenPrintf
#define SCREEN_W 480
#define SCREEN_H 272

typedef struct { float x, y, angle; int hp; int lastShot; } Player;
typedef struct { float x, y; int hp; int lastShot; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

Player player = { 240, 136, 0, 100, 0 };
Enemy enemies[2] = { {100, 100, 1, 0}, {380, 200, 1, 0} };
Bullet bullets[30];
int bulletCount = 0;

int checkWallCollision(float x, float y) {
    if (x < 10 || x > SCREEN_W - 20 || y < 10 || y > SCREEN_H - 20) return 1;
    return 0;
}

int main() {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    SceCtrlData pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        pspDebugScreenClear();
        
        float moveX = 0, moveY = 0;
        if (pad.Buttons & PSP_CTRL_LEFT) moveX = -3.0f;
        if (pad.Buttons & PSP_CTRL_RIGHT) moveX = 3.0f;
        if (pad.Buttons & PSP_CTRL_UP) moveY = -3.0f;
        if (pad.Buttons & PSP_CTRL_DOWN) moveY = 3.0f;

        if (!checkWallCollision(player.x + moveX, player.y)) player.x += moveX;
        if (!checkWallCollision(player.x, player.y + moveY)) player.y += moveY;

        if (pad.Buttons & PSP_CTRL_SQUARE) player.angle -= 0.1f;
        if (pad.Buttons & PSP_CTRL_CIRCLE) player.angle += 0.1f;

        if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 30) {
            bullets[bulletCount].x = player.x;
            bullets[bulletCount].y = player.y;
            bullets[bulletCount].dx = cosf(player.angle) * 6.0f;
            bullets[bulletCount].dy = sinf(player.angle) * 6.0f;
            bullets[bulletCount].life = 60;
            bullets[bulletCount].enemy = 0;
            bulletCount++;
            player.lastShot = 15;
        }
        if (player.lastShot > 0) player.lastShot--;

        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || checkWallCollision(bullets[i].x, bullets[i].y)) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                if (!bullets[i].enemy) {
                    for(int e = 0; e < 2; e++) {
                        if (enemies[e].hp > 0 && fabs(bullets[i].x - enemies[e].x) < 12 && fabs(bullets[i].y - enemies[e].y) < 12) {
                            enemies[e].hp = 0;
                            for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                            bulletCount--; i--; break;
                        }
                    }
                } else {
                    if (fabs(bullets[i].x - player.x) < 12 && fabs(bullets[i].y - player.y) < 12) {
                        player.hp -= 20;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--;
                    }
                }
            }
        }

        for (int e = 0; e < 2; e++) {
            if (enemies[e].hp > 0) {
                enemies[e].lastShot++;
                if (enemies[e].lastShot > 120 && bulletCount < 30) {
                    float angleToPlayer = atan2f(player.y - enemies[e].y, player.x - enemies[e].x);
                    bullets[bulletCount].x = enemies[e].x;
                    bullets[bulletCount].y = enemies[e].y;
                    bullets[bulletCount].dx = cosf(angleToPlayer) * 3.5f;
                    bullets[bulletCount].dy = sinf(angleToPlayer) * 3.5f;
                    bullets[bulletCount].life = 100;
                    bullets[bulletCount].enemy = 1;
                    bulletCount++;
                    enemies[e].lastShot = 0;
                }
            }
        }

        // Отрисовка (Символы с цветом)
        pspDebugScreenSetTextColor(0x0000FF); // Синий
        for (int i = 0; i < SCREEN_W; i += 8) {
            pspDebugScreenSetXY(i/8, 0); printf("#");
            pspDebugScreenSetXY(i/8, 33); printf("#");
        }
        for (int i = 0; i < SCREEN_H; i += 8) {
            pspDebugScreenSetXY(0, i/8); printf("#");
            pspDebugScreenSetXY(59, i/8); printf("#");
        }

        pspDebugScreenSetTextColor(0xFFFFFF); // Белый
        pspDebugScreenSetXY((int)(player.x / 8), (int)(player.y / 8));
        printf("@");

        pspDebugScreenSetTextColor(0xFF0000); // Красный
        for (int e = 0; e < 2; e++) {
            if (enemies[e].hp > 0) {
                pspDebugScreenSetXY((int)(enemies[e].x / 8), (int)(enemies[e].y / 8));
                printf("E");
            }
        }

        pspDebugScreenSetTextColor(0xFFFF00); // Желтый
        for (int i = 0; i < bulletCount; i++) {
            pspDebugScreenSetXY((int)(bullets[i].x / 8), (int)(bullets[i].y / 8));
            printf("*");
        }

        pspDebugScreenSetXY(0, 0);
        pspDebugScreenSetTextColor(0xFFFFFF);
        printf("HP: %d | Bullets: %d", player.hp, bulletCount);

        if (player.hp <= 0) {
            pspDebugScreenClear();
            pspDebugScreenSetXY(20, 15);
            printf("GAME OVER! Press START");
            sceDisplayWaitVblankStart();
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            player.hp = 100; player.x = 240; player.y = 136;
            enemies[0].hp = 1; enemies[1].hp = 1;
            bulletCount = 0;
        }

        sceDisplayWaitVblankStart();
    }
    return 0;
}
