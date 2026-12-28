#include "test_runtime.h"
#include <stdio.h>
#define CHECK(e) do { ++checks; if(!(e)) { fprintf(stderr,"FAIL %d: %s\nAUDIO %s\nACTION %s\nSAVE %s\nSCRIPT %s\n",__LINE__,#e,MagAudioError(),MagActionError(),MagSaveError(),MagScriptError()); return 1; } } while(0)
static struct { int enemy,marks; } game;
static bool ready;
void Start(void) {
    game.marks=0; MagRememberVersion(&game,sizeof(game),1); SaveIdentity("media-test"); MagSaveObject(&game.enemy); TimeTools(true);
    ready=Project("project.mag") && SoundData(0,"@sound.step") && SoundData(1,"@sound.room") && ActionData(0,"@action.swing");
    RoomSize(1200,800); Player(200,240); MagPlayerHealth(100); MagSetWeapon(WEAPON_SWORD); HitFeel(HIT_NONE);
    PlayerAnimation("@anim.media"); mag_direction=2;
    game.enemy=Enemy(290,240); MagEnemyHealth(game.enemy,500); MagEnemySpeed(game.enemy,0); EnemyAnimation(game.enemy,"@anim.enemy");
    MagActionView(true);
}
void Game(void) {
    Walk(); Run();
    if(MagKeyPressed(KEY_E)) PlayAction(0);
    if(ActionEvent(0)) ++game.marks;
    if(AnimationEvent(0)) Sound(0);
}
static u32 pixels[1000*700]; static GameOffscreenBuffer buffer={pixels,1000,700,4000};
static bool Pump(void) { for(int i=0;i<30000 && SaveBusy();++i) { MagServiceSave(&buffer); Sleep(1); } return !SaveBusy() && !MagSaveError()[0]; }
static int Voices(void) { int n=0; for(int i=0;i<MAG_VOICE_LIMIT;++i) if(mag_audio.voices[i].file[0]) ++n; return n; }
int main(void) {
    int checks=0; CHECK(Engine_Start(1000,700) && ready);
    // Asset and numeric contracts; rejected requests do not alter audio state.
    CHECK(mag_sound_count==4 && mag_sounds[0].rate==48000 && mag_sounds[0].channels==1);
    MagAudioState original=mag_audio;
    CHECK(!SoundData(-1,"@sound.step") && !SoundData(32,"@sound.step") && !SoundData(0,"@room.office"));
    CHECK(!Volume(AUDIO_MUSIC,101) && !FadeAudio(99,50,200)); CHECK(!memcmp(&original,&mag_audio,sizeof(original)));
    CHECK(Sound(0) && UISound(0) && Voices()==2);
    CHECK(Music(1) && Ambience(1)); uint64_t serial=mag_audio.serial; CHECK(Music(1) && serial==mag_audio.serial);
    CHECK(Volume(AUDIO_MUSIC,100) && FadeAudio(AUDIO_MUSIC,0,100));
    for(int i=0;i<6;++i) CHECK(Engine_Step(NULL)); CHECK(mag_audio.gain[AUDIO_MUSIC]==0 && Voices()==2);
    for(int i=0;i<4;++i) StopAudio(i); CHECK(Voices()==0);
    // Butun kanallar dolu: tek seferlik yeni ses en eski tek seferlik sesin yerini alir; donguler (muzik) calmaya devam eder.
    CHECK(Music(1)); for(int i=1;i<MAG_VOICE_LIMIT;++i) CHECK(Sound(0)); CHECK(Voices()==MAG_VOICE_LIMIT);
    {uint64_t oldest=UINT64_MAX; for(int i=0;i<MAG_VOICE_LIMIT;++i) if(!mag_audio.voices[i].loop && mag_audio.voices[i].serial<oldest) oldest=mag_audio.voices[i].serial;
     CHECK(UISound(0) && Voices()==MAG_VOICE_LIMIT && !strstr(MagAudioError(),"Voice capacity")); bool gone=true,track=false; for(int i=0;i<MAG_VOICE_LIMIT;++i) { gone=gone && mag_audio.voices[i].serial!=oldest; track=track || mag_audio.voices[i].loop; } CHECK(gone && track);}
    for(int i=0;i<4;++i) StopAudio(i);
    CHECK(!ActionData(-1,"@action.swing") && !PlayAction(15));
    // Frame 1 at 12 fps is tick 5: one hit and one semantic event, never per draw.
    GameInput input={0}; input.e.pressed=true; CHECK(Engine_Step(&input) && ActionActive() && mag_actions.frame==0);
    CHECK(!PlayAction(0)); for(int i=0;i<4;++i) CHECK(Engine_Step(NULL)); CHECK(MagEnemyLife(game.enemy)==500);
    CHECK(Engine_Step(NULL) && MagEnemyLife(game.enemy)==475 && game.marks==1 && mag_actions.frame==1);
    size_t bytes=MagSnapshotSize(); u8* before=malloc(bytes),*after=malloc(bytes); CHECK(before && after); MagSnapshotCopy(before,false);
    CHECK(Engine_Draw(&buffer) && Engine_Draw(&buffer)); MagSnapshotCopy(after,false); CHECK(!memcmp(before,after,bytes));
    for(int i=0;i<20;++i) CHECK(Engine_Step(NULL)); CHECK(MagEnemyLife(game.enemy)==475 && game.marks==1 && !ActionActive() && ActionDone() && !ActionDone());
    // Same timeline with drawing and headless simulation.
    MagSnapshotCopy(before,true); for(int i=0;i<20;++i) CHECK(Engine_Step(NULL)); MagTrace a=MagCaptureTrace();
    MagSnapshotCopy(before,true); for(int i=0;i<20;++i) CHECK(Engine_Step(NULL) && Engine_Draw(&buffer)); MagTrace b=MagCaptureTrace(); CHECK(MagTraceDigest(&a)==MagTraceDigest(&b));
    // Active action and cursor save/restore; a hit already fired is not applied twice.
    MagSnapshotCopy(before,true); CHECK(SaveGame("media") && Pump()); for(int i=0;i<20;++i) CHECK(Engine_Step(NULL));
    CHECK(LoadGame("media") && Pump()); CHECK(ActionActive() && mag_actions.frame==1 && MagEnemyLife(game.enemy)==475);
    for(int i=0;i<20;++i) CHECK(Engine_Step(NULL)); CHECK(MagEnemyLife(game.enemy)==475 && game.marks==1);
    // Konusma dunyayi ve eylemi durdurur; muzik, ortam ve baslamis sesler surer: 90 ms'lik efekt konusurken biter (Eksikler 18).
    CHECK(Engine_Start(1000,700) && ready); CHECK(PlayAction(0) && Sound(0) && UISound(0) && Say("pause")); int tick=mag_actions.ticks;
    uint64_t pos=mag_audio.voices[0].position;
    for(int i=0;i<7;++i) CHECK(Engine_Step(NULL)); CHECK(mag_actions.ticks==tick && mag_audio.voices[0].position>pos && Voices()==1);
    input=(GameInput){0}; input.space.pressed=true; CHECK(Engine_Step(&input)); CHECK(Engine_Step(NULL) && mag_actions.ticks>tick); StopAction();
    // Hurt cancels pending hit; loop clips cannot queue an unreachable next clip.
    CHECK(Engine_Start(1000,700) && ready); CHECK(PlayAction(0) && MagHurt(1)); CHECK(Engine_Step(NULL) && !ActionActive() && MagEnemyLife(game.enemy)==500 && !ActionDone());
    for(int i=0;i<15;++i) CHECK(Engine_Step(NULL)); CHECK(PlayClip(CLIP_DODGE) && QueueClip(CLIP_IDLE));
    for(int i=0;i<20;++i) CHECK(Engine_Step(NULL)); CHECK(ClipDone() && !ClipDone() && mag_player_pose.state==CLIP_IDLE && !QueueClip(CLIP_WALK)); StopClip();
    CHECK(EnemyClip(game.enemy,CLIP_DODGE));
    // Event parser bounds, including clip declarations that come after markers.
    char text[1024],image[256]; MagAnimSet set;
    strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.hero 16 24\nclip idle 0 0 1 60 loop\nevent idle 0 4\n"); CHECK(MagParseAnim(text,&set,image));
    MagAnimSet saved=mag_anim_sets[mag_player_pose.set]; mag_anim_sets[mag_player_pose.set]=set;
    MagAnimPose pose={0}; pose.enabled=true; pose.set=mag_player_pose.set; pose.state=pose.observed_state=-1;
    MagStepPose(&pose,CLIP_IDLE,0,MAG_FIXED_STEP); MagObservePose(&pose); CHECK(MagPoseEvent(&pose,4) && !MagPoseEvent(&pose,4));
    MagStepPose(&pose,CLIP_IDLE,0,MAG_FIXED_STEP); MagObservePose(&pose); CHECK(MagPoseEvent(&pose,4)); mag_anim_sets[mag_player_pose.set]=saved;
    strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.hero 16 24\nclip idle 0 0 4 4 loop\nevent idle 2 5\n"); CHECK(MagParseAnim(text,&set,image));
    mag_anim_sets[mag_player_pose.set]=set; pose.events=0; pose.state=pose.observed_state=CLIP_IDLE;
    pose.frame=pose.observed_frame=0; pose.observed_cycle=0; pose.cycles=1;
    MagObservePose(&pose); CHECK(MagPoseEvent(&pose,5) && !MagPoseEvent(&pose,5));
    pose.cycles=3; MagObservePose(&pose); CHECK(MagPoseEvent(&pose,5)); mag_anim_sets[mag_player_pose.set]=saved;
    strcpy_s(text,sizeof(text),"MAG_ANIM 1\nsheet @image.hero 16 24\nclip idle 0 0 1 4 loop\nevent idle 1 0\n"); CHECK(!MagParseAnim(text,&set,image));
    // Malformed WAV rejects chunk overflow and unsupported encoding without allocating PCM.
    u8 wave[44]={0}; memcpy(wave,"RIFF",4); wave[4]=36; memcpy(wave+8,"WAVEfmt ",8); wave[16]=16; wave[20]=3;
    MagSoundAsset bad={0}; CHECK(!MagDecodeWave(wave,sizeof(wave),&bad) && !bad.pcm); wave[16]=255; CHECK(!MagDecodeWave(wave,sizeof(wave),&bad));
    // A VM error rolls back sound and action state as well as gameplay.
    CHECK(Engine_Start(1000,700) && ready); original=mag_audio; MagActionState actions=mag_actions; MlHost host=MagScriptHostInfo();
    CHECK(MlCompile(&mag_script_program,"void Crash(){Sound(0); PlayAction(0); int z=0; z=1/z;}",&host,&mag_script_error)); MlReset(&mag_script_program,&mag_script_state);
    CHECK(!ScriptEvent("Crash") && !memcmp(&original,&mag_audio,sizeof(original)) && !memcmp(&actions,&mag_actions,sizeof(actions)));
    // Real input history restores exact action/audio traces and remapped target handle.
    CHECK(Engine_Start(1000,700) && ready); input=(GameInput){0}; input.e.pressed=true; CHECK(Engine_Step(&input)); for(int i=0;i<10;++i) CHECK(Engine_Step(NULL));
    a=MagCaptureTrace(); i64 end=(i64)Engine_Tick(); CHECK(ReplaySeek(0) && Pump()); CHECK(ReplaySeek(end) && Pump()); b=MagCaptureTrace(); CHECK(MagTraceDigest(&a)==MagTraceDigest(&b));
    CHECK(MagValidateAudio(&mag_audio,mag_sound_bindings) && MagValidateActions(&mag_actions,mag_action_defs));
    original=mag_audio; original.gain[0]=-1; CHECK(!MagValidateAudio(&original,mag_sound_bindings));
    { static MagActionDef defs[MAG_ACTION_MAX]; memcpy(defs,mag_action_defs,(size_t)MAG_ACTION_LIMIT*sizeof(*defs)); defs[0].cue[0].frame=99; CHECK(!MagValidateActions(&mag_actions,defs)); } (void)actions;
    // Shared example must compile against the same catalog bindings.
    CHECK(Engine_Start(1000,700) && ready && Script("media_demo.magc") && ScriptStep());
    free(before); free(after); printf("PASS: %d media checks; WAV, groups, fade, markers, actions, hit timing, interruption, rollback, save and replay.\n",checks); return 0;
}
