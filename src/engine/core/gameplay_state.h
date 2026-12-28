typedef struct {
    int mode, state, leg, memory, retry, waypoint, phase, heard; // heard: son davranis adiminda ses duydu (22.5a)
    f32 home_x, home_y, end_x, end_y, goal_x, goal_y, next_x, next_y, radius, gap;
    int run; // kacan dusman: duraga kosuyor (leg: siradaki durak)
    f32 jump, air, air_total, from_x, from_y; // jump: en uzun atlayis (JUMP); air: atlayistan kalan sure, hedef next_x/y
} MagBehaviorAgent; // yeni alan yalniz sona
static MagBehaviorAgent mag_agents_fixed[MAG_PROP_DEFAULT];
static MagBehaviorAgent* mag_agents = mag_agents_fixed; // nesne yuvasina paralel (22.2b)
static int mag_navigation_cursor;
static bool mag_behavior_view;
static void MagResetBehavior(void) {
    memset(mag_agents, 0, (size_t)MAG_PROP_LIMIT * sizeof(*mag_agents));
    mag_navigation_cursor = 0;
    mag_behavior_view = false;
}
static int MagBossThreshold(int i) {
    return mag_agents[i].phase ? mag_agents[i].phase : 50;
}
static bool MagBehaviorOwns(int i) {
    return mag_agents[i].mode != 0;
}
static bool MagBehaviorTarget(int i) {
    return mag_agents[i].mode != BEHAVIOR_FOLLOW && !MagPartyAt(i); // yoldas vurulmaz
}
static bool MagBehaviorFights(int i) {
    return !MagPartyAt(i) && (!MagBehaviorOwns(i) || mag_agents[i].state == BEHAVIOR_CHASE);
}
static void MagTickBehavior(f32 dt);
