# API v2 geçiş tablosu

Aşama 15 ile eski adlar **kaldırıldı**; uyumluluk katmanı (`mag_legacy.h`) yok. Bu tablo eski kodu yeni karşılığına çevirir.

## Oyun durumu

| Eski | Yeni |
|---|---|
| `Flag(F)` / `SetFlag(F, v)` | `Get(GAME, F)` / `Set(GAME, F, v)` |
| `Value(V)` / `SetValue(V, n)` / `AddValue(V, n)` | `Get(GAME, V)` / `Set(GAME, V, n)` / `Add(GAME, V, n)` |
| `enum { KAPI_ACIK }` (kodda) | `flag kapi_acik` (project.mag) → `KAPI_ACIK` |
| `GameTime()` | `Time()` |
| `ScaleValue(0, a, b)` | `ScaleValue(GUVEN, a, b)` (sayaç kimliği 64..127) |

## Odalar ve olaylar

| Eski | Yeni |
|---|---|
| `static void Office(void) { RoomLayout(...); ... }` + `Room(Office)` | `room room.office rooms/office.mag` + `Room(ROOM_OFFICE)`; özel kod `ROOM(OFFICE) { ... }` |
| `InRoom(Office)` | `Here() == ROOM_OFFICE` |
| `Door(SIDE_RIGHT, 600, Hall)` | `door right 600 @room.hall` (oda verisi) veya `Door(SIDE_RIGHT, 600, ROOM_HALL)` |
| `if (Interact(x)) ...` (her karede) | `EVENT(Ad) { ... }` + `On(x, ON_USE, Ad)` veya `on x use Ad` |
| `Entered(t)` / `Exited(t)` | `On(alan, ON_ENTER/ON_EXIT, Ad)` veya `area ... enter Ad exit Ad` |
| `Arrived(o)` | `On(o, ON_ARRIVE, Ad)` |
| `EnemyDefeated(e)` | `On(e, ON_DEATH, Ad)` |
| `Travel(kapi)` | `Go(Self())` (kapı olayında) veya `Go(kapi)` |
| `Trigger(...)` | `Area(...)` |
| `LayoutProp("ad")` | `Find("ad")` |
| `RoomWalls()`, `RoomPosition()`, `RoomFade()` | `walls`, `position x y`, `fade s` (oda verisi) |
| `UITitle("ODA")` | `title ODA` (oda verisi) |
| `UIStatus(t)`, `UIMessage(t)` | `UIText(t)` |

## Nesneler ve şablonlar

| Eski | Yeni |
|---|---|
| `Enemy(x,y)` + `EnemyAnimation` + `Set(..., MAX_HEALTH)` ... | `Spawn(x, y, TEMPLATE_GUARD)` veya `spawn guard x y @template.guard` |
| `PlayerAnimation("@anim.hero")` | `Set(PLAYER, ANIMATION, ANIM_HERO)` |
| `PropSprite(o, "@image.desk")` | `Set(o, SPRITE, IMAGE_DESK)` veya `sprite ad @image.desk` |
| `Background(renk)` | `Set(CAMERA, BACKGROUND, renk)` |
| `SeesPlayer(o, r)` | `Sees(o, r)` |
| `Walk(); Run(); Fight();` | `PlayerControl();` |
| `WorldView/CombatView/BehaviorView/ActionView(true)` | `DebugView(VIEW_WORLD | VIEW_COMBAT | ...)` (mag_tools.h) |

## Envanter, anlatı, mini oyun, ses

| Eski | Yeni |
|---|---|
| `ItemData(0, "@item.x")` | project.mag'deki `item` kaydı kendiliğinden yüklenir: `ITEM_X` |
| `TakeItem(i)` / `HasItem(i)` | `AddItem(i, 1)` / `ItemCount(i) > 0` |
| `AddItems/SpendItems/TradeItems` | `AddItem/SpendItem/TradeItem` |
| `UseHealingItem(i, 25)` / `EquipItem(i, w)` | eşya dosyasında `heal 25` / `weapon sword` + `UseItem(i)` |
| `Inventory()` + kendi `P` anahtarın | `Inventory()` (MENU eylemiyle kendisi açılıp kapanır) |
| `CompleteQuest(q)` / `FailQuest(q)` | `EndQuest(q, true)` / `EndQuest(q, false)` |
| `QuestStatus(q)`, `QuestDone(q)`, `QuestFailed(q)` | `Quest(q)` (2 başarılı, 3 başarısız) |
| `MiniGame/MiniDifficulty/MiniTime/MiniDocuments` (Start'ta) | `mini mini.safe minis/safe.mag` + `MAG_MINI 1` dosyası |
| `if (Interact(o)) MiniStart(m)` + `MiniWon(m)` | `MiniTask(o, MINI_X)` + `On(o, ON_DONE, Ad)` veya `mini o @mini.x done Ad` |
| `MiniWon/MiniFailed/MiniCancelled(m)` | `MiniResult(m) == MINI_WON / MINI_FAILED / MINI_CANCELLED` |
| `Sound(0, "@sound.step")` + `PlaySound(0)` | `Sound(SOUND_STEP)` (project.mag'deki sesler kendiliğinden yüklenir) |
| `AudioVolume(bus, %)` | `Volume(bus, %)` |
| `PlayClip(c)` / `EnemyClip(e, c)` / `PlayAction(a)` | `Play(PLAYER, CLIP_X)` / `Play(e, CLIP_X)` / `Play(PLAYER, ACTION_X)` |

## Kayıt

| Eski | Yeni |
|---|---|
| `RememberVersion(&g, sizeof g, 1)` + `TimeTools(true)` | `State(&g, sizeof g, 1)`; kayıt araçları varsayılan açık |
| `SaveObject(&g.x)`, `SaveJob(&g.j)` | gerek yok: tutamaçlar kayıttan aynen döner |
| `SaveFunction(Fn)`, `SaveAction("ad", Fn)` | gerek yok: `EVENT(Fn)` adıyla kaydolur |
| `SaveMigration(1, Cevir)` | `Migration(1, Cevir)` |
| `Checkpoint`, `BugReport`, `Replay*`, `TimeTools` | `mag_tools.h` (geliştirme araçları) |

## Başlıklar

- `mag.h`: oyun kodu (88 fonksiyon).
- `mag_advanced.h`: seyrek işlemler (93).
- `mag_tools.h`: editör ve geliştirme araçları (25).

Ayrıntı: [Ders 40](kullanici/README.md).
