#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <math.h>

PSP_MODULE_INFO("HotlinePSP", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512

static unsigned int __attribute__((aligned(16))) list[262144];
unsigned int __attribute__((aligned(16))) frameBuffer[BUF_WIDTH * SCREEN_H];

typedef struct { float x, y, angle; int hp; int lastShot; } Player;
typedef struct { float x, y; int hp; int lastShot; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

// Структура для рисования (Vertex)
typedef struct {
    short x, y;
    unsigned int color;
} Vertex;

Player player = { 240, 136, 0, 100, 0 };
Enemy enemies[2] = { {100, 100, 1, 0}, {380, 200, 1, 0} };
Bullet bullets[30];
int bulletCount = 0;

int checkWallCollision(float x, float y) {
    if (x < 10 || x > SCREEN_W - 20 || y < 10 || y > SCREEN_H - 20) return 1;
    return 0;
}

// Исправленная функция рисования
void drawRect(float x, float y, float w, float h, unsigned int color) {
    Vertex* vertices = (Vertex*)sceGuGetMemory(2 * sizeof(Vertex));
    vertices[0].x = x;
    vertices[0].y = y;
    vertices[0].color = color;
    vertices[1].x = x + w;
    vertices[1].y = y + h;
    vertices[1].color = color;
    
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, vertices);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    // Инициализация графики
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, (void*)0x88000, BUF_WIDTH);
    sceGuDepthBuffer((void*)0x110000, BUF_WIDTH);
    sceGuOffset(2048 - (SCREEN_W/2), 2048 - (SCREEN_H/2));
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    SceCtrlData pad;

    while (1) {
        sceGuStart(GU_DIRECT, list);
        sceGuClearColor(0xFF000000);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        
        sceCtrlReadBufferPositive(&pad, 1);
        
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

        // --- ОТРИСОВКА ---
        drawRect(0, 0, SCREEN_W, 10, 0xFF0000FF);
        drawRect(0, SCREEN_H - 10, SCREEN_W, 10, 0xFF0000FF);
        drawRect(0, 0, 10, SCREEN_H, 0xFF0000FF);
        drawRect(SCREEN_W - 10, 0, 10, SCREEN_H, 0xFF0000FF);

        drawRect(player.x - 5, player.y - 5, 10, 10, 0xFFFFFFFF);
        
        for (int e = 0; e < 2; e++) {
            if (enemies[e].hp > 0) {
                drawRect(enemies[e].x - 5, enemies[e].y - 5, 10, 10, 0xFFFF0000);
            }
        }

        for (int i = 0; i < bulletCount; i++) {
            drawRect(bullets[i].x - 2, bullets[i].y - 2, 4, 4, 0xFFFFFF00);
        }

        drawRect(15, 15, 100, 10, 0xFF0000FF);
        drawRect(15, 15, player.hp, 10, 0xFFFF0000);

        if (player.hp <= 0) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88000000);
            sceGuFinish();
            sceGuSync(0, 0);
            sceDisplayWaitVblankStart();
            sceGuSwapBuffers();
            
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            player.hp = 100; player.x = 240; player.y = 136;
            enemies[0].hp = 1; enemies[1].hp = 1;
            bulletCount = 0;
            continue;
        }

        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }
    return 0;
}
