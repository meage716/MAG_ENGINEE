// karakterin kendi dovusu, motorun genel parcalari. Oyuncu animasyonundaki 'combo' kayitlari sol tikla
// sirayla oynar (her vurus kendi klibi, etkin karelerde yay icindeki dusmana bir kez vurur, pencere icinde sonraki vurus,
// vurus surerken basilan sirada bekler, pencere gecince dizi basa doner); 'dash' Bosluk ile atilma (mesafe/sure,
// dokunulmazlik, bekleme, DASH_READY 0 iken baslamaz, DASHING); COMBO_REACH/COMBO_SPEED dizinin menzili/hizi; HitLine
// cizgi boyunca delip gecer; 'hurt_guard' dokunulmazlik (yanip sonme yalniz ayar verilince); 'fx' efektleri dogru karede,
// govdenin onunde/arkasinda; gecersiz kayitlar reddedilir. Oyuna ozgu kurallar (mizrak, atilma haklari, carpma) ornek betikte:
// examples/dovus/kamci_dovusu.magc burada derlenip oynatilir.
#include "test_runtime.h"
#include <stdio.h>
static u32 pixels[1280 * 720];
static GameOffscreenBuffer buffer = {pixels, 1280, 720, 5120};
static GameInput input;
static int target, side, far_target;
static f32 side_dx = 80, side_dy = 80;
static const char* melee_anim =
    "MAG_ANIM 1\nsheet sprites/hero_animag.png 16 24\nclip idle 0 0 1 4 loop\nclip walk 4 0 4 8 loop\n"
    "clip k1 12 0 4 10 once\nclip k2 12 0 4 10 once\nclip k3 12 0 4 10 once\nclip mz 12 0 4 10 once\n"
    "combo k1 angle=60 reach=112 damage=100 hit=1 active=2 window=600\n"
    "combo k2 angle=60 reach=112 damage=100 hit=1\n"
    "combo k3 angle=120 reach=112 damage=150 hit=2 window=300\n"
    "dash none distance=160 time=180 guard=220 cooldown=400\n"
    "fx_sheet sprites/desk.png\nfx k1 right 1 0 0 20 10 30 -5\nfx k1 right 1 20 0 20 10 -10 0 behind\n";
void Start(void) {
    RoomSize(2400, 1200);
    Player(100, 200);
    (void)PlayerAnimation("animations/zz_melee.animag");
    MagPlayerHealth(100);
    MagAttackPower(10);
    target = Enemy(220, 200); // ayak noktasi oyuncunun 120 px sagi
    MagEnemySpeed(target, 0);
    MagEnemyHealth(target, 1000);
    side = Enemy(100 + side_dx, 200 + side_dy); // 45 derece sag-asagi
    MagEnemySpeed(side, 0);
    MagEnemyHealth(side, 1000);
    far_target = Enemy(330, 200); // 230 px sagda: yalniz mizrak erisir
    MagEnemySpeed(far_target, 0);
    MagEnemyHealth(far_target, 1000);
    for (int e = 0; e < 3; ++e) MagEnemyDamage(e == 0 ? target : e == 1 ? side : far_target, 1);
}
static bool script_on;
void Game(void) {
    Fight();
    if (script_on) (void)ScriptStep();
}
static f32 step_dt = 0.05f; // betik bolumu 1/60 (Time() oyun adimini sayar)
static void Step(void) {
    GameUpdateAndRender(&buffer, &input, step_dt);
    Engine_BeginInputFrame(&input);
}
static void Frames(int n) {
    for (int i = 0; i < n; ++i) Step();
}
static void Point(f32 x, f32 y) {
    input.mouse_x = input.mouse_press_x = (x - MagCameraX()) * MagCameraZoom();
    input.mouse_y = input.mouse_press_y = (y - MagCameraY()) * MagCameraZoom();
    input.mouse_inside = input.mouse_press_inside = true;
}
static void Click(f32 x, f32 y) { // dunya noktasina sol tik
    Point(x, y);
    input.mouse_left.pressed = true;
    Step();
}
static void RightClick(f32 x, f32 y) {
    Point(x, y);
    input.keys[KEY_MOUSE_RIGHT].pressed = true;
    Step();
}
static void Reset(void) {
    input = (GameInput){0};
    RestartGame();
    Step();
}
// Clip calisirken bekle (en cok n adim).
static void Finish(int n) {
    for (int i = 0; i < n && mag_melee.step; ++i) Step();
}
static bool Parse(const char* body) {
    static char text[8192];
    static MagAnimSet set;
    char image[256];
    snprintf(text, sizeof(text), "MAG_ANIM 1\nsheet sprites/hero_animag.png 16 24\nclip idle 0 0 1 4 loop\nclip k1 12 0 4 10 once\n%s", body);
    return MagParseAnim(text, &set, image);
}
#define CHECK(e)                                                                                                              \
    do {                                                                                                                      \
        ++checks;                                                                                                             \
        if (!(e)) {                                                                                                           \
            fprintf(stderr, "FAIL %d: %s / %s / %s\n", __LINE__, #e, MagAnimationError(), Error());                           \
            return 1;                                                                                                         \
        }                                                                                                                     \
    } while (0)
int main(void) {
    int checks = 0;
    { // animasyon dosyasi: exe'nin yanindaki data/animations
        wchar_t path[1024];
        DWORD n = GetModuleFileNameW(NULL, path, 1024);
        CHECK(n > 0 && n < 1000);
        wcsrchr(path, L'\\')[1] = 0;
        wcscat_s(path, 1024, L"data\\animations\\zz_melee.animag");
        FILE* f = NULL;
        CHECK(!_wfopen_s(&f, path, L"wb") && f);
        fwrite(melee_anim, 1, strlen(melee_anim), f);
        fclose(f);
    }
    if (!Project("project.mag")) return 1;
    Step();
    const MagAnimSet* set = &mag_anim_sets[mag_player_pose.set];
    CHECK(mag_player_pose.enabled && set->combo_count == 3 && set->dash.defined && set->dash.cooldown == 400 && set->fx_count == 2);
    CHECK(set->fx_image >= 0 && set->combo[2].angle == 120 && set->combo[1].window == 600 && set->combo[1].active == 2);
    int k1 = MAG_ANIM_COUNT, k2 = MAG_ANIM_COUNT + 1, k3 = MAG_ANIM_COUNT + 2;
    f32 tx = 235, ty = 240; // hedefin ayak noktasi

    // 1) Dizi: her vurus kendi klibi, etkin karede bir kez vurur; pencere icinde sonraki.
    Click(tx, ty);
    CHECK(mag_melee.step == 1 && mag_player_pose.manual && mag_player_pose.forced == k1);
    CHECK(!MagCombatCanWalk() && mag_player_pose.direction == 2);
    Finish(30);
    CHECK(MagEnemyLife(target) == 990 && MagEnemyLife(side) == 1000 && MagEnemyLife(far_target) == 1000);
    CHECK(mag_melee.window > 0.5f && mag_melee.next == 1 && MagCombatCanWalk());
    Click(tx, ty);
    CHECK(mag_melee.step == 2 && mag_player_pose.forced == k2);
    Finish(30);
    CHECK(MagEnemyLife(target) == 980);
    Click(tx, ty);
    CHECK(mag_melee.step == 3 && mag_player_pose.forced == k3);
    Finish(30);
    CHECK(MagEnemyLife(target) == 965 && MagEnemyLife(side) == 985); // 3. vurus %150 ve genis yay (yandakine de)
    CHECK(mag_melee.next == 0 && mag_melee.window > 0.25f && mag_melee.window <= 0.3f);
    Click(tx, ty);
    CHECK(mag_melee.step == 1); // diziden sonra basa
    Finish(30);

    // 2) Vurus surerken basilan sirada bekler; pencere gecince dizi basa doner.
    Reset();
    Click(tx, ty);
    Step();
    Click(tx, ty);
    CHECK(mag_melee.step == 1 && mag_melee.queued);
    for (int i = 0; i < 30 && mag_melee.step == 1; ++i) Step();
    CHECK(mag_melee.step == 2 && mag_player_pose.forced == k2);
    Finish(30);
    Frames(14); // 600 ms pencere gecti
    CHECK(mag_melee.window == 0);
    Click(tx, ty);
    CHECK(mag_melee.step == 1);
    Finish(30);

    // 3) Fareye nisan: arkadaki dusmana (sola) donup vurmaz; yana nisanlayinca o yon.
    Reset();
    Click(40, 240); // sol
    CHECK(mag_player_pose.direction == 1);
    Finish(30);
    CHECK(MagEnemyLife(target) == 1000);

    // 4) HitLine: delip gecer (iki dusman), yandakine degmez; gecersiz girdi 0. Dizinin menzili ve hizi (yuzde).
    Reset();
    CHECK(HitLine(115, 240, 371, 240, 24, 12) == 2 && MagEnemyLife(target) == 988 && MagEnemyLife(far_target) == 988 && MagEnemyLife(side) == 1000);
    CHECK(HitLine(115, 240, 115, 240, 24, 12) == 0 && HitLine(115, 240, 371, 240, 0, 12) == 0 && HitLine(115, 240, 371, 240, 24, -1) == 0);
    { // COMBO_ANGLE: 1. vurus 60 derece; %200 ile 120 derece, yandakine de vurur (Nilah Q gibi genisleyen vuruslar)
        Reset();
        CHECK(Get(PLAYER, COMBO_ANGLE) == 100 && Set(PLAYER, COMBO_ANGLE, 200) && Get(PLAYER, COMBO_ANGLE) == 200 && !Set(PLAYER, COMBO_ANGLE, 5));
        Click(tx, ty);
        Finish(30);
        CHECK(MagEnemyLife(target) == 990 && MagEnemyLife(side) == 990);
        Reset();
        CHECK(Get(PLAYER, COMBO_ANGLE) == 100); // yeniden baslayinca normal
    }
    CHECK(Get(PLAYER, COMBO_REACH) == 100 && Set(PLAYER, COMBO_REACH, 125) && Get(PLAYER, COMBO_REACH) == 125 && !Set(PLAYER, COMBO_REACH, 5));
    {
        int normal = 0, fast = 0;
        Click(tx, ty);
        while (mag_melee.step && normal < 40) Step(), ++normal;
        Frames(14);
        CHECK(Set(PLAYER, COMBO_SPEED, 200) && Get(PLAYER, COMBO_SPEED) == 200);
        Click(tx, ty);
        while (mag_melee.step && fast < 40) Step(), ++fast;
        CHECK(fast < normal && fast * 2 <= normal + 2);
    }

    // 5) Atilma: 160 px / 180 ms, dokunulmaz, DASHING; bekleme; DASH_READY 0 iken baslamaz; ayaktaki dusman durdurur.
    Reset();
    f32 y0 = mag_player.y;
    input.s.is_down = true;
    input.space.pressed = true;
    Step();
    CHECK(mag_dodge_time > 0 && Get(PLAYER, DASHING) == 1 && mag_invulnerable >= 0.2f && !MagHurt(5));
    input.space.pressed = true;
    Step();
    CHECK(mag_melee.dash_cool > 0.3f); // ikinci basis bekleme icinde (yeni atilma yok)
    Frames(3);
    input.s.is_down = false;
    Step();
    CHECK(mag_dodge_time == 0 && Get(PLAYER, DASHING) == 0 && mag_player.y - y0 > 150 && mag_player.y - y0 < 190);
    Frames(12);
    CHECK(Set(PLAYER, DASH_READY, 0) && Get(PLAYER, DASH_READY) == 0 && !Set(PLAYER, DASH_READY, 2));
    input.space.pressed = true;
    Step();
    CHECK(mag_dodge_time == 0);
    CHECK(Set(PLAYER, DASH_READY, 1));
    input.space.pressed = true;
    Step();
    CHECK(mag_dodge_time > 0);
    Frames(6);

    // 6) Atilma vurusu keser; hasar dokunulmazligi ve yanip sonme.
    Reset();
    Click(tx, ty);
    input.space.pressed = true;
    Step();
    CHECK(mag_melee.step == 0 && !mag_player_pose.manual && mag_dodge_time > 0);
    Frames(10);
    CHECK(MagHurt(5) && mag_invulnerable == 0.5f && mag_melee.blink > 0 && !MagHurt(5));
    { // yanip sonme yalniz hurt_guard ayari verilince
        bool any = false;
        for (int i = 0; i < 8; ++i) any = any || MagPlayerBlink(), Step();
        CHECK(!any);
    }
    Frames(11);
    CHECK(MagHurt(5));
    mag_hurt_guard = 0.6f;
    Frames(14);
    mag_hurt_blink = true;
    CHECK(MagHurt(5) && fabsf(mag_invulnerable - 0.6f) < 0.001f);
    {
        bool any = false;
        for (int i = 0; i < 8; ++i) any = any || MagPlayerBlink(), Step();
        CHECK(any);
    }
    mag_hurt_guard = 0.5f;
    mag_hurt_blink = false;

    // 7) Efekt: k1'in sag yonunde 2. karede (frame 1) biri govdenin arkasinda, biri onunde; baska karede yok.
    Reset();
    Click(tx, ty);
    bool found = false;
    for (int i = 0; i < 12 && !found; ++i) {
        if (mag_player_pose.state == k1 && mag_player_pose.frame == 1) {
            int body = -1, front = -1, back = -1;
            for (int c = 0; c < mag_frame.count; ++c) {
                const MagFrameCommand* m = &mag_frame.commands[c];
                if (m->kind != MAG_FRAME_IMAGE && m->kind != MAG_FRAME_IMAGE_X) continue;
                if (m->image == set->image && m->sy == (12 + 2) * 24) body = c;
                if (m->image == set->fx_image && m->sx == 0 && m->width == 20) front = c;
                if (m->image == set->fx_image && m->sx == 20 && m->width == 20) back = c;
            }
            CHECK(body >= 0 && front > body && back >= 0 && back < body);
            found = true;
        }
        if (!found) Step();
    }
    CHECK(found);
    Finish(30);
    for (int c = 0; c < mag_frame.count; ++c) CHECK(mag_frame.commands[c].image != set->fx_image || mag_frame.commands[c].kind > MAG_FRAME_IMAGE_X);

    // 8) Gecersiz kayitlar.
    CHECK(Parse("combo k1 angle=60\n"));
    CHECK(!Parse("combo yok angle=60\n") && !Parse("combo k1 hit=9\n") && !Parse("combo k1 speed=3\n"));
    CHECK(!Parse("combo k1\ncombo k1\n") && !Parse("combo k1 angle=0\n"));
    CHECK(Parse("dash none\n") && Parse("dash k1 cooldown=0\n") && !Parse("dash none\ndash none\n") && !Parse("dash none charges=2\n"));
    CHECK(!Parse("dash none time=0\n") && !Parse("spear none\n") && !Parse("fx k1 down 0 0 0 4 4 0 0\n"));
    CHECK(!Parse("fx_sheet a.png\nfx k1 down 9 0 0 4 4 0 0\n") && !Parse("fx_sheet a.png\nfx k1 down 0 0 0 0 4 0 0\n"));
    CHECK(Parse("fx_sheet a.png\nfx k1 upleft 0 0 0 4 4 -300 -20 behind\n"));

    // 8b) Yone gore menzil: yazilan yon yalniz o yonu degistirir; 'auto' menzili ve kareleri efektin ciziminden olcer.
    {
        MagAnimCombo* c = &mag_anim_sets[mag_player_pose.set].combo[0];
        Reset();
        c->dir_reach[2] = 60; // sag kisa: 120 px'teki hedefe yetismez
        Click(tx, ty);
        Finish(30);
        CHECK(MagEnemyLife(target) == 1000);
        Reset();
        c->dir_reach[2] = 0, c->dir_reach[0] = 60; // baska yonun menzili sagi etkilemez
        Click(tx, ty);
        Finish(30);
        CHECK(MagEnemyLife(target) == 990);
        c->dir_reach[0] = 0;
        static MagAnimSet s;
        static u32 ink[40 * 40];
        for (int i = 0; i < 40 * 40; ++i) ink[i] = 0xFFFFFFFFu;
        MagImage fx = {40, 40, ink};
        char image[256], text[2048];
        const char* body = "MAG_ANIM 1\nsheet a.png 16 24\nnative\ndirections 8\nclip idle 0 0 1 4 loop\nclip k1 0 0 4 10 once\nfx_sheet b.png\n"
                           "point hand k1 down 1 8 4\n"
                           "fx k1 right 0 0 0 10 2 8 10\nfx k1 right 1 0 0 40 2 8 10\nfx k1 right 2 0 0 30 2 8 10\n"
                           "fx k1 down 1 0 0 2 20 7 6\nfx k1 down 2 0 0 2 16 7 6\n";
        snprintf(text, sizeof(text), "%scombo k1 auto damage=120\n", body);
        CHECK(MagParseAnim(text, &s, image) && s.combo[0].fit && !s.combo[0].given);
        MagComboMeasure(&s, &fx);
        CHECK(s.combo[0].hit == 1 && s.combo[0].active == 2 && s.combo[0].damage == 120);
        CHECK(s.combo[0].measured[2] == 38 && s.combo[0].measured[0] == 20); // sag 39,5 ve asagi 21,5 piksel x 0,95
        f32 px = (f32)mag_pixel_scale;
        CHECK(MagComboReach(&s, &s.combo[0], 2, 1) == 38 * px && MagComboReach(&s, &s.combo[0], 0, 1) == 20 * px);
        CHECK(MagComboReach(&s, &s.combo[0], 1, 1) == 38 * px && MagComboReach(&s, &s.combo[0], 3, 1) == 112); // sol: karsi yan; yukari: olcu yok
        snprintf(text, sizeof(text), "%scombo k1 auto hit=2 right=300\n", body);
        CHECK(MagParseAnim(text, &s, image));
        MagComboMeasure(&s, &fx);
        CHECK(s.combo[0].hit == 2 && MagComboReach(&s, &s.combo[0], 2, 1) == 300 && MagComboReach(&s, &s.combo[0], 0, 1) == 20 * px);
        // Vurus ani yone gore: kamci sagda 2. karede (once yukari, sonra capraz, sonra yatay), asagida 0. karede tam o yonde.
        snprintf(text, sizeof(text),
                 "MAG_ANIM 1\nsheet a.png 16 24\nnative\ndirections 8\nclip idle 0 0 1 4 loop\nclip k1 0 0 4 10 once\nfx_sheet b.png\n"
                 "point hand k1 right 0 8 10\npoint hand k1 right 1 8 10\npoint hand k1 right 2 8 10\npoint hand k1 right 3 8 10\n"
                 "fx k1 right 0 0 0 4 40 6 -30\nfx k1 right 1 0 0 6 6 14 -2\nfx k1 right 1 0 0 6 6 24 -14\nfx k1 right 1 0 0 6 6 34 -26\n"
                 "fx k1 right 2 0 0 40 2 8 9\nfx k1 right 3 0 0 4 40 6 10\n"
                 "fx k1 down 0 0 0 4 40 6 12\nfx k1 down 1 0 0 40 4 8 10\ncombo k1 auto\n");
        CHECK(MagParseAnim(text, &s, image));
        MagComboMeasure(&s, &fx);
        int first, last;
        CHECK(s.combo[0].measured[2] && s.combo[0].strike[2] == 2 && s.combo[0].strike[0] == 0);
        MagComboFrames(&s, &s.combo[0], 2, &first, &last);
        CHECK(first == 2 && last >= first);
        MagComboFrames(&s, &s.combo[0], 1, &first, &last); // sol cizilmemis: aynasi sagin karesi
        CHECK(first == 2);
        MagComboFrames(&s, &s.combo[0], 0, &first, &last);
        CHECK(first == 0);
        MagComboFrames(&s, &s.combo[0], 3, &first, &last); // yukari: olcu yok, ortak kare
        CHECK(first == s.combo[0].hit);
        s.combo[0].given |= MAG_COMBO_HIT, s.combo[0].hit = 1; // elle yazilan kare butun yonlerde
        MagComboFrames(&s, &s.combo[0], 2, &first, &last);
        CHECK(first == 1);
        for (int i = 0; i < 40 * 40; ++i) ink[i] = 0; // cizim yok: varsayilanlar kalir
        snprintf(text, sizeof(text), "%scombo k1 auto\n", body);
        CHECK(MagParseAnim(text, &s, image));
        MagComboMeasure(&s, &fx);
        CHECK(s.combo[0].hit == 0 && s.combo[0].active == 2 && MagComboReach(&s, &s.combo[0], 2, 1) == 112);
        CHECK(Parse("combo k1 upleft=90 down=40\n") && !Parse("combo k1 yukari=90\n") && !Parse("combo k1 angle=60 auto\n") && !Parse("combo k1 reach=0\n"));
    }

    // 9) Ornek betik: mizrak (sag tik, delip gecer, bekleme, guclenme), atilma haklari ve carpma hasari.
    {
        static char source[65536];
        FILE* f = NULL;
        CHECK(!fopen_s(&f, "examples/dovus/kamci_dovusu.magc", "rb") && f);
        size_t n = fread(source, 1, sizeof(source) - 256, f);
        fclose(f);
        source[n] = 0;
        strcat_s(source, sizeof(source), "\nvoid Game() { KamciDovusu(); }\n");
        Reset();
        MlHost host = MagScriptHostInfo();
        CHECK(MlCompile(&mag_script_program, source, &host, &mag_script_error) || (fprintf(stderr, "%s\n", mag_script_error.text), 0));
        MlReset(&mag_script_program, &mag_script_state);
        strcpy_s(mag_script_source, sizeof(mag_script_source), source);
        script_on = true;
        step_dt = 1.0f / 60.0f;
        Step();
        RightClick(tx, ty);
        CHECK(MagEnemyLife(target) == 988 && MagEnemyLife(far_target) == 988 && MagEnemyLife(side) == 1000);
        CHECK(Get(PLAYER, COMBO_REACH) == 125 && Get(PLAYER, COMBO_SPEED) == 120 && Get(PLAYER, COMBO_ANGLE) == 200);
        RightClick(tx, ty);
        CHECK(MagEnemyLife(target) == 988); // beklemede
        Frames(185);
        CHECK(Get(PLAYER, COMBO_REACH) == 100 && Get(PLAYER, COMBO_SPEED) == 100 && Get(PLAYER, COMBO_ANGLE) == 100); // 3 sn: guclenme bitti
        Frames(60);
        RightClick(tx, ty);
        CHECK(MagEnemyLife(target) == 976); // 4 sn: bekleme bitti
        // Atilma: iki hak, ucuncusu yok, haklar teker teker dolar; yoldaki dusmana bir kez %40.
        Reset();
        MlReset(&mag_script_program, &mag_script_state); // RestartGame betigi kapatir: globaller bastan
        Step();
        input.d.is_down = true;
        input.space.pressed = true;
        Step();
        Frames(14);
        input.d.is_down = false;
        Frames(10);
        CHECK(MagEnemyLife(target) == 996 && Get(PLAYER, DASH_READY) == 1);
        Frames(15);
        input.a.is_down = true;
        input.space.pressed = true;
        Step();
        CHECK(mag_dodge_time > 0);
        Frames(14);
        input.a.is_down = false;
        Frames(5);
        CHECK(Get(PLAYER, DASH_READY) == 0);
        Frames(30);
        input.space.pressed = true;
        Step();
        CHECK(mag_dodge_time == 0); // hak yok
        Frames(150);
        CHECK(Get(PLAYER, DASH_READY) == 1); // 3,5 sn: bir hak doldu
        step_dt = 0.05f;
        script_on = false;
    }

    // 11) Vurus aninin duraklamasi vurus karesini dondurur (eskiden bir sonraki kare: kamci dusmani gecmis gorunuyordu).
    {
        MagAnimCombo* c = &mag_anim_sets[mag_player_pose.set].combo[0];
        int held = 0;
        for (int phase = 0; phase < 6; ++phase) { // klip saatinin her yerinde
            Reset();
            CHECK(HitFeel(HIT_HEAVY));
            step_dt = 1.0f / 60;
            Click(tx, ty);
            step_dt = 0.011f + 0.003f * (f32)phase;
            for (int i = 0; i < 60 && MagEnemyLife(target) == 1000; ++i) Step();
            CHECK(MagEnemyLife(target) == 990 && mag_hit_stop > 0 && mag_player_pose.frame == c->hit);
            while (mag_hit_stop > 0 && ++held < 200) {
                Step();
                CHECK(mag_hit_stop <= 0 || mag_player_pose.frame == c->hit);
            }
        }
        CHECK(held > 6);
        step_dt = 0.05f;
        CHECK(HitFeel(HIT_NONE));
    }
    // 12) DRAW_SCALE: cizimin bir pikseli oyunda kac piksel; betikteki mesafe boyla birlikte degissin.
    {
        MagAnimSet* own = &mag_anim_sets[mag_player_pose.set];
        CHECK(!Set(PLAYER, DRAW_SCALE, 2) && Get(PLAYER, DRAW_SCALE) > 0);
        bool native = own->native;
        int scale = own->scale;
        own->native = true, own->scale = 65;
        CHECK(fabsf(Get(PLAYER, DRAW_SCALE) - 0.65f * (f32)mag_pixel_scale) < 0.001f);
        CHECK(own->foot == 0 && !MagDrawPoseShadow(&mag_player_pose, 0, 0, 1)); // ayak eni yalniz native yuklenince olculur
        own->foot = 12;
        CHECK(MagDrawPoseShadow(&mag_player_pose, 100, 100, 1)); // duvar golgesi kapali odada da yumusak golge
        own->native = native, own->scale = scale, own->foot = 0;
        CHECK(!MagDrawPoseShadow(&mag_player_pose, 100, 100, 1));
    }

    printf("PASS: %d checks; character combo chains with own clips, hit frames and windows, queued press, aim, combo reach "
           "and speed, combo angle widens the cleave, reach per direction and auto fit from the effect drawing, HitLine pierces, dash distance, guard, cooldown and DASH_READY, hurt guard (blink only when set), strike frame per direction and held during the hit stop, DRAW_SCALE, hit "
           "effects in front of and behind the body, invalid records rejected; example script: whip spear, buff, dash charges "
           "and contact damage.\n",
           checks);
    return 0;
}
