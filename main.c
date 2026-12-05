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

typedef struct {
    short x, y;
    unsigned int color;
} Vertex;

typedef struct { float x, y, angle; int hp; int lastShot; int isDead; } Player;
typedef struct { float x, y; int hp; int lastShot; int isDead; } Enemy;
typedef struct { float x, y, dx, dy; int life, enemy; } Bullet;

Player player = { 240, 136, 0, 100, 0, 0 };
Enemy enemies[3] = { 
    {100, 100, 1, 0, 0}, 
    {380, 200, 1, 0, 0},
    {240, 50, 1, 0, 0}
};
Bullet bullets[30];
int bulletCount = 0;

// Массив для двух вершин (прямоугольник)
Vertex rectVertices[2] __attribute__((aligned(16)));

int checkWallCollision(float x, float y) {
    if (x < 10 || x > SCREEN_W - 20 || y < 10 || y > SCREEN_H - 20) return 1;
    return 0;
}

void drawRect(float x, float y, float w, float h, unsigned int color) {
    rectVertices[0].x = x;
    rectVertices[0].y = y;
    rectVertices[0].color = color;
    rectVertices[1].x = x + w;
    rectVertices[1].y = y + h;
    rectVertices[1].color = color;
    
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, rectVertices);
}

int main() {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    
    void* frameBuffer = (void*)0;
    void* depthBuffer = (void*)0x110000;
    
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, frameBuffer, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, frameBuffer, BUF_WIDTH);
    sceGuDepthBuffer(depthBuffer, BUF_WIDTH);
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
        sceGuClearColor(0xFF1A1A2E);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        
        sceCtrlReadBufferPositive(&pad, 1);
        
        // --- УПРАВЛЕНИЕ ---
        if (!player.isDead) {
            float moveX = 0, moveY = 0;
            if (pad.Buttons & PSP_CTRL_LEFT) moveX = -3.0f;
            if (pad.Buttons & PSP_CTRL_RIGHT) moveX = 3.0f;
            if (pad.Buttons & PSP_CTRL_UP) moveY = -3.0f;
            if (pad.Buttons & PSP_CTRL_DOWN) moveY = 3.0f;

            if (!checkWallCollision(player.x + moveX, player.y)) player.x += moveX;
            if (!checkWallCollision(player.x, player.y + moveY)) player.y += moveY;

            player.angle = atan2f(pad.Ly - 128, pad.Lx - 128);

            if ((pad.Buttons & PSP_CTRL_CROSS) && player.lastShot <= 0 && bulletCount < 30) {
                bullets[bulletCount].x = player.x;
                bullets[bulletCount].y = player.y;
                bullets[bulletCount].dx = cosf(player.angle) * 8.0f;
                bullets[bulletCount].dy = sinf(player.angle) * 8.0f;
                bullets[bulletCount].life = 60;
                bullets[bulletCount].enemy = 0;
                bulletCount++;
                player.lastShot = 10;
            }
            if (player.lastShot > 0) player.lastShot--;
        }

        // --- ПУЛИ ---
        for (int i = 0; i < bulletCount; i++) {
            bullets[i].x += bullets[i].dx;
            bullets[i].y += bullets[i].dy;
            bullets[i].life--;
            
            if (bullets[i].life <= 0 || checkWallCollision(bullets[i].x, bullets[i].y)) {
                for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                bulletCount--; i--;
            } else {
                if (!bullets[i].enemy) {
                    for(int e = 0; e < 3; e++) {
                        if (!enemies[e].isDead && fabs(bullets[i].x - enemies[e].x) < 12 && fabs(bullets[i].y - enemies[e].y) < 12) {
                            enemies[e].isDead = 1;
                            for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                            bulletCount--; i--; break;
                        }
                    }
                } else {
                    if (!player.isDead && fabs(bullets[i].x - player.x) < 12 && fabs(bullets[i].y - player.y) < 12) {
                        player.hp -= 100;
                        player.isDead = 1;
                        for (int j = i; j < bulletCount - 1; j++) bullets[j] = bullets[j+1];
                        bulletCount--; i--;
                    }
                }
            }
        }

        // --- ВРАГИ ---
        for (int e = 0; e < 3; e++) {
            if (!enemies[e].isDead) {
                float dist = sqrtf(pow(player.x - enemies[e].x, 2) + pow(player.y - enemies[e].y, 2));
                if (dist < 250 && !player.isDead) {
                    enemies[e].lastShot++;
                    if (enemies[e].lastShot > 60 && bulletCount < 30) {
                        float angleToPlayer = atan2f(player.y - enemies[e].y, player.x - enemies[e].x);
                        bullets[bulletCount].x = enemies[e].x;
                        bullets[bulletCount].y = enemies[e].y;
                        bullets[bulletCount].dx = cosf(angleToPlayer) * 5.0f;
                        bullets[bulletCount].dy = sinf(angleToPlayer) * 5.0f;
                        bullets[bulletCount].life = 100;
                        bullets[bulletCount].enemy = 1;
                        bulletCount++;
                        enemies[e].lastShot = 0;
                    }
                }
            }
        }

        // --- ОТРИСОВКА ---
        drawRect(0, 0, SCREEN_W, 10, 0xFF0000FF);
        drawRect(0, SCREEN_H - 10, SCREEN_W, 10, 0xFF0000FF);
        drawRect(0, 0, 10, SCREEN_H, 0xFF0000FF);
        drawRect(SCREEN_W - 10, 0, 10, SCREEN_H, 0xFF0000FF);

        for (int e = 0; e < 3; e++) {
            if (!enemies[e].isDead) drawRect(enemies[e].x - 6, enemies[e].y - 6, 12, 12, 0xFFFF0000);
            else drawRect(enemies[e].x - 6, enemies[e].y - 6, 12, 12, 0xFF640000);
        }

        if (!player.isDead) drawRect(player.x - 6, player.y - 6, 12, 12, 0xFFFFFFFF);

        for (int i = 0; i < bulletCount; i++) {
            if (bullets[i].enemy) drawRect(bullets[i].x - 2, bullets[i].y - 2, 4, 4, 0xFFFF0000);
            else drawRect(bullets[i].x - 2, bullets[i].y - 2, 4, 4, 0xFFFFFF00);
        }

        drawRect(15, 15, 100, 10, 0xFFFF0000);
        drawRect(15, 15, player.hp, 10, 0xFF00FF00);

        if (player.isDead) {
            drawRect(0, 0, SCREEN_W, SCREEN_H, 0x88000000);
            sceGuFinish();
            sceGuSync(0, 0);
            sceDisplayWaitVblankStart();
            sceGuSwapBuffers();
            while (!(pad.Buttons & PSP_CTRL_START)) { sceCtrlReadBufferPositive(&pad, 1); }
            player.hp = 100; player.isDead = 0; player.x = 240; player.y = 136;
            for(int e = 0; e < 3; e++) { enemies[e].hp = 1; enemies[e].isDead = 0; }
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
