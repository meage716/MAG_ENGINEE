// GENERATED: compile each documented usage fragment against real public declarations.
static void CatalogExample_Project(void) { Project("project.mag"); }
static void CatalogExample_Settings(void) { Settings("@settings.game"); }
static void CatalogExample_Error(void) { const char* hata = Error(); (void)hata; }
static void CatalogExample_ClearError(void) { ClearError(); }
static void CatalogExample_Time(void) { i64 zaman = Time(); (void)zaman; }
static void CatalogExample_After(void) { int is = After(500, CatalogAction); (void)is; }
static void CatalogExample_Every(void) { int is = Every(1000, CatalogAction); (void)is; }
static void CatalogExample_Cancel(void) { Cancel(catalog_job); }
static void CatalogExample_Random(void) { int zar = Random(1, 6); (void)zar; }
static void CatalogExample_RandomSeed(void) { RandomSeed(42); }
static void CatalogExample_Get(void) { f32 can = Get(PLAYER, HEALTH); f32 x = Get(CAMERA, X); f32 n = Get(GAME, 512); (void)can; (void)x; (void)n; }
static void CatalogExample_Set(void) { Set(PLAYER, WALK_SPEED, 240); Set(PLAYER, WEAPON, WEAPON_SWORD); Set(GAME, 0, 1); }
static void CatalogExample_Add(void) { Add(PLAYER, HEALTH, 25); Add(GAME, 512, 5); }
static void CatalogExample_Once(void) { if(Once(0)) AddItem(0, 1); }
static void CatalogExample_Spawn(void) { int nobetci = Spawn(500, 300, TEMPLATE_GUARD); (void)nobetci; }
static void CatalogExample_Prop(void) { int masa = Prop(300, 200, 60, 16); (void)masa; }
static void CatalogExample_Area(void) { int alan = Area(400, 200, 100, 100); (void)alan; }
static void CatalogExample_Find(void) { int masa = Find("desk"); (void)masa; }
static void CatalogExample_Exists(void) { bool var = Exists(catalog_object); (void)var; }
static void CatalogExample_Remove(void) { Remove(catalog_object); }
static void CatalogExample_Place(void) { Place(catalog_object, 400, 200); }
static void CatalogExample_MoveTo(void) { MoveTo(catalog_object, 500, 200); }
static void CatalogExample_Navigate(void) { Navigate(catalog_object,400,200); }
static void CatalogExample_Follow(void) { Follow(CAMERA, PLAYER, 0); }
static void CatalogExample_Patrol(void) { Patrol(catalog_enemy,400,200); }
static void CatalogExample_Guard(void) { Guard(catalog_enemy,300); }
static void CatalogExample_Stop(void) { Stop(catalog_object); }
static void CatalogExample_Sees(void) { bool goruyor = Sees(catalog_enemy, 300); (void)goruyor; }
static void CatalogExample_Inside(void) { bool icerde = Inside(catalog_trigger); (void)icerde; }
static void CatalogExample_On(void) { On(catalog_object, ON_USE, CatalogEvent); }
static void CatalogExample_Damage(void) { Damage(PLAYER, 10); }
static void CatalogExample_Self(void) { int sahip = Self(); (void)sahip; }
static void CatalogExample_Player(void) { Player(100, 100); }
static void CatalogExample_PlayerControl(void) { PlayerControl(); }
static void CatalogExample_Pressed(void) { if(Pressed(KEY_E)) Say("MERHABA"); if(Pressed(INPUT_USE)) Say("KULLAN"); }
static void CatalogExample_Held(void) { bool kosuyor = Held(INPUT_RUN); (void)kosuyor; }
static void CatalogExample_Released(void) { if(Released(KEY_MOUSE_LEFT)) Say("BIRAKILDI"); }
static void CatalogExample_Bind(void) { Bind(INPUT_ATTACK, KEY_F); }
static void CatalogExample_MouseX(void) { f32 x = MouseX(); (void)x; }
static void CatalogExample_MouseY(void) { f32 y = MouseY(); (void)y; }
static void CatalogExample_Room(void) { Room(ROOM_OFFICE); }
static void CatalogExample_Here(void) { if(Here() == ROOM_ARENA) Set(PLAYER, WEAPON, WEAPON_SWORD); }
static void CatalogExample_Go(void) { Go(ROOM_HALL); }
static void CatalogExample_Door(void) { int kapi = Door(SIDE_RIGHT, 300, ROOM_HALL); (void)kapi; }
static void CatalogExample_RoomSize(void) { RoomSize(800, 600); }
static void CatalogExample_AddItem(void) { AddItem(0, 3); }
static void CatalogExample_SpendItem(void) { SpendItem(0, 2); }
static void CatalogExample_ItemCount(void) { int adet = ItemCount(0); (void)adet; }
static void CatalogExample_TradeItem(void) { TradeItem(0, 1, 2); }
static void CatalogExample_UseItem(void) { if(UseItem(0)) Say("KULLANILDI"); }
static void CatalogExample_Pickup(void) { Pickup(catalog_object, 0, 1); }
static void CatalogExample_Inventory(void) { Inventory(); }
static void CatalogExample_Talk(void) { Talk(0); }
static void CatalogExample_Say(void) { Say("KAPI KILITLI"); }
static void CatalogExample_Talking(void) { bool konusma = Talking(); (void)konusma; }
static void CatalogExample_StartQuest(void) { StartQuest(0); }
static void CatalogExample_AdvanceQuest(void) { AdvanceQuest(0); }
static void CatalogExample_EndQuest(void) { EndQuest(0, true); }
static void CatalogExample_Quest(void) { int durum = Quest(0); (void)durum; }
static void CatalogExample_QuestStep(void) { QuestStep(0); }
static void CatalogExample_MiniTask(void) { MiniTask(catalog_object, 0); }
static void CatalogExample_MiniStart(void) { MiniStart(0); }
static void CatalogExample_MiniStatus(void) { MiniStatus(0); }
static void CatalogExample_MiniResult(void) { MiniResult(0); }
static void CatalogExample_Play(void) { Play(PLAYER, CLIP_HURT); }
static void CatalogExample_Playing(void) { bool oynuyor = Playing(PLAYER); (void)oynuyor; }
static void CatalogExample_Sound(void) { Sound(SOUND_STEP); }
static void CatalogExample_Music(void) { Music(0); }
static void CatalogExample_Volume(void) { Volume(AUDIO_MUSIC, 40); }
static void CatalogExample_StopAudio(void) { StopAudio(AUDIO_EFFECTS); }
static void CatalogExample_UIPanel(void) { UIPanel(UI_CENTER,360,400); }
static void CatalogExample_UIEnd(void) { UIEnd(); }
static void CatalogExample_UIText(void) { UIText("KAPI KILITLI"); }
static void CatalogExample_UIButton(void) { UIButton(1,"Devam"); }
static void CatalogExample_UIToggle(void) { UIToggle(2,"Ses",true); }
static void CatalogExample_UISlider(void) { UISlider(3,"Ses",50); }
static void CatalogExample_UIHint(void) { UIHint("E ETKILESIM"); }
static void CatalogExample_Rect(void) { Rect(20, 20, 100, 40, 0x90C8C0); }
static void CatalogExample_Text(void) { Text(20, 20, 0xFFFFFF, "MERHABA"); }
static void CatalogExample_State(void) { State(&catalog_data, sizeof(catalog_data), 1); }
static void CatalogExample_Migration(void) { Migration(1, CatalogConvert); }
static void CatalogExample_SaveGame(void) { SaveGame("quick"); }
static void CatalogExample_LoadGame(void) { LoadGame("quick"); }
static void CatalogExample_RestartGame(void) { RestartGame(); }
static void CatalogExample_Script(void) { Script("language_demo.magc"); }
static void CatalogExample_ScriptEvent(void) { ScriptEvent("Pulse"); }
static void CatalogExample_Expect(void) { Expect(ItemCount(0) <= 1, "ANAHTAR EN FAZLA BIR KEZ ALINIR"); }
static void CatalogExample_Watch(void) { Watch("CAN", Get(PLAYER, HEALTH)); }
static void CatalogExample_EVENT(void) { Say("MERHABA"); }
static void CatalogExample_ROOM(void) { Say("ODA"); }
static void CatalogExample_Start(void) { Player(100, 100); Set(PLAYER, WALK_SPEED, 180); }
static void CatalogExample_Game(void) { PlayerControl(); }
static void CatalogExample_VisualTime(void) { i64 zaman = VisualTime(); (void)zaman; }
static void CatalogExample_Scheduled(void) { bool etkin = Scheduled(catalog_job); (void)etkin; }
static void CatalogExample_CheckedAdd(void) { i64 sonuc = 0; CheckedAdd(20, 5, &sonuc); }
static void CatalogExample_CheckedMul(void) { i64 sonuc = 0; CheckedMul(20, 5, &sonuc); }
static void CatalogExample_CheckedDiv(void) { i64 sonuc = 0; CheckedDiv(20, 5, &sonuc); }
static void CatalogExample_ScaleValue(void) { ScaleValue(64, 3, 2); }
static void CatalogExample_SaveIdentity(void) { SaveIdentity("ornek-oyun"); }
static void CatalogExample_SaveStatus(void) { const char* durum = SaveStatus(); (void)durum; }
static void CatalogExample_Background(void) { Background(0x182028); }
static void CatalogExample_PlayerSprite(void) { PlayerSprite("sprites/hero.png"); }
static void CatalogExample_PlayerAnimation(void) { PlayerAnimation("@anim.hero"); }
static void CatalogExample_EnemyAnimation(void) { EnemyAnimation(catalog_enemy, "@anim.hero"); }
static void CatalogExample_HitFeel(void) { HitFeel(HIT_BALANCED); }
static void CatalogExample_HitCamera(void) { HitCamera(true); }
static void CatalogExample_FrameSize(void) { FrameSize(16, 24); }
static void CatalogExample_AnimationSpeed(void) { AnimationSpeed(8); }
static void CatalogExample_PropSprite(void) { PropSprite(catalog_object, "@image.desk"); }
static void CatalogExample_Walk(void) { Walk(); }
static void CatalogExample_Run(void) { Walk(); Run(); }
static void CatalogExample_Hit(void) { bool temas = Hit(200, 100, 40, 40); (void)temas; }
static void CatalogExample_RoomPosition(void) { RoomPosition(0, 0); }
static void CatalogExample_RoomWalls(void) { RoomWalls(); }
static void CatalogExample_RoomFade(void) { RoomFade(300); }
static void CatalogExample_CameraPan(void) { CameraPan(300, 200, 500); }
static void CatalogExample_Cutscene(void) { Cutscene(true); }
static void CatalogExample_Cinema(void) { Cinema("@cinema.giris"); }
static void CatalogExample_CinemaActive(void) { bool suruyor = CinemaActive(); (void)suruyor; }
static void CatalogExample_CinemaSkip(void) { CinemaSkip(); }
static void CatalogExample_CinemaTime(void) { int ms = CinemaTime(); (void)ms; }
static void CatalogExample_Collection(void) { int n = Collection(COLLECTION_ENEMIES); (void)n; }
static void CatalogExample_CollectionAt(void) { int first = CollectionAt(COLLECTION_OBJECTS, 0); (void)first; }
static void CatalogExample_SayAs(void) { SayAs("@character.guard", "{mood angry}DUR!"); }
static void CatalogExample_TextSpeed(void) { TextSpeed(40); }
static void CatalogExample_TextTyping(void) { bool yaziyor = TextTyping(); (void)yaziyor; }
static void CatalogExample_Font(void) { int baslik = Font("@font.baslik"); (void)baslik; }
static void CatalogExample_FontDefault(void) { FontDefault("pixel"); }
static void CatalogExample_TextFont(void) { TextFont(0, 40, 40, 0xFFFFFF, "Merhaba"); }
static void CatalogExample_TextMeasure(void) { int genislik = TextMeasure(0, "MERHABA"); (void)genislik; }
static void CatalogExample_FontMissing(void) { int eksik = FontMissing(0, "Ağ"); (void)eksik; }
static void CatalogExample_Language(void) { Language("en"); }
static void CatalogExample_LanguageCurrent(void) { const char* dil = LanguageCurrent(); (void)dil; }
static void CatalogExample_Tr(void) { Say(Tr("ui/kapi_kilitli", "Kapı kilitli.")); }
static void CatalogExample_Screen(void) { Screen("@ui.pause"); }
static void CatalogExample_ScreenClose(void) { ScreenClose(""); }
static void CatalogExample_ScreenShown(void) { bool acik = ScreenShown("@ui.pause"); (void)acik; }
static void CatalogExample_ScreenButton(void) { if (ScreenButton("quit")) {} }
static void CatalogExample_QuitGame(void) { QuitGame(); }
static void CatalogExample_SavePoint(void) { bool ok = SavePoint(Find("altar"), -1); (void)ok; }
static void CatalogExample_SaveAllowed(void) { bool olur = SaveAllowed(); (void)olur; }
static void CatalogExample_RoomVisited(void) { bool gitti = RoomVisited(Here()); (void)gitti; }
static void CatalogExample_ReadDocument(void) { (void)ReadDocument(0); }
static void CatalogExample_Combine(void) { int sonuc = Combine(0, 1); (void)sonuc; }
static void CatalogExample_HideSpot(void) { bool ok = HideSpot(Find("wardrobe")); (void)ok; }
static void CatalogExample_TileAt(void) { int tile = TileAt("ground", 100, 120); (void)tile; }
static void CatalogExample_SetTile(void) { bool ok = SetTile("ground", 100, 120, 0); (void)ok; }
static void CatalogExample_Climbing(void) { bool up = Climbing(); (void)up; }
static void CatalogExample_Hidden(void) { bool saklandi = Hidden(); (void)saklandi; }
static void CatalogExample_Chase(void) { bool basladi = Chase(Find("stalker"), 20000); (void)basladi; }
static void CatalogExample_ChaseStatus(void) { int durum = ChaseStatus(); (void)durum; }
static void CatalogExample_PixelSize(void) { (void)PixelSize(4); }
static void CatalogExample_Vignette(void) { (void)Vignette(40); }
static void CatalogExample_Grain(void) { (void)Grain(15); }
static void CatalogExample_ColorGrade(void) { (void)ColorGrade(-1, 0); /* LUT: ColorGrade(IMAGE_X, 80) */ }
static void CatalogExample_Particles(void) { int duman = Particles(PARTICLES_SMOKE, 320, 240, 0); (void)duman; }
static void CatalogExample_StopParticles(void) { (void)StopParticles(-1); }
static void CatalogExample_RoomTransition(void) { (void)RoomTransition(TRANSITION_IRIS); }
static void CatalogExample_Darkness(void) { (void)Darkness(70); }
static void CatalogExample_Light(void) { (void)Light(PLAYER, 180, 0xFFE0B0); }
static void CatalogExample_Noise(void) { (void)Noise(PLAYER, 260); }
static void CatalogExample_Heard(void) { bool duydu = Heard(Find("guard")); (void)duydu; }
static void CatalogExample_Tension(void) { (void)Tension(80); }
static void CatalogExample_TensionLevel(void) { int gerilim = TensionLevel(); (void)gerilim; }
static void CatalogExample_MusicLayer(void) { (void)MusicLayer(0, 50); }
static void CatalogExample_Stinger(void) { (void)Stinger(0); }
static void CatalogExample_SoundAt(void) { (void)SoundAt(0, 400, 300); }
static void CatalogExample_MusicBeat(void) { int beat = MusicBeat(); (void)beat; }
static void CatalogExample_Director(void) { (void)Director(true); }
static void CatalogExample_DirectorPhase(void) { if (DirectorPhase() == 3) { /* dinlenme: yeni düşman yok */ } }
static void CatalogExample_MiniFinish(void) { bool bitti = MiniFinish(MiniCurrent(), true); (void)bitti; }
static void CatalogExample_MiniCurrent(void) { int etkin = MiniCurrent(); (void)etkin; }
static void CatalogExample_MiniEvent(void) { bool ok = MiniEvent(0, "PuzzleStep"); (void)ok; }
static void CatalogExample_Travel(void) { Travel(catalog_door); }
static void CatalogExample_Arrived(void) { bool vardi = Arrived(catalog_object); (void)vardi; }
static void CatalogExample_CollisionBetween(void) { CollisionBetween(GROUP_ACTOR, GROUP_1, false); }
static void CatalogExample_Entered(void) { if(Entered(catalog_trigger)) Set(GAME, 0, 1); }
static void CatalogExample_Exited(void) { if(Exited(catalog_trigger)) Set(GAME, 0, 0); }
static void CatalogExample_Interact(void) { if(Interact(catalog_object)) Say("MERHABA"); }
static void CatalogExample_Item(void) { Item(0); }
static void CatalogExample_ItemData(void) { ItemData(0, "@item.battery"); }
static void CatalogExample_ItemDescription(void) { ItemDescription(0, "Küçük bir pil."); }
static void CatalogExample_ItemName(void) { ItemName(0, "Pil"); }
static void CatalogExample_ItemIcon(void) { ItemIcon(0, "@image.desk"); }
static void CatalogExample_ItemGroup(void) { ItemGroup(0, ITEM_CONSUMABLE); }
static void CatalogExample_UIAccent(void) { UIAccent(0x90C8C0); }
static void CatalogExample_MiniGame(void) { MiniGame(0, MINI_LOCK); }
static void CatalogExample_MiniDifficulty(void) { MiniDifficulty(0, 3); }
static void CatalogExample_MiniTime(void) { MiniTime(0, 30000); }
static void CatalogExample_MiniDocuments(void) { MiniDocuments(0, "AD ALI", "AD VELI"); }
static void CatalogExample_MiniActive(void) { bool etkin = MiniActive(); (void)etkin; }
static void CatalogExample_Fight(void) { Fight(); }
static void CatalogExample_AimMouse(void) { AimMouse(true); }
static void CatalogExample_Enemy(void) { int dusman = Enemy(500, 300); (void)dusman; }
static void CatalogExample_EnemyDefeated(void) { if(EnemyDefeated(catalog_enemy)) AddItem(0, 1); }
static void CatalogExample_BoundKey(void) { int tus = BoundKey(INPUT_USE); (void)tus; }
static void CatalogExample_DeltaTime(void) { f32 dt = DeltaTime(); (void)dt; }
static void CatalogExample_Axis(void) { f32 yon = Axis(KEY_A, KEY_D); (void)yon; }
static void CatalogExample_Clear(void) { Clear(0x182028); }
static void CatalogExample_Button(void) { if(Button(20, 20, 200, 40, "DEVAM")) Set(GAME, 0, 1); }
static void CatalogExample_ImageLoad(void) { int kart = ImageLoad("img/kart.png"); (void)kart; }
static void CatalogExample_ImageWidth(void) { int genislik = ImageWidth(0); (void)genislik; }
static void CatalogExample_ImageHeight(void) { int yukseklik = ImageHeight(0); (void)yukseklik; }
static void CatalogExample_DrawImage(void) { DrawImage(0, 40, 40, 128, 128); }
static void CatalogExample_DrawOpacity(void) { DrawOpacity(50); }
static void CatalogExample_DrawImagePart(void) { DrawImagePart(0, 0, 0, 16, 16, 40, 40, 64, 64); }
static void CatalogExample_ClickArea(void) { if (ClickArea(40, 40, 200, 60)) {} }
static void CatalogExample_Clamp(void) { f32 hiz = Clamp(120, 0, 100); (void)hiz; }
static void CatalogExample_Overlap(void) { bool temas = Overlap(0, 0, 20, 20, 10, 10, 20, 20); (void)temas; }
static void CatalogExample_ScriptStep(void) { ScriptStep(); }
static void CatalogExample_Narrative(void) { Narrative(); }
static void CatalogExample_TalkActive(void) { TalkActive(); }
static void CatalogExample_TalkWaiting(void) { TalkWaiting(); }
static void CatalogExample_TalkNext(void) { TalkNext(); }
static void CatalogExample_TalkCancel(void) { TalkCancel(); }
static void CatalogExample_TalkNode(void) { TalkNode(); }
static void CatalogExample_Choose(void) { Choose("accept"); }
static void CatalogExample_ChoiceAvailable(void) { ChoiceAvailable("accept"); }
static void CatalogExample_ChoiceCount(void) { ChoiceCount(); }
static void CatalogExample_ChoiceAt(void) { ChoiceAt(0); }
static void CatalogExample_SoundData(void) { SoundData(0, "@sound.step"); }
static void CatalogExample_UISound(void) { UISound(0); }
static void CatalogExample_Ambience(void) { Ambience(0); }
static void CatalogExample_FadeAudio(void) { FadeAudio(AUDIO_MUSIC,0,500); }
static void CatalogExample_PlayClip(void) { PlayClip(CLIP_HURT); }
static void CatalogExample_QueueClip(void) { QueueClip(CLIP_IDLE); }
static void CatalogExample_StopClip(void) { StopClip(); }
static void CatalogExample_ClipDone(void) { ClipDone(); }
static void CatalogExample_AnimationEvent(void) { AnimationEvent(0); }
static void CatalogExample_EnemyClip(void) { EnemyClip(catalog_enemy,CLIP_HURT); }
static void CatalogExample_EnemyAnimationEvent(void) { EnemyAnimationEvent(catalog_enemy,0); }
static void CatalogExample_Body(void) { Body(Find("sandik"), 2); }
static void CatalogExample_Push(void) { Push(Find("top"), 300, 0); }
static void CatalogExample_Pit(void) { (void)Pit(Find("bosluk"), 20); }
static void CatalogExample_Breakable(void) { (void)Breakable(Find("sandik"), 3); }
static void CatalogExample_Flee(void) { (void)Flee(Find("hirsiz"), 900, 400, 220); }
static void CatalogExample_Stat(void) { f32 guc = Stat(PLAYER, DAMAGE); (void)guc; }
static void CatalogExample_Boost(void) { (void)Boost(PLAYER, SPEED, 30, 4000, 1); }
static void CatalogExample_Strike(void) { (void)Strike(PLAYER, Find("kurt"), 20, 0); }
static void CatalogExample_HitCircle(void) { int n = HitCircle(200, 200, 90, 15); (void)n; }
static void CatalogExample_NextTarget(void) { int o = NextTarget(PLAYER, 160); if (o >= 0) (void)Strike(PLAYER, o, 10, 0); }
static void CatalogExample_Beam(void) { (void)Beam("@image.kivilcim", PLAYER, Find("kurt"), 150); }
static void CatalogExample_Stun(void) { (void)Stun(Find("kurt"), 1200); }
static void CatalogExample_Knockback(void) { (void)Knockback(Find("kurt"), PLAYER, 60); }
static void CatalogExample_UseAbility(void) { (void)UseAbility(0); }
static void CatalogExample_AbilityCharges(void) { int hak = AbilityCharges(0); (void)hak; }
static void CatalogExample_AbilityTime(void) { int ms = AbilityTime(0); (void)ms; }
static void CatalogExample_SetAbility(void) { (void)SetAbility(0, true); }
static void CatalogExample_AbilityGive(void) { (void)AbilityGive(0, 1); }
static void CatalogExample_RegionLevel(void) { int duzey = RegionLevel(REGION_HERE); (void)duzey; }
static void CatalogExample_RegionRate(void) { (void)RegionRate(REGION_HERE, 50); }
static void CatalogExample_RoomRegion(void) { int bolge = RoomRegion(); (void)bolge; }
static void CatalogExample_OtherSide(void) { if (!OtherSide()) Say("Ayna yalnız beni gösteriyor."); }
static void CatalogExample_HitLine(void) { int vurulan = HitLine(100, 200, 356, 200, 24, 12); (void)vurulan; }
static void CatalogExample_PlayAnimation(void) { PlayAnimation(Find("moreau"), "seans"); }
static void CatalogExample_Inspect(void) { Inspect("Tozlu bir ayna."); }
static void CatalogExample_LookAt(void) { LookAt("@image.fotograf", "Arkasında bir tarih var."); }
static void CatalogExample_Tip(void) { Tip("{key dodge} ile atıl."); }
static void CatalogExample_TipAlways(void) { TipAlways("{key attack} basılı tut.", 4000); }
static void CatalogExample_QuestGoal(void) { Tip(QuestGoal(-1)); }
static void CatalogExample_DialogueLine(void) { Inspect(DialogueLine("@dialogue.duvar")); }
static void CatalogExample_JournalAdd(void) { JournalAdd(); }
static void CatalogExample_JournalCount(void) { if (JournalCount() > 0) Say("Defterde not var."); }
static void CatalogExample_JournalNote(void) { Text(20, 20, 0xFFFFFF, JournalNote(0)); }
static void CatalogExample_Award(void) { Award("ilk_adim"); }
static void CatalogExample_Awarded(void) { if (Awarded("ilk_adim")) Say("Daha önce buradaydın."); }
static void CatalogExample_Companion(void) { if (Companion("rana") == 1) Say("Rana: Buradayım."); }
static void CatalogExample_SetCompanion(void) { SetCompanion("rana", 1); }
static void CatalogExample_TalkHistory(void) { TalkHistory(); }
static void CatalogExample_PlayCount(void) { if (PlayCount(COUNT_DEATHS) >= 10) Say("On kez öldün."); }
static void CatalogExample_Effect(void) { Effect("@anim.kivilcim", 320, 240, 0); }
static void CatalogExample_EffectOn(void) { EffectOn(PLAYER, "@anim.kalkan", 2000); }
static void CatalogExample_Stretch(void) { Stretch(PLAYER, 400, 300, 500); }
static void CatalogExample_Attach(void) { Attach(PLAYER, -1, 0, 0); }
static void CatalogExample_ActionData(void) { ActionData(0,"@action.swing"); }
static void CatalogExample_PlayAction(void) { PlayAction(0); }
static void CatalogExample_StopAction(void) { StopAction(); }
static void CatalogExample_ActionActive(void) { ActionActive(); }
static void CatalogExample_ActionDone(void) { ActionDone(); }
static void CatalogExample_ActionEvent(void) { ActionEvent(0); }
static void CatalogExample_TextLength(void) { TextLength("Türkçe"); }
static void CatalogExample_TextWidth(void) { TextWidth("Ölçü"); }
static void CatalogExample_TextScale(void) { TextScale(20,40,0xFFFFFF,"Çığ",1); }
static void CatalogExample_UIEnabled(void) { UIEnabled(false); }
static void CatalogExample_UIModal(void) { UIModal(true); }
static void CatalogExample_UIHasFocus(void) { UIHasFocus(); }
static void CatalogExample_UIScale(void) { UIScale(125); }
static void CatalogExample_UIScaleLevel(void) { UIScaleLevel(); }
static void CatalogExample_UIPreview(void) { UIPreview(1280,720); }
static void CatalogExample_UserSettings(void) { UserSettings("my-game"); }
static void CatalogExample_AudioLevel(void) { AudioLevel(AUDIO_MUSIC); }
static void CatalogExample_MiniCancel(void) { MiniCancel(); }
static void CatalogExample_ScriptReload(void) { (void)ScriptReload(); }
static void CatalogExample_ScriptBreak(void) { ScriptBreak(12); }
static void CatalogExample_SaveBusy(void) { bool mesgul = SaveBusy(); (void)mesgul; }
static void CatalogExample_SaveProgress(void) { int yuzde = SaveProgress(); (void)yuzde; }
static void CatalogExample_ReplaySeek(void) { ReplaySeek(0); }
static void CatalogExample_ReplayFork(void) { ReplayFork(); }
static void CatalogExample_ReplayBranch(void) { int dal = ReplayBranch("Alternatif"); (void)dal; }
static void CatalogExample_ReplaySelect(void) { ReplaySelect(ReplayCurrent()); }
static void CatalogExample_ReplayCurrent(void) { int dal = ReplayCurrent(); (void)dal; }
static void CatalogExample_ReplayCount(void) { int sayi = ReplayCount(); (void)sayi; }
static void CatalogExample_ReplayBranchAt(void) { int dal = ReplayBranchAt(0); (void)dal; }
static void CatalogExample_ReplayRename(void) { ReplayRename("Referans"); }
static void CatalogExample_ReplayReason(void) { ReplayReason("Kapiyi acmadan deneme"); }
static void CatalogExample_ReplayProtect(void) { ReplayProtect(true); }
static void CatalogExample_ReplayDelete(void) { ReplayDelete(catalog_branch); }
static void CatalogExample_ReplayLimit(void) { ReplayLimit(64); }
static void CatalogExample_ReplayInfo(void) { MagBranchInfo bilgi; ReplayInfo(ReplayCurrent(), &bilgi); }
static void CatalogExample_ReplaySwap(void) { ReplaySwap(); }
static void CatalogExample_ReplayStep(void) { i64 adim = ReplayStep(); (void)adim; }
static void CatalogExample_ReplayLength(void) { i64 uzunluk = ReplayLength(); (void)uzunluk; }
static void CatalogExample_BugReport(void) { BugReport("kapi-hatasi"); }
static void CatalogExample_Checkpoint(void) { Checkpoint(); }
static void CatalogExample_RestoreCheckpoint(void) { RestoreCheckpoint(); }
static void CatalogExample_TimeTools(void) { TimeTools(true); }
static void CatalogExample_ChoiceWhy(void) { ChoiceWhy("accept"); }
static void CatalogExample_ChoiceCauseStep(void) { ChoiceCauseStep("accept"); }
static void CatalogExample_StoryMoments(void) { int anlar = StoryMoments(0); (void)anlar; }
static void CatalogExample_StoryMomentAt(void) { MagStoryMoment an; StoryMomentAt(0, &an); }
static void CatalogExample_StorySeek(void) { StorySeek(0); }
static void CatalogExample_StoryRetake(void) { StoryRetake(0, "leave", "Reddetti"); }
static void CatalogExample_StoryBusy(void) { bool mesgul = StoryBusy(); (void)mesgul; }
static void CatalogExample_StoryCompare(void) { int fark = StoryCompare(1, 2); (void)fark; }
static void CatalogExample_StoryText(void) { const char* aciklama = StoryText(); (void)aciklama; }
static void CatalogExample_StorySource(void) { MagStoryMoment kaynak; StorySource(&kaynak); }
static void CatalogExample_DebugView(void) { DebugView(VIEW_WORLD | VIEW_BEHAVIOR); }
static void (*const catalog_examples[])(void)={
CatalogExample_Project,
CatalogExample_Settings,
CatalogExample_Error,
CatalogExample_ClearError,
CatalogExample_Time,
CatalogExample_After,
CatalogExample_Every,
CatalogExample_Cancel,
CatalogExample_Random,
CatalogExample_RandomSeed,
CatalogExample_Get,
CatalogExample_Set,
CatalogExample_Add,
CatalogExample_Once,
CatalogExample_Spawn,
CatalogExample_Prop,
CatalogExample_Area,
CatalogExample_Find,
CatalogExample_Exists,
CatalogExample_Remove,
CatalogExample_Place,
CatalogExample_MoveTo,
CatalogExample_Navigate,
CatalogExample_Follow,
CatalogExample_Patrol,
CatalogExample_Guard,
CatalogExample_Stop,
CatalogExample_Sees,
CatalogExample_Inside,
CatalogExample_On,
CatalogExample_Damage,
CatalogExample_Self,
CatalogExample_Player,
CatalogExample_PlayerControl,
CatalogExample_Pressed,
CatalogExample_Held,
CatalogExample_Released,
CatalogExample_Bind,
CatalogExample_MouseX,
CatalogExample_MouseY,
CatalogExample_Room,
CatalogExample_Here,
CatalogExample_Go,
CatalogExample_Door,
CatalogExample_RoomSize,
CatalogExample_AddItem,
CatalogExample_SpendItem,
CatalogExample_ItemCount,
CatalogExample_TradeItem,
CatalogExample_UseItem,
CatalogExample_Pickup,
CatalogExample_Inventory,
CatalogExample_Talk,
CatalogExample_Say,
CatalogExample_Talking,
CatalogExample_StartQuest,
CatalogExample_AdvanceQuest,
CatalogExample_EndQuest,
CatalogExample_Quest,
CatalogExample_QuestStep,
CatalogExample_MiniTask,
CatalogExample_MiniStart,
CatalogExample_MiniStatus,
CatalogExample_MiniResult,
CatalogExample_Play,
CatalogExample_Playing,
CatalogExample_Sound,
CatalogExample_Music,
CatalogExample_Volume,
CatalogExample_StopAudio,
CatalogExample_UIPanel,
CatalogExample_UIEnd,
CatalogExample_UIText,
CatalogExample_UIButton,
CatalogExample_UIToggle,
CatalogExample_UISlider,
CatalogExample_UIHint,
CatalogExample_Rect,
CatalogExample_Text,
CatalogExample_State,
CatalogExample_Migration,
CatalogExample_SaveGame,
CatalogExample_LoadGame,
CatalogExample_RestartGame,
CatalogExample_Script,
CatalogExample_ScriptEvent,
CatalogExample_Expect,
CatalogExample_Watch,
CatalogExample_EVENT,
CatalogExample_ROOM,
CatalogExample_Start,
CatalogExample_Game,
CatalogExample_VisualTime,
CatalogExample_Scheduled,
CatalogExample_CheckedAdd,
CatalogExample_CheckedMul,
CatalogExample_CheckedDiv,
CatalogExample_ScaleValue,
CatalogExample_SaveIdentity,
CatalogExample_SaveStatus,
CatalogExample_Background,
CatalogExample_PlayerSprite,
CatalogExample_PlayerAnimation,
CatalogExample_EnemyAnimation,
CatalogExample_HitFeel,
CatalogExample_HitCamera,
CatalogExample_FrameSize,
CatalogExample_AnimationSpeed,
CatalogExample_PropSprite,
CatalogExample_Walk,
CatalogExample_Run,
CatalogExample_Hit,
CatalogExample_RoomPosition,
CatalogExample_RoomWalls,
CatalogExample_RoomFade,
CatalogExample_CameraPan,
CatalogExample_Cutscene,
CatalogExample_Cinema,
CatalogExample_CinemaActive,
CatalogExample_CinemaSkip,
CatalogExample_CinemaTime,
CatalogExample_Collection,
CatalogExample_CollectionAt,
CatalogExample_SayAs,
CatalogExample_TextSpeed,
CatalogExample_TextTyping,
CatalogExample_Font,
CatalogExample_FontDefault,
CatalogExample_TextFont,
CatalogExample_TextMeasure,
CatalogExample_FontMissing,
CatalogExample_Language,
CatalogExample_LanguageCurrent,
CatalogExample_Tr,
CatalogExample_Screen,
CatalogExample_ScreenClose,
CatalogExample_ScreenShown,
CatalogExample_ScreenButton,
CatalogExample_QuitGame,
CatalogExample_SavePoint,
CatalogExample_SaveAllowed,
CatalogExample_RoomVisited,
CatalogExample_ReadDocument,
CatalogExample_Combine,
CatalogExample_HideSpot,
CatalogExample_TileAt,
CatalogExample_SetTile,
CatalogExample_Climbing,
CatalogExample_Hidden,
CatalogExample_Chase,
CatalogExample_ChaseStatus,
CatalogExample_PixelSize,
CatalogExample_Vignette,
CatalogExample_Grain,
CatalogExample_ColorGrade,
CatalogExample_Particles,
CatalogExample_StopParticles,
CatalogExample_RoomTransition,
CatalogExample_Darkness,
CatalogExample_Light,
CatalogExample_Noise,
CatalogExample_Heard,
CatalogExample_Tension,
CatalogExample_TensionLevel,
CatalogExample_MusicLayer,
CatalogExample_Stinger,
CatalogExample_SoundAt,
CatalogExample_MusicBeat,
CatalogExample_Director,
CatalogExample_DirectorPhase,
CatalogExample_MiniFinish,
CatalogExample_MiniCurrent,
CatalogExample_MiniEvent,
CatalogExample_Travel,
CatalogExample_Arrived,
CatalogExample_CollisionBetween,
CatalogExample_Entered,
CatalogExample_Exited,
CatalogExample_Interact,
CatalogExample_Item,
CatalogExample_ItemData,
CatalogExample_ItemDescription,
CatalogExample_ItemName,
CatalogExample_ItemIcon,
CatalogExample_ItemGroup,
CatalogExample_UIAccent,
CatalogExample_MiniGame,
CatalogExample_MiniDifficulty,
CatalogExample_MiniTime,
CatalogExample_MiniDocuments,
CatalogExample_MiniActive,
CatalogExample_Fight,
CatalogExample_AimMouse,
CatalogExample_Enemy,
CatalogExample_EnemyDefeated,
CatalogExample_BoundKey,
CatalogExample_DeltaTime,
CatalogExample_Axis,
CatalogExample_Clear,
CatalogExample_Button,
CatalogExample_ImageLoad,
CatalogExample_ImageWidth,
CatalogExample_ImageHeight,
CatalogExample_DrawImage,
CatalogExample_DrawOpacity,
CatalogExample_DrawImagePart,
CatalogExample_ClickArea,
CatalogExample_Clamp,
CatalogExample_Overlap,
CatalogExample_ScriptStep,
CatalogExample_Narrative,
CatalogExample_TalkActive,
CatalogExample_TalkWaiting,
CatalogExample_TalkNext,
CatalogExample_TalkCancel,
CatalogExample_TalkNode,
CatalogExample_Choose,
CatalogExample_ChoiceAvailable,
CatalogExample_ChoiceCount,
CatalogExample_ChoiceAt,
CatalogExample_SoundData,
CatalogExample_UISound,
CatalogExample_Ambience,
CatalogExample_FadeAudio,
CatalogExample_PlayClip,
CatalogExample_QueueClip,
CatalogExample_StopClip,
CatalogExample_ClipDone,
CatalogExample_AnimationEvent,
CatalogExample_EnemyClip,
CatalogExample_EnemyAnimationEvent,
CatalogExample_Body,
CatalogExample_Push,
CatalogExample_Pit,
CatalogExample_Breakable,
CatalogExample_Flee,
CatalogExample_Stat,
CatalogExample_Boost,
CatalogExample_Strike,
CatalogExample_HitCircle,
CatalogExample_NextTarget,
CatalogExample_Beam,
CatalogExample_Stun,
CatalogExample_Knockback,
CatalogExample_UseAbility,
CatalogExample_AbilityCharges,
CatalogExample_AbilityTime,
CatalogExample_SetAbility,
CatalogExample_AbilityGive,
CatalogExample_RegionLevel,
CatalogExample_RegionRate,
CatalogExample_RoomRegion,
CatalogExample_OtherSide,
CatalogExample_HitLine,
CatalogExample_PlayAnimation,
CatalogExample_Inspect,
CatalogExample_LookAt,
CatalogExample_Tip,
CatalogExample_TipAlways,
CatalogExample_QuestGoal,
CatalogExample_DialogueLine,
CatalogExample_JournalAdd,
CatalogExample_JournalCount,
CatalogExample_JournalNote,
CatalogExample_Award,
CatalogExample_Awarded,
CatalogExample_Companion,
CatalogExample_SetCompanion,
CatalogExample_TalkHistory,
CatalogExample_PlayCount,
CatalogExample_Effect,
CatalogExample_EffectOn,
CatalogExample_Stretch,
CatalogExample_Attach,
CatalogExample_ActionData,
CatalogExample_PlayAction,
CatalogExample_StopAction,
CatalogExample_ActionActive,
CatalogExample_ActionDone,
CatalogExample_ActionEvent,
CatalogExample_TextLength,
CatalogExample_TextWidth,
CatalogExample_TextScale,
CatalogExample_UIEnabled,
CatalogExample_UIModal,
CatalogExample_UIHasFocus,
CatalogExample_UIScale,
CatalogExample_UIScaleLevel,
CatalogExample_UIPreview,
CatalogExample_UserSettings,
CatalogExample_AudioLevel,
CatalogExample_MiniCancel,
CatalogExample_ScriptReload,
CatalogExample_ScriptBreak,
CatalogExample_SaveBusy,
CatalogExample_SaveProgress,
CatalogExample_ReplaySeek,
CatalogExample_ReplayFork,
CatalogExample_ReplayBranch,
CatalogExample_ReplaySelect,
CatalogExample_ReplayCurrent,
CatalogExample_ReplayCount,
CatalogExample_ReplayBranchAt,
CatalogExample_ReplayRename,
CatalogExample_ReplayReason,
CatalogExample_ReplayProtect,
CatalogExample_ReplayDelete,
CatalogExample_ReplayLimit,
CatalogExample_ReplayInfo,
CatalogExample_ReplaySwap,
CatalogExample_ReplayStep,
CatalogExample_ReplayLength,
CatalogExample_BugReport,
CatalogExample_Checkpoint,
CatalogExample_RestoreCheckpoint,
CatalogExample_TimeTools,
CatalogExample_ChoiceWhy,
CatalogExample_ChoiceCauseStep,
CatalogExample_StoryMoments,
CatalogExample_StoryMomentAt,
CatalogExample_StorySeek,
CatalogExample_StoryRetake,
CatalogExample_StoryBusy,
CatalogExample_StoryCompare,
CatalogExample_StoryText,
CatalogExample_StorySource,
CatalogExample_DebugView,
};
