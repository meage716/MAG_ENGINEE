// GENERATED: explicit safe adapters from catalog signatures.
#if defined(ML_BIND_SIGNATURES)
{"Settings",ML_BOOL,1,{ML_STRING}},
{"Error",ML_STRING,0,{0}},
{"ClearError",ML_VOID,0,{0}},
{"Time",ML_INT,0,{0}},
{"Random",ML_INT,2,{ML_INT,ML_INT}},
{"RandomSeed",ML_VOID,1,{ML_INT}},
{"Get",ML_NUMBER,2,{ML_OBJECT,ML_INT}},
{"Set",ML_BOOL,3,{ML_OBJECT,ML_INT,ML_NUMBER}},
{"Add",ML_BOOL,3,{ML_OBJECT,ML_INT,ML_NUMBER}},
{"Once",ML_BOOL,1,{ML_INT}},
{"Spawn",ML_OBJECT,3,{ML_NUMBER,ML_NUMBER,ML_INT}},
{"Prop",ML_OBJECT,4,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"Area",ML_OBJECT,4,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"Find",ML_OBJECT,1,{ML_STRING}},
{"Exists",ML_BOOL,1,{ML_OBJECT}},
{"Remove",ML_BOOL,1,{ML_OBJECT}},
{"Place",ML_BOOL,3,{ML_OBJECT,ML_NUMBER,ML_NUMBER}},
{"MoveTo",ML_BOOL,3,{ML_OBJECT,ML_NUMBER,ML_NUMBER}},
{"Navigate",ML_BOOL,3,{ML_OBJECT,ML_NUMBER,ML_NUMBER}},
{"Follow",ML_BOOL,3,{ML_OBJECT,ML_OBJECT,ML_NUMBER}},
{"Patrol",ML_BOOL,3,{ML_OBJECT,ML_NUMBER,ML_NUMBER}},
{"Guard",ML_BOOL,2,{ML_OBJECT,ML_NUMBER}},
{"Stop",ML_BOOL,1,{ML_OBJECT}},
{"Sees",ML_BOOL,2,{ML_OBJECT,ML_NUMBER}},
{"Inside",ML_BOOL,1,{ML_OBJECT}},
{"Damage",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"Self",ML_OBJECT,0,{0}},
{"Player",ML_BOOL,2,{ML_NUMBER,ML_NUMBER}},
{"PlayerControl",ML_VOID,0,{0}},
{"Pressed",ML_BOOL,1,{ML_INT}},
{"Held",ML_BOOL,1,{ML_INT}},
{"Released",ML_BOOL,1,{ML_INT}},
{"Bind",ML_BOOL,2,{ML_INT,ML_INT}},
{"MouseX",ML_NUMBER,0,{0}},
{"MouseY",ML_NUMBER,0,{0}},
{"Room",ML_BOOL,1,{ML_OBJECT}},
{"Here",ML_OBJECT,0,{0}},
{"Go",ML_BOOL,1,{ML_OBJECT}},
{"Door",ML_OBJECT,3,{ML_INT,ML_NUMBER,ML_OBJECT}},
{"RoomSize",ML_BOOL,2,{ML_INT,ML_INT}},
{"AddItem",ML_BOOL,2,{ML_INT,ML_INT}},
{"SpendItem",ML_BOOL,2,{ML_INT,ML_INT}},
{"ItemCount",ML_INT,1,{ML_INT}},
{"TradeItem",ML_BOOL,3,{ML_INT,ML_INT,ML_INT}},
{"UseItem",ML_BOOL,1,{ML_INT}},
{"Pickup",ML_BOOL,3,{ML_OBJECT,ML_INT,ML_INT}},
{"Inventory",ML_VOID,0,{0}},
{"Talk",ML_BOOL,1,{ML_INT}},
{"Say",ML_BOOL,1,{ML_STRING}},
{"Talking",ML_BOOL,0,{0}},
{"StartQuest",ML_BOOL,1,{ML_INT}},
{"AdvanceQuest",ML_BOOL,1,{ML_INT}},
{"EndQuest",ML_BOOL,2,{ML_INT,ML_BOOL}},
{"Quest",ML_INT,1,{ML_INT}},
{"QuestStep",ML_INT,1,{ML_INT}},
{"MiniTask",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"MiniStart",ML_BOOL,1,{ML_INT}},
{"MiniStatus",ML_INT,1,{ML_INT}},
{"MiniResult",ML_INT,1,{ML_INT}},
{"Play",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"Playing",ML_BOOL,1,{ML_OBJECT}},
{"Sound",ML_BOOL,1,{ML_INT}},
{"Music",ML_BOOL,1,{ML_INT}},
{"Volume",ML_BOOL,2,{ML_INT,ML_INT}},
{"StopAudio",ML_BOOL,1,{ML_INT}},
{"UIPanel",ML_BOOL,3,{ML_INT,ML_INT,ML_INT}},
{"UIEnd",ML_VOID,0,{0}},
{"UIText",ML_VOID,1,{ML_STRING}},
{"UIButton",ML_BOOL,2,{ML_INT,ML_STRING}},
{"UIToggle",ML_BOOL,3,{ML_INT,ML_STRING,ML_BOOL}},
{"UISlider",ML_INT,3,{ML_INT,ML_STRING,ML_INT}},
{"UIHint",ML_VOID,1,{ML_STRING}},
{"Rect",ML_VOID,5,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_INT}},
{"Text",ML_VOID,4,{ML_NUMBER,ML_NUMBER,ML_INT,ML_STRING}},
{"SaveGame",ML_BOOL,1,{ML_STRING}},
{"LoadGame",ML_BOOL,1,{ML_STRING}},
{"RestartGame",ML_VOID,0,{0}},
{"Expect",ML_BOOL,2,{ML_BOOL,ML_STRING}},
{"Watch",ML_VOID,2,{ML_STRING,ML_NUMBER}},
{"VisualTime",ML_INT,0,{0}},
{"ScaleValue",ML_BOOL,3,{ML_INT,ML_INT,ML_INT}},
{"SaveIdentity",ML_BOOL,1,{ML_STRING}},
{"SaveStatus",ML_STRING,0,{0}},
{"Background",ML_VOID,1,{ML_INT}},
{"PlayerSprite",ML_BOOL,1,{ML_STRING}},
{"PlayerAnimation",ML_BOOL,1,{ML_STRING}},
{"EnemyAnimation",ML_BOOL,2,{ML_OBJECT,ML_STRING}},
{"HitFeel",ML_BOOL,1,{ML_INT}},
{"HitCamera",ML_VOID,1,{ML_BOOL}},
{"FrameSize",ML_BOOL,2,{ML_INT,ML_INT}},
{"AnimationSpeed",ML_BOOL,1,{ML_NUMBER}},
{"PropSprite",ML_BOOL,2,{ML_OBJECT,ML_STRING}},
{"Walk",ML_VOID,0,{0}},
{"Run",ML_VOID,0,{0}},
{"Hit",ML_BOOL,4,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"RoomPosition",ML_BOOL,2,{ML_NUMBER,ML_NUMBER}},
{"RoomWalls",ML_VOID,0,{0}},
{"RoomFade",ML_BOOL,1,{ML_INT}},
{"CameraPan",ML_BOOL,3,{ML_NUMBER,ML_NUMBER,ML_INT}},
{"Cutscene",ML_BOOL,1,{ML_BOOL}},
{"Cinema",ML_BOOL,1,{ML_STRING}},
{"CinemaActive",ML_BOOL,0,{0}},
{"CinemaSkip",ML_BOOL,0,{0}},
{"CinemaTime",ML_INT,0,{0}},
{"Collection",ML_INT,1,{ML_INT}},
{"CollectionAt",ML_INT,2,{ML_INT,ML_INT}},
{"SayAs",ML_BOOL,2,{ML_STRING,ML_STRING}},
{"TextSpeed",ML_BOOL,1,{ML_INT}},
{"TextTyping",ML_BOOL,0,{0}},
{"Font",ML_INT,1,{ML_STRING}},
{"FontDefault",ML_BOOL,1,{ML_STRING}},
{"TextFont",ML_VOID,5,{ML_INT,ML_NUMBER,ML_NUMBER,ML_INT,ML_STRING}},
{"TextMeasure",ML_INT,2,{ML_INT,ML_STRING}},
{"FontMissing",ML_INT,2,{ML_INT,ML_STRING}},
{"Language",ML_BOOL,1,{ML_STRING}},
{"LanguageCurrent",ML_STRING,0,{0}},
{"Tr",ML_STRING,2,{ML_STRING,ML_STRING}},
{"Screen",ML_BOOL,1,{ML_STRING}},
{"ScreenClose",ML_BOOL,1,{ML_STRING}},
{"ScreenShown",ML_BOOL,1,{ML_STRING}},
{"ScreenButton",ML_BOOL,1,{ML_STRING}},
{"QuitGame",ML_BOOL,0,{0}},
{"SavePoint",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"SaveAllowed",ML_BOOL,0,{0}},
{"RoomVisited",ML_BOOL,1,{ML_OBJECT}},
{"ReadDocument",ML_BOOL,1,{ML_INT}},
{"Combine",ML_INT,2,{ML_INT,ML_INT}},
{"HideSpot",ML_BOOL,1,{ML_OBJECT}},
{"TileAt",ML_INT,3,{ML_STRING,ML_NUMBER,ML_NUMBER}},
{"SetTile",ML_BOOL,4,{ML_STRING,ML_NUMBER,ML_NUMBER,ML_INT}},
{"Climbing",ML_BOOL,0,{0}},
{"Hidden",ML_BOOL,0,{0}},
{"Chase",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"ChaseStatus",ML_INT,0,{0}},
{"PixelSize",ML_BOOL,1,{ML_INT}},
{"Vignette",ML_BOOL,1,{ML_INT}},
{"Grain",ML_BOOL,1,{ML_INT}},
{"ColorGrade",ML_BOOL,2,{ML_INT,ML_INT}},
{"Particles",ML_INT,4,{ML_INT,ML_NUMBER,ML_NUMBER,ML_INT}},
{"StopParticles",ML_BOOL,1,{ML_INT}},
{"RoomTransition",ML_BOOL,1,{ML_INT}},
{"Darkness",ML_BOOL,1,{ML_INT}},
{"Light",ML_BOOL,3,{ML_OBJECT,ML_NUMBER,ML_INT}},
{"Noise",ML_BOOL,2,{ML_OBJECT,ML_NUMBER}},
{"Heard",ML_BOOL,1,{ML_OBJECT}},
{"Tension",ML_BOOL,1,{ML_INT}},
{"TensionLevel",ML_INT,0,{0}},
{"MusicLayer",ML_BOOL,2,{ML_INT,ML_INT}},
{"Stinger",ML_BOOL,1,{ML_INT}},
{"SoundAt",ML_BOOL,3,{ML_INT,ML_NUMBER,ML_NUMBER}},
{"MusicBeat",ML_INT,0,{0}},
{"Director",ML_BOOL,1,{ML_BOOL}},
{"DirectorPhase",ML_INT,0,{0}},
{"MiniFinish",ML_BOOL,2,{ML_INT,ML_BOOL}},
{"MiniCurrent",ML_INT,0,{0}},
{"MiniEvent",ML_BOOL,2,{ML_INT,ML_STRING}},
{"Travel",ML_BOOL,1,{ML_OBJECT}},
{"Arrived",ML_BOOL,1,{ML_OBJECT}},
{"CollisionBetween",ML_BOOL,3,{ML_INT,ML_INT,ML_BOOL}},
{"Entered",ML_BOOL,1,{ML_OBJECT}},
{"Exited",ML_BOOL,1,{ML_OBJECT}},
{"Interact",ML_BOOL,1,{ML_OBJECT}},
{"Item",ML_INT,1,{ML_INT}},
{"ItemData",ML_BOOL,2,{ML_INT,ML_STRING}},
{"ItemDescription",ML_BOOL,2,{ML_INT,ML_STRING}},
{"ItemName",ML_BOOL,2,{ML_INT,ML_STRING}},
{"ItemIcon",ML_BOOL,2,{ML_INT,ML_STRING}},
{"ItemGroup",ML_BOOL,2,{ML_INT,ML_INT}},
{"UIAccent",ML_VOID,1,{ML_INT}},
{"MiniGame",ML_BOOL,2,{ML_INT,ML_INT}},
{"MiniDifficulty",ML_BOOL,2,{ML_INT,ML_INT}},
{"MiniTime",ML_BOOL,2,{ML_INT,ML_INT}},
{"MiniDocuments",ML_BOOL,3,{ML_INT,ML_STRING,ML_STRING}},
{"MiniActive",ML_BOOL,0,{0}},
{"Fight",ML_VOID,0,{0}},
{"AimMouse",ML_VOID,1,{ML_BOOL}},
{"Enemy",ML_OBJECT,2,{ML_NUMBER,ML_NUMBER}},
{"EnemyDefeated",ML_BOOL,1,{ML_OBJECT}},
{"BoundKey",ML_INT,1,{ML_INT}},
{"DeltaTime",ML_NUMBER,0,{0}},
{"Axis",ML_NUMBER,2,{ML_INT,ML_INT}},
{"Clear",ML_VOID,1,{ML_INT}},
{"Button",ML_BOOL,5,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_STRING}},
{"ImageLoad",ML_INT,1,{ML_STRING}},
{"ImageWidth",ML_INT,1,{ML_INT}},
{"ImageHeight",ML_INT,1,{ML_INT}},
{"DrawImage",ML_VOID,5,{ML_INT,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"DrawOpacity",ML_VOID,1,{ML_INT}},
{"DrawImagePart",ML_VOID,9,{ML_INT,ML_INT,ML_INT,ML_INT,ML_INT,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"ClickArea",ML_BOOL,4,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"Clamp",ML_NUMBER,3,{ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"Overlap",ML_BOOL,8,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"Narrative",ML_BOOL,0,{0}},
{"TalkActive",ML_BOOL,0,{0}},
{"TalkWaiting",ML_BOOL,0,{0}},
{"TalkNext",ML_BOOL,0,{0}},
{"TalkCancel",ML_BOOL,0,{0}},
{"TalkNode",ML_STRING,0,{0}},
{"Choose",ML_BOOL,1,{ML_STRING}},
{"ChoiceAvailable",ML_BOOL,1,{ML_STRING}},
{"ChoiceCount",ML_INT,0,{0}},
{"ChoiceAt",ML_STRING,1,{ML_INT}},
{"SoundData",ML_BOOL,2,{ML_INT,ML_STRING}},
{"UISound",ML_BOOL,1,{ML_INT}},
{"Ambience",ML_BOOL,1,{ML_INT}},
{"FadeAudio",ML_BOOL,3,{ML_INT,ML_INT,ML_INT}},
{"PlayClip",ML_BOOL,1,{ML_INT}},
{"QueueClip",ML_BOOL,1,{ML_INT}},
{"StopClip",ML_VOID,0,{0}},
{"ClipDone",ML_BOOL,0,{0}},
{"AnimationEvent",ML_BOOL,1,{ML_INT}},
{"EnemyClip",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"EnemyAnimationEvent",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"Body",ML_BOOL,2,{ML_OBJECT,ML_NUMBER}},
{"Push",ML_BOOL,3,{ML_OBJECT,ML_NUMBER,ML_NUMBER}},
{"Pit",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"Breakable",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"Flee",ML_BOOL,4,{ML_OBJECT,ML_NUMBER,ML_NUMBER,ML_NUMBER}},
{"Stat",ML_NUMBER,2,{ML_OBJECT,ML_INT}},
{"Boost",ML_BOOL,5,{ML_OBJECT,ML_INT,ML_INT,ML_INT,ML_INT}},
{"Strike",ML_INT,4,{ML_OBJECT,ML_OBJECT,ML_INT,ML_INT}},
{"HitCircle",ML_INT,4,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_INT}},
{"NextTarget",ML_OBJECT,2,{ML_OBJECT,ML_NUMBER}},
{"Beam",ML_BOOL,4,{ML_STRING,ML_OBJECT,ML_OBJECT,ML_INT}},
{"Stun",ML_BOOL,2,{ML_OBJECT,ML_INT}},
{"Knockback",ML_BOOL,3,{ML_OBJECT,ML_OBJECT,ML_NUMBER}},
{"UseAbility",ML_BOOL,1,{ML_INT}},
{"AbilityCharges",ML_INT,1,{ML_INT}},
{"AbilityTime",ML_INT,1,{ML_INT}},
{"SetAbility",ML_BOOL,2,{ML_INT,ML_BOOL}},
{"AbilityGive",ML_BOOL,2,{ML_INT,ML_INT}},
{"RegionLevel",ML_INT,1,{ML_INT}},
{"RegionRate",ML_BOOL,2,{ML_INT,ML_INT}},
{"RoomRegion",ML_INT,0,{0}},
{"OtherSide",ML_BOOL,0,{0}},
{"HitLine",ML_INT,6,{ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_NUMBER,ML_INT}},
{"PlayAnimation",ML_BOOL,2,{ML_OBJECT,ML_STRING}},
{"Inspect",ML_BOOL,1,{ML_STRING}},
{"LookAt",ML_BOOL,2,{ML_STRING,ML_STRING}},
{"Tip",ML_BOOL,1,{ML_STRING}},
{"TipAlways",ML_BOOL,2,{ML_STRING,ML_INT}},
{"QuestGoal",ML_STRING,1,{ML_INT}},
{"DialogueLine",ML_STRING,1,{ML_STRING}},
{"JournalAdd",ML_BOOL,0,{0}},
{"JournalCount",ML_INT,0,{0}},
{"JournalNote",ML_STRING,1,{ML_INT}},
{"Award",ML_BOOL,1,{ML_STRING}},
{"Awarded",ML_BOOL,1,{ML_STRING}},
{"Companion",ML_INT,1,{ML_STRING}},
{"SetCompanion",ML_BOOL,2,{ML_STRING,ML_INT}},
{"TalkHistory",ML_BOOL,0,{0}},
{"PlayCount",ML_INT,1,{ML_INT}},
{"Effect",ML_BOOL,4,{ML_STRING,ML_NUMBER,ML_NUMBER,ML_INT}},
{"EffectOn",ML_BOOL,3,{ML_OBJECT,ML_STRING,ML_INT}},
{"Stretch",ML_BOOL,4,{ML_OBJECT,ML_NUMBER,ML_NUMBER,ML_INT}},
{"Attach",ML_BOOL,4,{ML_OBJECT,ML_INT,ML_INT,ML_INT}},
{"ActionData",ML_BOOL,2,{ML_INT,ML_STRING}},
{"PlayAction",ML_BOOL,1,{ML_INT}},
{"StopAction",ML_BOOL,0,{0}},
{"ActionActive",ML_BOOL,0,{0}},
{"ActionDone",ML_BOOL,0,{0}},
{"ActionEvent",ML_BOOL,1,{ML_INT}},
{"TextLength",ML_INT,1,{ML_STRING}},
{"TextWidth",ML_INT,1,{ML_STRING}},
{"TextScale",ML_VOID,5,{ML_NUMBER,ML_NUMBER,ML_INT,ML_STRING,ML_NUMBER}},
{"UIEnabled",ML_VOID,1,{ML_BOOL}},
{"UIModal",ML_VOID,1,{ML_BOOL}},
{"UIHasFocus",ML_BOOL,0,{0}},
{"UIScale",ML_BOOL,1,{ML_INT}},
{"UIScaleLevel",ML_INT,0,{0}},
{"UIPreview",ML_BOOL,2,{ML_INT,ML_INT}},
{"UserSettings",ML_BOOL,1,{ML_STRING}},
{"AudioLevel",ML_INT,1,{ML_INT}},
{"MiniCancel",ML_BOOL,0,{0}},
{"SaveBusy",ML_BOOL,0,{0}},
{"SaveProgress",ML_INT,0,{0}},
{"BugReport",ML_BOOL,1,{ML_STRING}},
{"Checkpoint",ML_BOOL,0,{0}},
{"RestoreCheckpoint",ML_BOOL,0,{0}},
{"ChoiceWhy",ML_STRING,1,{ML_STRING}},
{"ChoiceCauseStep",ML_INT,1,{ML_STRING}},
{"DebugView",ML_VOID,1,{ML_INT}},
#elif defined(ML_BIND_CASES)
case 0: { /* Settings */
bool value=Settings(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 1: { /* Error */
const char* value=Error();
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 2: { /* ClearError */
ClearError();
*result=(MlValue){0,ML_VOID};
return true; }
case 3: { /* Time */
i64 value=Time();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 4: { /* Random */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Random: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Random: int argument range");
int value=Random((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 5: { /* RandomSeed */
if(args[0].n<0 || args[0].n>UINT32_MAX) return MlFail(error,0,0,"RandomSeed: u32 argument range");
RandomSeed((u32)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 6: { /* Get */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Get: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Get: int argument range");
f32 value=Get((int)args[0].n,(int)args[1].n);
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 7: { /* Set */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Set: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Set: int argument range");
bool value=Set((int)args[0].n,(int)args[1].n,((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 8: { /* Add */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Add: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Add: int argument range");
bool value=Add((int)args[0].n,(int)args[1].n,((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 9: { /* Once */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Once: int argument range");
bool value=Once((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 10: { /* Spawn */
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Spawn: int argument range");
int value=Spawn(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 11: { /* Prop */
int value=Prop(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 12: { /* Area */
int value=Area(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 13: { /* Find */
int value=Find(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 14: { /* Exists */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Exists: int argument range");
bool value=Exists((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 15: { /* Remove */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Remove: int argument range");
bool value=Remove((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 16: { /* Place */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Place: int argument range");
bool value=Place((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 17: { /* MoveTo */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MoveTo: int argument range");
bool value=MoveTo((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 18: { /* Navigate */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Navigate: int argument range");
bool value=Navigate((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 19: { /* Follow */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Follow: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Follow: int argument range");
bool value=Follow((int)args[0].n,(int)args[1].n,((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 20: { /* Patrol */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Patrol: int argument range");
bool value=Patrol((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 21: { /* Guard */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Guard: int argument range");
bool value=Guard((int)args[0].n,((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 22: { /* Stop */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Stop: int argument range");
bool value=Stop((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 23: { /* Sees */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Sees: int argument range");
bool value=Sees((int)args[0].n,((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 24: { /* Inside */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Inside: int argument range");
bool value=Inside((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 25: { /* Damage */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Damage: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Damage: int argument range");
bool value=Damage((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 26: { /* Self */
int value=Self();
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 27: { /* Player */
bool value=Player(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 28: { /* PlayerControl */
PlayerControl();
*result=(MlValue){0,ML_VOID};
return true; }
case 29: { /* Pressed */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Pressed: int argument range");
bool value=Pressed((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 30: { /* Held */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Held: int argument range");
bool value=Held((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 31: { /* Released */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Released: int argument range");
bool value=Released((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 32: { /* Bind */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Bind: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Bind: int argument range");
bool value=Bind((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 33: { /* MouseX */
f32 value=MouseX();
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 34: { /* MouseY */
f32 value=MouseY();
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 35: { /* Room */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Room: int argument range");
bool value=Room((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 36: { /* Here */
int value=Here();
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 37: { /* Go */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Go: int argument range");
bool value=Go((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 38: { /* Door */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Door: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Door: int argument range");
int value=Door((MagSide)args[0].n,((f32)args[1].n / ML_SCALE),(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 39: { /* RoomSize */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"RoomSize: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"RoomSize: int argument range");
bool value=RoomSize((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 40: { /* AddItem */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AddItem: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"AddItem: int argument range");
bool value=AddItem((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 41: { /* SpendItem */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"SpendItem: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"SpendItem: int argument range");
bool value=SpendItem((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 42: { /* ItemCount */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ItemCount: int argument range");
int value=ItemCount((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 43: { /* TradeItem */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"TradeItem: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"TradeItem: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"TradeItem: int argument range");
bool value=TradeItem((int)args[0].n,(int)args[1].n,(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 44: { /* UseItem */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UseItem: int argument range");
bool value=UseItem((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 45: { /* Pickup */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Pickup: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Pickup: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Pickup: int argument range");
bool value=Pickup((int)args[0].n,(int)args[1].n,(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 46: { /* Inventory */
Inventory();
*result=(MlValue){0,ML_VOID};
return true; }
case 47: { /* Talk */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Talk: int argument range");
bool value=Talk((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 48: { /* Say */
bool value=Say(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 49: { /* Talking */
bool value=Talking();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 50: { /* StartQuest */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"StartQuest: int argument range");
bool value=StartQuest((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 51: { /* AdvanceQuest */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AdvanceQuest: int argument range");
bool value=AdvanceQuest((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 52: { /* EndQuest */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"EndQuest: int argument range");
bool value=EndQuest((int)args[0].n,(bool)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 53: { /* Quest */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Quest: int argument range");
int value=Quest((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 54: { /* QuestStep */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"QuestStep: int argument range");
int value=QuestStep((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 55: { /* MiniTask */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniTask: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"MiniTask: int argument range");
bool value=MiniTask((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 56: { /* MiniStart */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniStart: int argument range");
bool value=MiniStart((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 57: { /* MiniStatus */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniStatus: int argument range");
int value=MiniStatus((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 58: { /* MiniResult */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniResult: int argument range");
int value=MiniResult((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 59: { /* Play */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Play: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Play: int argument range");
bool value=Play((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 60: { /* Playing */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Playing: int argument range");
bool value=Playing((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 61: { /* Sound */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Sound: int argument range");
bool value=Sound((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 62: { /* Music */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Music: int argument range");
bool value=Music((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 63: { /* Volume */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Volume: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Volume: int argument range");
bool value=Volume((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 64: { /* StopAudio */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"StopAudio: int argument range");
bool value=StopAudio((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 65: { /* UIPanel */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UIPanel: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"UIPanel: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"UIPanel: int argument range");
bool value=UIPanel((int)args[0].n,(int)args[1].n,(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 66: { /* UIEnd */
UIEnd();
*result=(MlValue){0,ML_VOID};
return true; }
case 67: { /* UIText */
UIText(mag_script_program.strings[args[0].n]);
*result=(MlValue){0,ML_VOID};
return true; }
case 68: { /* UIButton */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UIButton: int argument range");
bool value=UIButton((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 69: { /* UIToggle */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UIToggle: int argument range");
bool value=UIToggle((int)args[0].n,mag_script_program.strings[args[1].n],(bool)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 70: { /* UISlider */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UISlider: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"UISlider: int argument range");
int value=UISlider((int)args[0].n,mag_script_program.strings[args[1].n],(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 71: { /* UIHint */
UIHint(mag_script_program.strings[args[0].n]);
*result=(MlValue){0,ML_VOID};
return true; }
case 72: { /* Rect */
if(args[4].n<0 || args[4].n>UINT32_MAX) return MlFail(error,0,0,"Rect: u32 argument range");
Rect(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE),(u32)args[4].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 73: { /* Text */
if(args[2].n<0 || args[2].n>UINT32_MAX) return MlFail(error,0,0,"Text: u32 argument range");
Text(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),(u32)args[2].n,mag_script_program.strings[args[3].n]);
*result=(MlValue){0,ML_VOID};
return true; }
case 74: { /* SaveGame */
bool value=SaveGame(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 75: { /* LoadGame */
bool value=LoadGame(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 76: { /* RestartGame */
RestartGame();
*result=(MlValue){0,ML_VOID};
return true; }
case 77: { /* Expect */
bool value=Expect((bool)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 78: { /* Watch */
Watch(mag_script_program.strings[args[0].n],((f32)args[1].n / ML_SCALE));
*result=(MlValue){0,ML_VOID};
return true; }
case 79: { /* VisualTime */
i64 value=VisualTime();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 80: { /* ScaleValue */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ScaleValue: int argument range");
bool value=ScaleValue((int)args[0].n,(i64)args[1].n,(i64)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 81: { /* SaveIdentity */
bool value=SaveIdentity(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 82: { /* SaveStatus */
const char* value=SaveStatus();
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 83: { /* Background */
if(args[0].n<0 || args[0].n>UINT32_MAX) return MlFail(error,0,0,"Background: u32 argument range");
Background((u32)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 84: { /* PlayerSprite */
bool value=PlayerSprite(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 85: { /* PlayerAnimation */
bool value=PlayerAnimation(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 86: { /* EnemyAnimation */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"EnemyAnimation: int argument range");
bool value=EnemyAnimation((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 87: { /* HitFeel */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"HitFeel: int argument range");
bool value=HitFeel((MagHitFeel)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 88: { /* HitCamera */
HitCamera((bool)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 89: { /* FrameSize */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"FrameSize: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"FrameSize: int argument range");
bool value=FrameSize((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 90: { /* AnimationSpeed */
bool value=AnimationSpeed(((f32)args[0].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 91: { /* PropSprite */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"PropSprite: int argument range");
bool value=PropSprite((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 92: { /* Walk */
Walk();
*result=(MlValue){0,ML_VOID};
return true; }
case 93: { /* Run */
Run();
*result=(MlValue){0,ML_VOID};
return true; }
case 94: { /* Hit */
bool value=Hit(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 95: { /* RoomPosition */
bool value=RoomPosition(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 96: { /* RoomWalls */
RoomWalls();
*result=(MlValue){0,ML_VOID};
return true; }
case 97: { /* RoomFade */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"RoomFade: int argument range");
bool value=RoomFade((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 98: { /* CameraPan */
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"CameraPan: int argument range");
bool value=CameraPan(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 99: { /* Cutscene */
bool value=Cutscene((bool)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 100: { /* Cinema */
bool value=Cinema(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 101: { /* CinemaActive */
bool value=CinemaActive();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 102: { /* CinemaSkip */
bool value=CinemaSkip();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 103: { /* CinemaTime */
int value=CinemaTime();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 104: { /* Collection */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Collection: int argument range");
int value=Collection((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 105: { /* CollectionAt */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"CollectionAt: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"CollectionAt: int argument range");
int value=CollectionAt((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 106: { /* SayAs */
bool value=SayAs(mag_script_program.strings[args[0].n],mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 107: { /* TextSpeed */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"TextSpeed: int argument range");
bool value=TextSpeed((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 108: { /* TextTyping */
bool value=TextTyping();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 109: { /* Font */
int value=Font(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 110: { /* FontDefault */
bool value=FontDefault(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 111: { /* TextFont */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"TextFont: int argument range");
if(args[3].n<0 || args[3].n>UINT32_MAX) return MlFail(error,0,0,"TextFont: u32 argument range");
TextFont((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),(u32)args[3].n,mag_script_program.strings[args[4].n]);
*result=(MlValue){0,ML_VOID};
return true; }
case 112: { /* TextMeasure */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"TextMeasure: int argument range");
int value=TextMeasure((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 113: { /* FontMissing */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"FontMissing: int argument range");
int value=FontMissing((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 114: { /* Language */
bool value=Language(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 115: { /* LanguageCurrent */
const char* value=LanguageCurrent();
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 116: { /* Tr */
const char* value=Tr(mag_script_program.strings[args[0].n],mag_script_program.strings[args[1].n]);
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 117: { /* Screen */
bool value=Screen(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 118: { /* ScreenClose */
bool value=ScreenClose(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 119: { /* ScreenShown */
bool value=ScreenShown(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 120: { /* ScreenButton */
bool value=ScreenButton(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 121: { /* QuitGame */
bool value=QuitGame();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 122: { /* SavePoint */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"SavePoint: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"SavePoint: int argument range");
bool value=SavePoint((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 123: { /* SaveAllowed */
bool value=SaveAllowed();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 124: { /* RoomVisited */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"RoomVisited: int argument range");
bool value=RoomVisited((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 125: { /* ReadDocument */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ReadDocument: int argument range");
bool value=ReadDocument((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 126: { /* Combine */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Combine: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Combine: int argument range");
int value=Combine((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 127: { /* HideSpot */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"HideSpot: int argument range");
bool value=HideSpot((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 128: { /* TileAt */
int value=TileAt(mag_script_program.strings[args[0].n],((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 129: { /* SetTile */
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"SetTile: int argument range");
bool value=SetTile(mag_script_program.strings[args[0].n],((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 130: { /* Climbing */
bool value=Climbing();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 131: { /* Hidden */
bool value=Hidden();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 132: { /* Chase */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Chase: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Chase: int argument range");
bool value=Chase((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 133: { /* ChaseStatus */
int value=ChaseStatus();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 134: { /* PixelSize */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"PixelSize: int argument range");
bool value=PixelSize((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 135: { /* Vignette */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Vignette: int argument range");
bool value=Vignette((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 136: { /* Grain */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Grain: int argument range");
bool value=Grain((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 137: { /* ColorGrade */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ColorGrade: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"ColorGrade: int argument range");
bool value=ColorGrade((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 138: { /* Particles */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Particles: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Particles: int argument range");
int value=Particles((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 139: { /* StopParticles */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"StopParticles: int argument range");
bool value=StopParticles((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 140: { /* RoomTransition */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"RoomTransition: int argument range");
bool value=RoomTransition((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 141: { /* Darkness */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Darkness: int argument range");
bool value=Darkness((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 142: { /* Light */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Light: int argument range");
if(args[2].n<0 || args[2].n>UINT32_MAX) return MlFail(error,0,0,"Light: u32 argument range");
bool value=Light((int)args[0].n,((f32)args[1].n / ML_SCALE),(u32)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 143: { /* Noise */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Noise: int argument range");
bool value=Noise((int)args[0].n,((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 144: { /* Heard */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Heard: int argument range");
bool value=Heard((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 145: { /* Tension */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Tension: int argument range");
bool value=Tension((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 146: { /* TensionLevel */
int value=TensionLevel();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 147: { /* MusicLayer */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MusicLayer: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"MusicLayer: int argument range");
bool value=MusicLayer((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 148: { /* Stinger */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Stinger: int argument range");
bool value=Stinger((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 149: { /* SoundAt */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"SoundAt: int argument range");
bool value=SoundAt((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 150: { /* MusicBeat */
int value=MusicBeat();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 151: { /* Director */
bool value=Director((bool)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 152: { /* DirectorPhase */
int value=DirectorPhase();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 153: { /* MiniFinish */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniFinish: int argument range");
bool value=MiniFinish((int)args[0].n,(bool)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 154: { /* MiniCurrent */
int value=MiniCurrent();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 155: { /* MiniEvent */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniEvent: int argument range");
bool value=MiniEvent((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 156: { /* Travel */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Travel: int argument range");
bool value=Travel((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 157: { /* Arrived */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Arrived: int argument range");
bool value=Arrived((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 158: { /* CollisionBetween */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"CollisionBetween: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"CollisionBetween: int argument range");
bool value=CollisionBetween((MagGroup)args[0].n,(MagGroup)args[1].n,(bool)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 159: { /* Entered */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Entered: int argument range");
bool value=Entered((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 160: { /* Exited */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Exited: int argument range");
bool value=Exited((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 161: { /* Interact */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Interact: int argument range");
bool value=Interact((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 162: { /* Item */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Item: int argument range");
int value=Item((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 163: { /* ItemData */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ItemData: int argument range");
bool value=ItemData((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 164: { /* ItemDescription */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ItemDescription: int argument range");
bool value=ItemDescription((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 165: { /* ItemName */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ItemName: int argument range");
bool value=ItemName((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 166: { /* ItemIcon */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ItemIcon: int argument range");
bool value=ItemIcon((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 167: { /* ItemGroup */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ItemGroup: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"ItemGroup: int argument range");
bool value=ItemGroup((int)args[0].n,(MagItemGroup)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 168: { /* UIAccent */
if(args[0].n<0 || args[0].n>UINT32_MAX) return MlFail(error,0,0,"UIAccent: u32 argument range");
UIAccent((u32)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 169: { /* MiniGame */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniGame: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"MiniGame: int argument range");
bool value=MiniGame((int)args[0].n,(MagMiniType)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 170: { /* MiniDifficulty */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniDifficulty: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"MiniDifficulty: int argument range");
bool value=MiniDifficulty((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 171: { /* MiniTime */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniTime: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"MiniTime: int argument range");
bool value=MiniTime((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 172: { /* MiniDocuments */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"MiniDocuments: int argument range");
bool value=MiniDocuments((int)args[0].n,mag_script_program.strings[args[1].n],mag_script_program.strings[args[2].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 173: { /* MiniActive */
bool value=MiniActive();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 174: { /* Fight */
Fight();
*result=(MlValue){0,ML_VOID};
return true; }
case 175: { /* AimMouse */
AimMouse((bool)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 176: { /* Enemy */
int value=Enemy(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 177: { /* EnemyDefeated */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"EnemyDefeated: int argument range");
bool value=EnemyDefeated((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 178: { /* BoundKey */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"BoundKey: int argument range");
int value=BoundKey((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 179: { /* DeltaTime */
f32 value=DeltaTime();
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 180: { /* Axis */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Axis: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Axis: int argument range");
f32 value=Axis((int)args[0].n,(int)args[1].n);
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 181: { /* Clear */
if(args[0].n<0 || args[0].n>UINT32_MAX) return MlFail(error,0,0,"Clear: u32 argument range");
Clear((u32)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 182: { /* Button */
bool value=Button(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE),mag_script_program.strings[args[4].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 183: { /* ImageLoad */
int value=ImageLoad(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 184: { /* ImageWidth */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ImageWidth: int argument range");
int value=ImageWidth((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 185: { /* ImageHeight */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ImageHeight: int argument range");
int value=ImageHeight((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 186: { /* DrawImage */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"DrawImage: int argument range");
DrawImage((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE),((f32)args[4].n / ML_SCALE));
*result=(MlValue){0,ML_VOID};
return true; }
case 187: { /* DrawOpacity */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"DrawOpacity: int argument range");
DrawOpacity((int)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 188: { /* DrawImagePart */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"DrawImagePart: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"DrawImagePart: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"DrawImagePart: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"DrawImagePart: int argument range");
if(args[4].n<INT_MIN || args[4].n>INT_MAX) return MlFail(error,0,0,"DrawImagePart: int argument range");
DrawImagePart((int)args[0].n,(int)args[1].n,(int)args[2].n,(int)args[3].n,(int)args[4].n,((f32)args[5].n / ML_SCALE),((f32)args[6].n / ML_SCALE),((f32)args[7].n / ML_SCALE),((f32)args[8].n / ML_SCALE));
*result=(MlValue){0,ML_VOID};
return true; }
case 189: { /* ClickArea */
bool value=ClickArea(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 190: { /* Clamp */
f32 value=Clamp(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 191: { /* Overlap */
bool value=Overlap(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE),((f32)args[4].n / ML_SCALE),((f32)args[5].n / ML_SCALE),((f32)args[6].n / ML_SCALE),((f32)args[7].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 192: { /* Narrative */
bool value=Narrative();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 193: { /* TalkActive */
bool value=TalkActive();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 194: { /* TalkWaiting */
bool value=TalkWaiting();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 195: { /* TalkNext */
bool value=TalkNext();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 196: { /* TalkCancel */
bool value=TalkCancel();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 197: { /* TalkNode */
const char* value=TalkNode();
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 198: { /* Choose */
bool value=Choose(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 199: { /* ChoiceAvailable */
bool value=ChoiceAvailable(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 200: { /* ChoiceCount */
int value=ChoiceCount();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 201: { /* ChoiceAt */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ChoiceAt: int argument range");
const char* value=ChoiceAt((int)args[0].n);
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 202: { /* SoundData */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"SoundData: int argument range");
bool value=SoundData((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 203: { /* UISound */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UISound: int argument range");
bool value=UISound((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 204: { /* Ambience */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Ambience: int argument range");
bool value=Ambience((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 205: { /* FadeAudio */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"FadeAudio: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"FadeAudio: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"FadeAudio: int argument range");
bool value=FadeAudio((int)args[0].n,(int)args[1].n,(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 206: { /* PlayClip */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"PlayClip: int argument range");
bool value=PlayClip((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 207: { /* QueueClip */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"QueueClip: int argument range");
bool value=QueueClip((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 208: { /* StopClip */
StopClip();
*result=(MlValue){0,ML_VOID};
return true; }
case 209: { /* ClipDone */
bool value=ClipDone();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 210: { /* AnimationEvent */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AnimationEvent: int argument range");
bool value=AnimationEvent((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 211: { /* EnemyClip */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"EnemyClip: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"EnemyClip: int argument range");
bool value=EnemyClip((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 212: { /* EnemyAnimationEvent */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"EnemyAnimationEvent: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"EnemyAnimationEvent: int argument range");
bool value=EnemyAnimationEvent((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 213: { /* Body */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Body: int argument range");
bool value=Body((int)args[0].n,((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 214: { /* Push */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Push: int argument range");
bool value=Push((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 215: { /* Pit */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Pit: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Pit: int argument range");
bool value=Pit((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 216: { /* Breakable */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Breakable: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Breakable: int argument range");
bool value=Breakable((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 217: { /* Flee */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Flee: int argument range");
bool value=Flee((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 218: { /* Stat */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Stat: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Stat: int argument range");
f32 value=Stat((int)args[0].n,(int)args[1].n);
if(!isfinite(value) || (double)value*ML_SCALE >= 9223372036854775808.0 || (double)value*ML_SCALE < -9223372036854775808.0) return MlFail(error,0,0,"Host number range");
*result=(MlValue){(int64_t)((double)value*ML_SCALE),ML_NUMBER};
return true; }
case 219: { /* Boost */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Boost: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Boost: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Boost: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Boost: int argument range");
if(args[4].n<INT_MIN || args[4].n>INT_MAX) return MlFail(error,0,0,"Boost: int argument range");
bool value=Boost((int)args[0].n,(int)args[1].n,(int)args[2].n,(int)args[3].n,(int)args[4].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 220: { /* Strike */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Strike: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Strike: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Strike: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Strike: int argument range");
int value=Strike((int)args[0].n,(int)args[1].n,(int)args[2].n,(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 221: { /* HitCircle */
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"HitCircle: int argument range");
int value=HitCircle(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 222: { /* NextTarget */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"NextTarget: int argument range");
int value=NextTarget((int)args[0].n,((f32)args[1].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_OBJECT};
return true; }
case 223: { /* Beam */
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Beam: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Beam: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Beam: int argument range");
bool value=Beam(mag_script_program.strings[args[0].n],(int)args[1].n,(int)args[2].n,(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 224: { /* Stun */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Stun: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Stun: int argument range");
bool value=Stun((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 225: { /* Knockback */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Knockback: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Knockback: int argument range");
bool value=Knockback((int)args[0].n,(int)args[1].n,((f32)args[2].n / ML_SCALE));
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 226: { /* UseAbility */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UseAbility: int argument range");
bool value=UseAbility((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 227: { /* AbilityCharges */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AbilityCharges: int argument range");
int value=AbilityCharges((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 228: { /* AbilityTime */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AbilityTime: int argument range");
int value=AbilityTime((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 229: { /* SetAbility */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"SetAbility: int argument range");
bool value=SetAbility((int)args[0].n,(bool)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 230: { /* AbilityGive */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AbilityGive: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"AbilityGive: int argument range");
bool value=AbilityGive((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 231: { /* RegionLevel */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"RegionLevel: int argument range");
int value=RegionLevel((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 232: { /* RegionRate */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"RegionRate: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"RegionRate: int argument range");
bool value=RegionRate((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 233: { /* RoomRegion */
int value=RoomRegion();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 234: { /* OtherSide */
bool value=OtherSide();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 235: { /* HitLine */
if(args[5].n<INT_MIN || args[5].n>INT_MAX) return MlFail(error,0,0,"HitLine: int argument range");
int value=HitLine(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),((f32)args[3].n / ML_SCALE),((f32)args[4].n / ML_SCALE),(int)args[5].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 236: { /* PlayAnimation */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"PlayAnimation: int argument range");
bool value=PlayAnimation((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 237: { /* Inspect */
bool value=Inspect(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 238: { /* LookAt */
bool value=LookAt(mag_script_program.strings[args[0].n],mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 239: { /* Tip */
bool value=Tip(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 240: { /* TipAlways */
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"TipAlways: int argument range");
bool value=TipAlways(mag_script_program.strings[args[0].n],(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 241: { /* QuestGoal */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"QuestGoal: int argument range");
const char* value=QuestGoal((int)args[0].n);
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 242: { /* DialogueLine */
const char* value=DialogueLine(mag_script_program.strings[args[0].n]);
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 243: { /* JournalAdd */
bool value=JournalAdd();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 244: { /* JournalCount */
int value=JournalCount();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 245: { /* JournalNote */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"JournalNote: int argument range");
const char* value=JournalNote((int)args[0].n);
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 246: { /* Award */
bool value=Award(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 247: { /* Awarded */
bool value=Awarded(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 248: { /* Companion */
int value=Companion(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 249: { /* SetCompanion */
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"SetCompanion: int argument range");
bool value=SetCompanion(mag_script_program.strings[args[0].n],(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 250: { /* TalkHistory */
bool value=TalkHistory();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 251: { /* PlayCount */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"PlayCount: int argument range");
int value=PlayCount((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 252: { /* Effect */
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Effect: int argument range");
bool value=Effect(mag_script_program.strings[args[0].n],((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 253: { /* EffectOn */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"EffectOn: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"EffectOn: int argument range");
bool value=EffectOn((int)args[0].n,mag_script_program.strings[args[1].n],(int)args[2].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 254: { /* Stretch */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Stretch: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Stretch: int argument range");
bool value=Stretch((int)args[0].n,((f32)args[1].n / ML_SCALE),((f32)args[2].n / ML_SCALE),(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 255: { /* Attach */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"Attach: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"Attach: int argument range");
if(args[2].n<INT_MIN || args[2].n>INT_MAX) return MlFail(error,0,0,"Attach: int argument range");
if(args[3].n<INT_MIN || args[3].n>INT_MAX) return MlFail(error,0,0,"Attach: int argument range");
bool value=Attach((int)args[0].n,(int)args[1].n,(int)args[2].n,(int)args[3].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 256: { /* ActionData */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ActionData: int argument range");
bool value=ActionData((int)args[0].n,mag_script_program.strings[args[1].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 257: { /* PlayAction */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"PlayAction: int argument range");
bool value=PlayAction((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 258: { /* StopAction */
bool value=StopAction();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 259: { /* ActionActive */
bool value=ActionActive();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 260: { /* ActionDone */
bool value=ActionDone();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 261: { /* ActionEvent */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"ActionEvent: int argument range");
bool value=ActionEvent((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 262: { /* TextLength */
int value=TextLength(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 263: { /* TextWidth */
int value=TextWidth(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 264: { /* TextScale */
if(args[2].n<0 || args[2].n>UINT32_MAX) return MlFail(error,0,0,"TextScale: u32 argument range");
TextScale(((f32)args[0].n / ML_SCALE),((f32)args[1].n / ML_SCALE),(u32)args[2].n,mag_script_program.strings[args[3].n],((f32)args[4].n / ML_SCALE));
*result=(MlValue){0,ML_VOID};
return true; }
case 265: { /* UIEnabled */
UIEnabled((bool)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 266: { /* UIModal */
UIModal((bool)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
case 267: { /* UIHasFocus */
bool value=UIHasFocus();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 268: { /* UIScale */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UIScale: int argument range");
bool value=UIScale((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 269: { /* UIScaleLevel */
int value=UIScaleLevel();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 270: { /* UIPreview */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"UIPreview: int argument range");
if(args[1].n<INT_MIN || args[1].n>INT_MAX) return MlFail(error,0,0,"UIPreview: int argument range");
bool value=UIPreview((int)args[0].n,(int)args[1].n);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 271: { /* UserSettings */
bool value=UserSettings(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 272: { /* AudioLevel */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"AudioLevel: int argument range");
int value=AudioLevel((int)args[0].n);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 273: { /* MiniCancel */
bool value=MiniCancel();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 274: { /* SaveBusy */
bool value=SaveBusy();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 275: { /* SaveProgress */
int value=SaveProgress();
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 276: { /* BugReport */
bool value=BugReport(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 277: { /* Checkpoint */
bool value=Checkpoint();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 278: { /* RestoreCheckpoint */
bool value=RestoreCheckpoint();
*result=(MlValue){(int64_t)value,ML_BOOL};
return true; }
case 279: { /* ChoiceWhy */
const char* value=ChoiceWhy(mag_script_program.strings[args[0].n]);
int64_t text=MagScriptIntern(value); if(text<0) return MlFail(error,0,0,"Host string: script string capacity");
*result=(MlValue){text,ML_STRING};
return true; }
case 280: { /* ChoiceCauseStep */
i64 value=ChoiceCauseStep(mag_script_program.strings[args[0].n]);
*result=(MlValue){(int64_t)value,ML_INT};
return true; }
case 281: { /* DebugView */
if(args[0].n<INT_MIN || args[0].n>INT_MAX) return MlFail(error,0,0,"DebugView: int argument range");
DebugView((int)args[0].n);
*result=(MlValue){0,ML_VOID};
return true; }
#endif
