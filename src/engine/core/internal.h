// Motorun ic fonksiyonlari. Oyun kodu icin degildir; kullanici arayuzu mag.h'tir.
// Paketler arasi cagrilar tanimdan once yapilabildigi icin bildirimler burada toplanir.
#ifndef MAG_INTERNAL_H
#define MAG_INTERNAL_H
#include "../mag.h"

// Ham girdi (oyun kodu Pressed/Held/Released kullanir)
bool MagKeyDown(MagKey key);
bool MagKeyPressed(MagKey key);
bool MagKeyReleased(MagKey key);
bool MagMouseDown(void);
bool MagMousePressed(void);
bool MagMouseReleased(void);
bool MagMouseInside(void);
bool MagActionDown(int action);
bool MagActionPressed(int action);
bool MagActionReleased(int action);

// Paket hata metinleri (oyun kodu Error() kullanir)
const char* MagTimingError(void);
void MagClearTimingError(void);
const char* MagSaveError(void);
const char* MagProjectError(void);
const char* MagDrawError(void);
const char* MagSettingsError(void);
const char* MagAnimationError(void);
const char* MagAnimationWarning(void);
const char* MagSpriteError(void);
const char* MagRoomError(void);
const char* MagLayoutError(void);
const char* MagItemError(void);
const char* MagScriptError(void);
int MagScriptLine(void);
const char* MagNarrativeError(void);
const char* MagAudioError(void);
const char* MagActionError(void);
const char* MagUIError(void);
const char* MagUserSettingsError(void);

// Zaman araclari ve hikaye saati (araclar ve testler kullanir)
int MagTimeDifference(void);
const char* MagTimeDifferenceText(void);
bool MagStory(u32 initial_stage);
bool MagStoryTimeTo(i64 target_ms);
bool MagStoryStageSet(u32 stage_id);
i64 MagStoryTime(void);
u32 MagStoryStage(void);

// Eski v1 girdi kaydi; yalniz uyumluluk testleri icin
bool MagExportReplayV1(const char* name);
bool MagImportReplayV1(const char* name);
// Eski ayar/sorgu fonksiyonlari; oyun kodu Get/Set/Add/Damage/Follow kullanir
MagDirection MagGetFacing(int object);
MagWeapon MagEquippedWeapon(void);
bool MagAttackDelay(f32 seconds);
bool MagAttackPower(int damage);
bool MagBoss(int id);
bool MagBossPhaseAt(int enemy, int percent);
bool MagCameraAt(f32 x, f32 y);
bool MagCollisionGroup(int object, MagGroup group);
bool MagEnemyDamage(int id, int damage);
bool MagEnemyHealth(int id, int maximum);
bool MagEnemySpeed(int id, f32 speed);
bool MagFace(int object, MagDirection direction);
bool MagFollowPlayer(int object, f32 distance);
bool MagHeal(int amount);
bool MagHide(int object);
bool MagHurt(int damage);
bool MagLifetime(int object, f32 seconds);
bool MagMoveSpeed(int object, f32 speed);
bool MagMoving(int object);
bool MagPlayerHealth(int maximum);
bool MagPlayerScale(f32 scale);
bool MagPlayerSize(f32 width, f32 height);
bool MagPlayerStamina(int maximum);
bool MagPropHeight(f32 height);
bool MagPropScale(int object, f32 scale);
bool MagRunSpeed(f32 speed);
bool MagSetBossStyle(int enemy, int style);
bool MagSetWeapon(MagWeapon weapon);
bool MagShow(int object);
bool MagStopBehavior(int object);
bool MagTransitioning(void);
bool MagUseRange(f32 distance);
bool MagVisible(int object);
bool MagWalkSpeed(f32 speed);
f32 MagCameraX(void);
f32 MagCameraY(void);
f32 MagCameraZoom(void);
f32 MagObjectX(int object);
f32 MagObjectY(int object);
f32 MagPlayerX(void);
f32 MagPlayerY(void);
int MagBehaviorState(int object);
int MagEnemyLife(int id);
int MagEnemyPhase(int id);
int MagHealth(void);
int MagStamina(void);
void MagCameraFollow(void);
void MagColor(u32 color);
void MagPlayerColor(u32 color);
// API v2 oncesi arayuzler: oyun kodu On/Room/Go/GAME/State kullanir; testler ve araclar bunlari kullanir.
bool MagRoomFn(void (*build)(void));
bool MagInRoomFn(void (*build)(void));
int MagDoorFn(MagSide side, f32 offset, void (*target)(void));
bool MagRoomLayout(const char* file);
bool MagFlag(int id);
bool MagSetFlag(int id, bool value);
i64 MagValue(int id);
bool MagSetValue(int id, i64 value);
bool MagAddValue(int id, i64 amount);
bool MagTakeItem(int item);
bool MagHasItem(int item);
bool MagUseItem(int item);
bool MagUseHealingItem(int item, int amount);
bool MagEquipItem(int item, int weapon);
void MagInventory(void);
void MagUITitle(const char* text);
void MagUIStatus(const char* text);
void MagUIMessage(const char* text);
bool MagMiniWon(int id);
bool MagMiniFailed(int id);
bool MagMiniCancelled(int id);
bool MagCompleteQuest(int id);
bool MagFailQuest(int id);
bool MagQuestDone(int id);
bool MagQuestFailed(int id);
bool MagRemember(void* state, int bytes);
bool MagRememberVersion(void* state, int bytes, int version);
void MagForgetState(void);
bool MagSaveObject(int* object);
bool MagSaveJob(int* job);
bool MagSaveAction(const char* name, void (*action)(void));
#define MagSaveFunction(action) MagSaveAction(#action, action)
void MagWorldView(bool enabled);
void MagCombatView(bool enabled);
void MagBehaviorView(bool enabled);
void MagActionView(bool enabled);
const char* MagEventError(void);
const char* MagExpectError(void);
#endif
