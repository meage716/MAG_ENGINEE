// Asama 22.6: sabit noktali number karari olcumle. Demo oyunu (src/game/main_game.c) 8 tohumla 30 sn botla oynanir; her
// denemenin sonucu (oda, oyuncu ve nesne konumlarinin f32 bitleri, can, esyalar, adim) tek ozet olur ve
// tests/golden/determinism.txt ile karsilastirilir. Test Debug (/Od) ve Release (/O2) icin ayri derlenir: ikisi de ayni altin
// dosyaya uymak zorunda, yani f32 simulasyonu derleme ayarindan bagimsiz birebir aynidir (x64 SSE2, /fp:precise). Ayrica
// gecmis acik/kapali ayni sonucu verir. Bilincli oyun degisikliginde: MAG_GOLDEN_UPDATE=1 ile testi bir kez calistir.
#include "test_runtime.h"
#include "../src/game/main_game.c"
#include "../tools/bot_core.c"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); return 1; } } while(0)
static void Mix(uint64_t* h,const void* p,size_t n) { const u8* b=(const u8*)p; for(size_t i=0;i<n;++i) { *h^=b[i]; *h*=UINT64_C(1099511628211); } }
static uint64_t Outcome(const BotResult* r) {
    uint64_t h=UINT64_C(14695981039346656037); int room=Here(); Mix(&h,&room,sizeof(room)); Mix(&h,&mag_sim_tick,sizeof(mag_sim_tick));
    Mix(&h,&mag_player.x,4); Mix(&h,&mag_player.y,4); Mix(&h,&mag_player.active,1); Mix(&h,&mag_health,sizeof(mag_health));
    Mix(&h,&r->rooms,sizeof(r->rooms)); Mix(&h,&r->uses,sizeof(r->uses)); Mix(&h,mag_item_amounts,(size_t)MAG_ITEM_LIMIT*sizeof(*mag_item_amounts));
    for(int i=0;i<mag_prop_count;++i) if(mag_objects[i].active) { Mix(&h,&mag_props[i].x,4); Mix(&h,&mag_props[i].y,4); if(mag_enemies[i].defined) Mix(&h,&mag_enemies[i].life,sizeof(mag_enemies[i].life)); }
    return h;
}
int main(void) {
    int checks=0; enum { SEEDS=8, STEPS=1800 }; uint64_t got[SEEDS]; BotResult r;
    bot_no_history=true;
    for(int s=0;s<SEEDS;++s) { CHECK(BotTrial((uint64_t)(s+1),STEPS,0,&r,NULL,NULL) && r.steps==STEPS); got[s]=Outcome(&r); }
    // Gecmis (geri sarma kaydi) sonucu degistirmez.
    bot_no_history=false; for(int s=0;s<2;++s) { CHECK(BotTrial((uint64_t)(s+1),STEPS,0,&r,NULL,NULL)); CHECK(Outcome(&r)==got[s]); }
    char update[8]=""; size_t n=0; if(getenv_s(&n,update,sizeof(update),"MAG_GOLDEN_UPDATE")) update[0]=0;
    if(update[0]=='1') { FILE* f=NULL; CHECK(!fopen_s(&f,"tests\\golden\\determinism.txt","wb") && f); fprintf(f,"# tests/determinism_tests.c: tohum ve sonuc ozeti (Debug ve Release ayni olmali)\n");
        for(int s=0;s<SEEDS;++s) fprintf(f,"%d %016llX\n",s+1,(unsigned long long)got[s]); fclose(f); printf("PASS: golden determinism outcomes updated\n"); return 0; }
    FILE* f=NULL; CHECK(!fopen_s(&f,"tests\\golden\\determinism.txt","rb") && f); char line[128]; int matched=0,lines=0;
    while(fgets(line,sizeof(line),f)) { int seed=0; unsigned long long want=0; if(line[0]=='#' || sscanf_s(line,"%d %llX",&seed,&want)!=2) continue; ++lines;
        if(seed>=1 && seed<=SEEDS && got[seed-1]==want) ++matched; else fprintf(stderr,"seed %d: outcome %016llX, golden %016llX\n",seed,seed>=1&&seed<=SEEDS?(unsigned long long)got[seed-1]:0ull,want); }
    fclose(f); CHECK(lines==SEEDS && matched==SEEDS);
#ifdef NDEBUG
    const char* build="Release /O2";
#else
    const char* build="Debug /Od";
#endif
    printf("PASS: %d checks; %s: %d bot trials x %d steps match the golden f32 outcomes bit for bit (positions, health, items, rooms); history on/off same result. Decision: keep f32, no fixed point.\n",checks,build,SEEDS,STEPS);
    return 0;
}
