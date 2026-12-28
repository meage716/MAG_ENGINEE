#include "../src/engine/mag_advanced.h"

static f32 player_x = 80, player_y = 350, patrol_y = 150, patrol_dir = 1;
static const f32 coin_x[5] = {210, 430, 650, 860, 1160};
static const f32 coin_y[5] = {220, 510, 220, 510, 350};
static bool collected[5], paused;
static int score, status, lives = 3; // status: 0 oyun, 1 zafer, 2 yenilgi.
static f32 facing_x = 1, facing_y, dash_x, dash_y;
static f32 dash_left, dash_cooldown, protection;

static void Restart(void) {
    player_x = 80; player_y = 350; patrol_y = 150; patrol_dir = 1;
    score = 0; status = 0; lives = 3; paused = false;
    facing_x = 1; facing_y = dash_x = dash_y = 0;
    dash_left = dash_cooldown = protection = 0;
    for (int i = 0; i < 5; ++i) collected[i] = false;
}

static void Dash(void) {
    if (dash_cooldown > 0) return;
    dash_x = facing_x; dash_y = facing_y;
    dash_left = 0.16f; dash_cooldown = 1.2f;
}

static void UpdateGame(f32 dt) {
    f32 dx = Clamp(Axis(KEY_A, KEY_D) + Axis(KEY_LEFT, KEY_RIGHT), -1, 1);
    f32 dy = Clamp(Axis(KEY_W, KEY_S) + Axis(KEY_UP, KEY_DOWN), -1, 1);
    if (dx && dy) { dx *= 0.70710678f; dy *= 0.70710678f; }
    if (dx || dy) { facing_x = dx; facing_y = dy; }
    if (Pressed(KEY_SPACE)) Dash();
    f32 dash_time = Clamp(dash_left, 0, dt);
    player_x = Clamp(player_x + dash_x * 720 * dash_time + dx * 240 * (dt - dash_time), 52, 1198);
    player_y = Clamp(player_y + dash_y * 720 * dash_time + dy * 240 * (dt - dash_time), 132, 598);
    dash_left = Clamp(dash_left - dt, 0, 0.16f);
    dash_cooldown = Clamp(dash_cooldown - dt, 0, 1.2f);
    protection = Clamp(protection - dt, 0, 1);
    patrol_y += patrol_dir * 180 * dt;
    if (patrol_y >= 530 || patrol_y <= 140) {
        patrol_y = Clamp(patrol_y, 140, 530);
        patrol_dir = -patrol_dir;
    }
    bool hit = Overlap(player_x, player_y, 30, 30, 530, patrol_y, 24, 100) ||
               Overlap(player_x, player_y, 30, 30, 920, 670 - patrol_y, 24, 100);
    if (hit && protection <= 0) {
        protection = 1;
        if (--lives == 0) status = 2;
    }
    for (int i = 0; i < 5 && !status; ++i) {
        if (!collected[i] && Overlap(player_x, player_y, 30, 30, coin_x[i], coin_y[i], 18, 18)) {
            collected[i] = true;
            if (++score == 5) status = 1;
        }
    }
}

void Game(void) {
    if (Pressed(KEY_R)) Restart();
    if (!status && Pressed(KEY_P)) paused = !paused;
    if (!status && !paused) UpdateGame(Clamp(DeltaTime(), 0, 0.05f));

    Clear(0x000B1120);
    Text(40, 28, 0x006AE4DE, "MAG / TOPLA VE KAC");
    Text(40, 64, 0x0094A3B8, "5 PARCA - 3 CAN - HIZLI ATILMA");
    Text(600, 28, 0x0094A3B8, "CAN");
    for (int i = 0; i < 3; ++i) Rect(600 + i * 32.0f, 58, 22, 12, i < lives ? 0x00F26B7A : 0x0026374E);
    Text(740, 28, 0x0094A3B8, "ATILMA");
    Rect(740, 58, 180, 12, 0x0026374E);
    Rect(740, 58, 180 * (1 - dash_cooldown / 1.2f), 12, 0x006AE4DE);
    Text(980, 28, 0x0094A3B8, "TOPLANAN");
    for (int i = 0; i < 5; ++i) Rect(980 + i * 42.0f, 58, 28, 12, i < score ? 0x00F9CC64 : 0x0026374E);
    Rect(40, 120, 1200, 520, 0x0026374E);
    Rect(44, 124, 1192, 512, 0x00111D30);
    for (int i = 1; i < 12; ++i) Rect(40 + i * 100.0f, 124, 1, 512, 0x0018273C);
    for (int i = 0; i < 5; ++i) {
        if (!collected[i]) {
            Rect(coin_x[i] - 4, coin_y[i] - 4, 26, 26, 0x0054432B);
            Rect(coin_x[i], coin_y[i], 18, 18, 0x00F9CC64);
        }
    }
    Rect(530, patrol_y, 24, 100, 0x00F26B7A);
    Rect(920, 670 - patrol_y, 24, 100, 0x00F26B7A);
    if (dash_left > 0) Rect(player_x - dash_x * 18, player_y - dash_y * 18, 30, 30, 0x003F8390);
    Rect(player_x - 3, player_y - 3, 36, 36, 0x00285965);
    Rect(player_x, player_y, 30, 30, protection > 0 && (int)(protection * 12) % 2 ? 0x00FFFFFF : 0x006AE4DE);
    Text(40, 672, 0x0094A3B8, "WASD / OKLAR - HAREKET    SPACE - ATILMA    P - DURAKLAT    R - YENIDEN");
    if (status || paused) {
        Rect(350, 270, 580, 160, 0x000B1120);
        Rect(350, 270, 580, 4, status == 2 ? 0x00F26B7A : 0x006AE4DE);
        Text(402, 308, 0x00D9E2EF, status == 1 ? "KAZANDIN - TUM PARCALAR SENDE" : (status == 2 ? "CANLAR BITTI - TEKRAR DENE" : "OYUN DURAKLATILDI"));
        if (!status && Button(402, 360, 230, 42, "DEVAM ET - P")) paused = false;
        if (Button(status ? 500.0f : 654.0f, 360, 230, 42, "YENIDEN - R")) Restart();
    }
}


void Start(void) {}

