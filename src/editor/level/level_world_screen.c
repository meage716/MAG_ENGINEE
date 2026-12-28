// Seviye rolu, Dunya kipi: odalar izgarada; surukle yerlestir, cizgiyle kapi cifti, sag tik menuleri, katlar, oteki yuz.
// level_objects_screen.c icinden eklenir (lo, lv, LoRowButton oradan).
// --- Dunya ---------------------------------------------------------------------------------------------------------------
static f32 LoWorldCell(void) {
    return ShDp(150) * (lo.wzoom > 0 ? lo.wzoom : 1.0f);
}
static ShRect LoWorldBox(const EdWorldRoom* w) {
    f32 cell = LoWorldCell(), gap = fminf(ShDp(24), cell * 0.16f);
    return (ShRect){lo.world_rect.x + ShDp(16) + ((f32)w->x - lo.wpan_x) * cell,
                    lo.world_rect.y + ShDp(16) + ((f32)w->y - lo.wpan_y) * cell * 0.7f, cell - gap, cell * 0.7f - gap};
}
// Secili baglanti unutulur (oda silindi/yeniden adlandirildi: siralar kayar).
static void LoWorldForget(void) {
    lo.wlink = false;
}
static f32 LoSegmentDistance(f32 px, f32 py, f32 ax, f32 ay, f32 bx, f32 by) {
    f32 dx = bx - ax, dy = by - ay, len = dx * dx + dy * dy;
    f32 k = len > 0 ? ((px - ax) * dx + (py - ay) * dy) / len : 0;
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    f32 x = ax + dx * k - px, y = ay + dy * k - py;
    return sqrtf(x * x + y * y);
}
static void LoLine(f32 x0, f32 y0, f32 x1, f32 y1, u32 color, ShRect clip) {
    int steps = (int)fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) / 2 + 1;
    for (int k = 0; k <= steps; ++k) {
        f32 x = x0 + (x1 - x0) * (f32)k / (f32)steps, y = y0 + (y1 - y0) * (f32)k / (f32)steps;
        if (x >= clip.x && y >= clip.y && x < clip.x + clip.w - 2 && y < clip.y + clip.h - 2) ShFill((ShRect){x, y, 2, 2}, color);
    }
}
static void LoCenterOn(f32 x, f32 y); // level_ease.c
// Bos hucreye ya da (x, y) hucresine yeni oda: oda1, oda2 ...
static void LoWorldNewRoomAt(int x, int y, bool at, int* selected) {
    char name[32];
    for (int k = 1; k < 500; ++k) {
        char ref[64];
        sprintf_s(name, sizeof(name), "oda%d", k);
        sprintf_s(ref, sizeof(ref), "@room.%s", name);
        if (EdFindAsset(ref) < 0) break;
    }
    if (!at) {
        x = 0, y = 0;
        for (int i = 0; i < ed_world_count; ++i)
            if (ed_world[i].floor == lo.wfloor && ed_world[i].x + 1 > x) x = ed_world[i].x + 1;
    }
    int room = EdWorldNewRoom(name, x, y);
    if (room >= 0 && lo.wfloor) (void)EdWorldPut(room, x, y, lo.wfloor); // gorunen kata
    if (room < 0)
        LvSetStatus(ed.error);
    else {
        *selected = room;
        LoWorldForget();
        LvSetStatus("Yeni oda eklendi. Bağla ile başka bir odaya sürükle: kapı çifti açılır.");
        ShToast("Yeni oda eklendi (Ctrl+Z geri alır).");
    }
    EdWorldRefresh();
}
// Secili baglantiyi kaldirir (iki yondeki kapilar).
static void LoWorldUnlink(int a, int b) {
    if (EdWorldDisconnect(a, b)) {
        LoWorldForget();
        LvSetStatus("Bağlantı kaldırıldı: iki odadaki kapılar silindi (Ctrl+Z geri alır).");
        ShToast("Bağlantı kaldırıldı (Ctrl+Z geri alır).");
    } else
        LvSetStatus(ed.error);
    EdWorldRefresh();
}
// Oteki yuz yaratildi: haritadaki yeri, sonra oda acilir (oda paneli ve Dunya menusu).
static void LoOtherSideMade(int twin) {
    const int floor = EdOtherSidePlace(twin);
    if (floor < 0) {
        LvSetStatus(ed.error);
        return;
    }
    char text[160];
    snprintf(text, sizeof(text), "Öteki yüz hazır (Dünya'da %d. kat). Geçiş için bir nesneye sağ tık: Davranış ekle, Öteki yüze geçiş.", floor);
    lo_goto_room = twin, lo.wfloor = floor;
    LoWorldForget();
    LvSetStatus(text);
    ShToast("Öteki yüz yaratıldı (Ctrl+Z geri alır).");
}
enum { LW_OPEN, LW_RENAME, LW_COPY, LW_UNLINK, LW_DELETE, LW_UP, LW_DOWN, LW_TWIN, LW_TWIN_SCENE, LW_TWIN_GO, LW_BASE_GO, LW_FREE, LW_REGION, LW_SEP };
static const u32 lo_region_colors[8] = {0x8C6A4A, 0x4F7A6B, 0x7A5C86, 0x5A7394, 0x93864B, 0x8A4F55, 0x5E8A4C, 0x74706A};
static void LoWorld(ShRect r, int* selected) {
    const ShTheme* t = &shu.theme;
    if (EdDirty()) EdLvSave();
    EdWorldRefresh();
    if (lo.wlink && (lo.wlink_a >= ed.project.count || lo.wlink_b >= ed.project.count)) lo.wlink = false;
    bool room_sel = *selected >= 0 && *selected < ed.project.count && ed.project.entries[*selected].type == MAG_CONTENT_ROOM;
    // Arac cubugu: Tasi | Bagla | Yeni oda | Sil (secili baglanti ya da oda).
    f32 bw = fminf(ShDp(118), (r.w - ShDp(12)) / 4);
    if (LoRowButton(ShId("lo.wmove", 0), (ShRect){r.x, r.y, bw, ShDp(28)}, "Taşı", !lo.world_connect)) lo.world_connect = false;
    if (LoRowButton(ShId("lo.wlink", 0), (ShRect){r.x + bw + ShDp(4), r.y, bw, ShDp(28)}, "Bağla", lo.world_connect))
        lo.world_connect = true;
    if (LoRowButton(ShId("lo.wnew", 0), (ShRect){r.x + 2 * (bw + ShDp(4)), r.y, bw, ShDp(28)}, "Yeni oda", false))
        LoWorldNewRoomAt(0, 0, false, selected);
    const char* del_label = lo.wlink ? "Bağlantıyı kaldır" : "Odayı sil";
    if ((lo.wlink || room_sel) &&
        LoRowButton(ShId("lo.wdel", 0), (ShRect){r.x + 3 * (bw + ShDp(4)), r.y, bw, ShDp(28)}, del_label, false)) {
        if (lo.wlink)
            LoWorldUnlink(lo.wlink_a, lo.wlink_b);
        else
            ShAskDelete(*selected);
    }
    lo.world_rect = (ShRect){r.x, r.y + ShDp(34), r.w, r.h - ShDp(34) - ShDp(24)};
    ShRect area = lo.world_rect;
    ShFill(area, 0x111111);
    ShInput* in = &shu.in;
    f32 cell = LoWorldCell();
    // Katlar (Eksikler 9): ust katta oda varsa serit; yalniz gorunen kat cizilir, baska kata giden kapi ok ile.
    int top = 0;
    for (int i = 0; i < ed_world_count; ++i)
        if (ed_world[i].floor > top) top = ed_world[i].floor;
    if (lo.wfloor > top + 1) lo.wfloor = top + 1;
    ShRect floor_bar = {area.x + ShDp(6), area.y + area.h - ShDp(32), 0, ShDp(26)};
    if (top || lo.wfloor) {
        const f32 fw = ShDp(30), lw = ShTextWidth(SH_FONT_BODY, "Kat", 12) + ShDp(14);
        const int shown = top + (top < 15 ? 2 : 1);
        floor_bar.w = lw + (f32)shown * (fw + ShDp(2)) + ShDp(4);
        if (floor_bar.w > area.w - ShDp(12)) floor_bar.w = area.w - ShDp(12);
    }
    static int links[512][2];
    int link_count = 0;
    for (int i = 0; i < ed_world_count; ++i)
        for (int k = 0; k < ed_world[i].door_count; ++k)
            for (int j = 0; j < ed_world_count; ++j)
                if (ed_world[j].asset == ed_world[i].doors[k] && link_count < 512 && ed_world[i].floor == lo.wfloor && ed_world[j].floor == lo.wfloor) {
                    bool seen = false;
                    for (int q = 0; q < link_count && !seen; ++q)
                        seen = (links[q][0] == j && links[q][1] == i) || (links[q][0] == i && links[q][1] == j);
                    if (!seen) links[link_count][0] = i, links[link_count][1] = j, ++link_count;
                }
    int hover = -1, hover_link = -1;
    for (int i = 0; i < ed_world_count; ++i) {
        ShRect b = LoWorldBox(&ed_world[i]);
        if (lo.world_drag == i && !lo.world_connect) b.x += in->mx - lo.wmx, b.y += in->my - lo.wmy;
        if (ed_world[i].floor == lo.wfloor && ShHover(b) && ShHover(area)) hover = i;
    }
    const bool on_bar = floor_bar.w > 0 && ShHover(floor_bar);
    if (on_bar) hover = -1;
    if (hover < 0 && ShHover(area) && !on_bar) {
        f32 best = ShDp(7);
        for (int q = 0; q < link_count; ++q) {
            ShRect a = LoWorldBox(&ed_world[links[q][0]]), b = LoWorldBox(&ed_world[links[q][1]]);
            f32 d = LoSegmentDistance(in->mx, in->my, a.x + a.w * 0.5f, a.y + a.h * 0.5f, b.x + b.w * 0.5f, b.y + b.h * 0.5f);
            if (d < best) best = d, hover_link = q;
        }
    }
    for (int q = 0; q < link_count; ++q) {
        ShRect a = LoWorldBox(&ed_world[links[q][0]]), b = LoWorldBox(&ed_world[links[q][1]]);
        int ea = ed_world[links[q][0]].asset, eb = ed_world[links[q][1]].asset;
        bool sel = lo.wlink && ((lo.wlink_a == ea && lo.wlink_b == eb) || (lo.wlink_a == eb && lo.wlink_b == ea));
        u32 color = sel ? t->accent : q == hover_link ? 0xD9B98A : 0x866C4F;
        f32 ax = a.x + a.w * 0.5f, ay = a.y + a.h * 0.5f, bx = b.x + b.w * 0.5f, by = b.y + b.h * 0.5f;
        LoLine(ax, ay, bx, by, color, area);
        if (sel || q == hover_link) { // kalin: yanina bir cizgi daha
            LoLine(ax + 1, ay + 1, bx + 1, by + 1, color, area);
            ShRect dot = {(ax + bx) * 0.5f - ShDp(5), (ay + by) * 0.5f - ShDp(5), ShDp(10), ShDp(10)};
            if (dot.x > area.x && dot.y > area.y && dot.x + dot.w < area.x + area.w && dot.y + dot.h < area.y + area.h)
                ShFillRound(dot, 5, color);
        }
    }
    for (int i = 0; i < ed_world_count; ++i) {
        ShRect b = LoWorldBox(&ed_world[i]);
        if (lo.world_drag == i && !lo.world_connect) b.x += in->mx - lo.wmx, b.y += in->my - lo.wmy;
        if (ed_world[i].floor != lo.wfloor || b.x < area.x || b.y < area.y || b.x + b.w > area.x + area.w || b.y + b.h > area.y + area.h) continue;
        bool sel = *selected == ed_world[i].asset;
        ShFillRound(b, 6, sel ? t->accent : t->border);
        ShFillRound(ShInset(b, 1), 5, hover == i ? t->hover : t->panel_alt);
        char name[96];
        ShFriendlyName(ed.project.entries[ed_world[i].asset].id, name, sizeof(name));
        if (b.h > ShDp(26)) ShPvLine((ShRect){b.x + ShDp(8), b.y + ShDp(4), b.w - ShDp(16), ShDp(20)}, 13, t->text, name);
        char size[48];
        sprintf_s(size, sizeof(size), "%d × %d", ed_world[i].width, ed_world[i].height);
        bool up = false, down = false;
        for (int k = 0; k < ed_world[i].door_count; ++k)
            for (int j = 0; j < ed_world_count; ++j)
                if (ed_world[j].asset == ed_world[i].doors[k]) up |= ed_world[j].floor > lo.wfloor, down |= ed_world[j].floor < lo.wfloor;
        if (up || down) strcat_s(size, sizeof(size), up && down ? "  · üst ve alt kat" : up ? "  · üst kata" : "  · alt kata");
        if (b.h > ShDp(46)) ShPvLine((ShRect){b.x + ShDp(8), b.y + ShDp(24), b.w - ShDp(16), ShDp(18)}, 11, t->dim, size);
        const EdWorldRoom* wr = &ed_world[i];
        char side[140] = "";
        if (wr->base >= 0) {
            char of[64];
            ShFriendlyName(ed.project.entries[wr->base].id, of, sizeof(of));
            snprintf(side, sizeof(side), "öteki yüz: %s", of);
        }
        if (wr->region[0]) { // solda bolgenin renk seridi
            int region = 0;
            for (int k = 0; k < ed.project.region_count; ++k)
                if (!strcmp(ed.project.regions[k].name, wr->region)) region = k;
            ShFillRound((ShRect){b.x + ShDp(2), b.y + ShDp(5), ShDp(3), b.h - ShDp(10)}, 1, lo_region_colors[region & 7]);
            if (!side[0]) snprintf(side, sizeof(side), "bölge: %s", wr->region);
        }
        if (side[0] && b.h > ShDp(66)) ShPvLine((ShRect){b.x + ShDp(8), b.y + ShDp(42), b.w - ShDp(16), ShDp(18)}, 11, wr->base >= 0 ? t->accent : t->dim, side);
    }
    if (lo.world_drag >= 0 && lo.world_connect) {
        ShRect a = LoWorldBox(&ed_world[lo.world_drag]);
        LoLine(a.x + a.w * 0.5f, a.y + a.h * 0.5f, in->mx, in->my, 0xC9A25F, area);
    }
    if (floor_bar.w > 0) {
        ShFillRound(floor_bar, 4, t->panel);
        const f32 fw = ShDp(30), lw = ShTextWidth(SH_FONT_BODY, "Kat", 12) + ShDp(14);
        ShPvLine((ShRect){floor_bar.x + ShDp(6), floor_bar.y, lw, floor_bar.h}, 12, t->dim, "Kat");
        f32 x = floor_bar.x + lw;
        for (int k = 0; k <= top + 1 && k < 16 && x + fw <= floor_bar.x + floor_bar.w; ++k, x += fw + ShDp(2)) {
            char label[8];
            if (k > top && k != lo.wfloor) strcpy_s(label, sizeof(label), "+");
            else snprintf(label, sizeof(label), "%d", k);
            ShRect b = {x, floor_bar.y + ShDp(2), fw, floor_bar.h - ShDp(4)};
            ShFieldSeen(ShId("lo.wfloor", k), b);
            if (LoRowButton(ShId("lo.wfloor", k), b, label, k == lo.wfloor)) {
                lo.wfloor = k, lo.wlink = false;
                if (k > top) LvSetStatus("Boş kat: Yeni oda buraya eklenir. Bir odayı taşımak için sağ tık > Üst kata al.");
            }
        }
    }
    // Tekerlek: yakinlastir (fare altindaki hucre yerinde kalir).
    if (ShHover(area) && in->wheel) {
        f32 old = lo.wzoom > 0 ? lo.wzoom : 1, next = old * (in->wheel > 0 ? 1.15f : 1 / 1.15f);
        next = next < 0.4f ? 0.4f : next > 2.0f ? 2.0f : next;
        f32 fx = (in->mx - area.x - ShDp(16)) / (ShDp(150) * old) + lo.wpan_x, fy = (in->my - area.y - ShDp(16)) / (ShDp(150) * old * 0.7f) + lo.wpan_y;
        lo.wzoom = next;
        lo.wpan_x = fx - (in->mx - area.x - ShDp(16)) / (ShDp(150) * next);
        lo.wpan_y = fy - (in->my - area.y - ShDp(16)) / (ShDp(150) * next * 0.7f);
        in->wheel = 0;
    }
    // Sag tus: surukle = kaydir, tikla = menu (oda / baglanti / bos yer).
    if (in->rpressed && ShHover(area) && !on_bar) {
        lo.wrclick = true;
        lo.wpanning = false;
        lo.wrx = in->mx, lo.wry = in->my, lo.wpx = lo.wpan_x, lo.wpy = lo.wpan_y;
    }
    if (lo.wrclick && in->rdown) {
        f32 dx = in->mx - lo.wrx, dy = in->my - lo.wry;
        if (fabsf(dx) + fabsf(dy) > ShDp(4)) lo.wpanning = true;
        if (lo.wpanning) {
            lo.wpan_x = lo.wpx - dx / cell;
            lo.wpan_y = lo.wpy - dy / (cell * 0.7f);
        }
    }
    uint64_t menu_id = ShId("lo.wmenu", 0);
    if (lo.wrclick && !in->rdown) {
        lo.wrclick = false;
        if (!lo.wpanning) {
            lo.wmenu_x = lo.wrx, lo.wmenu_y = lo.wry;
            if (hover >= 0) {
                static const char* const labels[LW_SEP + 1] = {"Aç", "Yeniden adlandır   F2", "Çoğalt", "Bağlantılarını kaldır", "Sil   Delete", "Üst kata al", "Alt kata al",
                                                               "Öteki yüzünü yarat (aynadaki hâli)", "Öteki yüz: yalnız görünüşü", "Öteki yüzünü aç", "Asıl odayı aç",
                                                               "Bağımsız odaya çevir", "Bölgesi ▸", "-"};
                static const char* items[24];
                const EdWorldRoom* wr = &ed_world[hover];
                int count = 0;
                bool twin = false;
                for (int i = 0; i < ed_world_count; ++i) twin |= ed_world[i].base == wr->asset;
                for (int k = LW_OPEN; k <= LW_UP; ++k) lo.wmenu_act[count++] = k;
                if (lo.wfloor) lo.wmenu_act[count++] = LW_DOWN;
                lo.wmenu_act[count++] = LW_SEP;
                if (wr->base >= 0) lo.wmenu_act[count++] = LW_BASE_GO, lo.wmenu_act[count++] = LW_FREE;
                else if (twin) lo.wmenu_act[count++] = LW_TWIN_GO;
                else lo.wmenu_act[count++] = LW_TWIN, lo.wmenu_act[count++] = LW_TWIN_SCENE;
                if (ed.project.region_count) lo.wmenu_act[count++] = LW_REGION;
                for (int k = 0; k < count; ++k) items[k] = labels[lo.wmenu_act[k]];
                lo.wmenu_kind = 1;
                lo.wmenu_room = *selected = ed_world[hover].asset;
                lo.wlink = false;
                ShFieldMenuOpen(menu_id, lo.wrx, lo.wry, items, count);
            } else if (hover_link >= 0) {
                static const char* items[1] = {"Bağlantıyı kaldır   Delete"};
                lo.wmenu_kind = 2;
                lo.wmenu_a = ed_world[links[hover_link][0]].asset;
                lo.wmenu_b = ed_world[links[hover_link][1]].asset;
                lo.wlink = true, lo.wlink_a = lo.wmenu_a, lo.wlink_b = lo.wmenu_b;
                ShFieldMenuOpen(menu_id, lo.wrx, lo.wry, items, 1);
            } else {
                static const char* items[1] = {"Yeni oda"};
                lo.wmenu_kind = 3;
                ShFieldMenuOpen(menu_id, lo.wrx, lo.wry, items, 1);
            }
        }
        lo.wpanning = false;
    }
    int picked = -1;
    if (ShFieldMenuPicked(menu_id, &picked)) {
        if (lo.wmenu_kind == 1) picked = picked >= 0 && picked < 24 ? lo.wmenu_act[picked] : -1;
        if (lo.wmenu_kind == 1 && picked == LW_REGION) { // alt menu
            static const char* items[MAG_REGION_LIMIT + 1] = {"(bölgesiz)"};
            for (int i = 0; i < ed.project.region_count; ++i) items[i + 1] = ed.project.regions[i].name;
            lo.wmenu_kind = 4;
            ShFieldMenuOpen(menu_id, lo.wmenu_x, lo.wmenu_y, items, ed.project.region_count + 1);
            return;
        }
        if (lo.wmenu_kind == 4 && picked >= 0 && picked <= ed.project.region_count) {
            if (EdRoomRegion(lo.wmenu_room, picked ? ed.project.regions[picked - 1].name : NULL)) LvSetStatus(picked ? "Oda bölgeye alındı." : "Oda bölgeden çıkarıldı.");
            else LvSetStatus(ed.error);
            EdWorldRefresh();
        }
        if (lo.wmenu_kind == 1 && lo.wmenu_room >= 0 && lo.wmenu_room < ed.project.count) {
            int go = -1;
            for (int i = 0; i < ed_world_count && picked >= LW_TWIN_GO; ++i) {
                if (picked == LW_TWIN_GO && ed_world[i].base == lo.wmenu_room) go = ed_world[i].asset;
                if (picked == LW_BASE_GO && ed_world[i].asset == lo.wmenu_room) go = ed_world[i].base;
            }
            if (go >= 0) {
                *selected = go;
                lv.mode = LV_MODE_OBJECTS;
                LvSetStatus("Oda açıldı.");
                return;
            }
            if (picked == LW_TWIN || picked == LW_TWIN_SCENE) {
                const int made = EdOtherSideNew(lo.wmenu_room, picked == LW_TWIN_SCENE);
                if (made < 0) LvSetStatus(ed.error);
                else LoOtherSideMade(made), lo_goto_room = -1, *selected = made; // haritada kalinir
                EdWorldRefresh();
            } else if (picked == LW_FREE) {
                LvSetStatus(EdOtherSideFree(lo.wmenu_room) ? "Artık bağımsız bir oda (Ctrl+Z geri alır)." : ed.error);
                EdWorldRefresh();
            }
            if (picked == 0) {
                *selected = lo.wmenu_room;
                lv.mode = LV_MODE_OBJECTS;
                LvSetStatus("Oda açıldı.");
                return;
            } else if (picked == 1)
                ShAskRename(lo.wmenu_room);
            else if (picked == 2)
                ShAskDuplicate(lo.wmenu_room);
            else if (picked == 3) {
                if (EdWorldDisconnectAll(lo.wmenu_room)) {
                    LvSetStatus("Odanın bütün bağlantıları kaldırıldı (Ctrl+Z geri alır).");
                    ShToast("Bağlantılar kaldırıldı (Ctrl+Z geri alır).");
                } else
                    LvSetStatus(ed.error);
                EdWorldRefresh();
            } else if (picked == 4)
                ShAskDelete(lo.wmenu_room);
            else if (picked == 5 || picked == 6) {
                for (int i = 0; i < ed_world_count; ++i)
                    if (ed_world[i].asset == lo.wmenu_room) {
                        const int to = lo.wfloor + (picked == 5 ? 1 : -1);
                        int x = ed_world[i].x;
                        for (int j = 0; j < ed_world_count; ++j) // o katta hucre doluysa saga kayar
                            if (j != i && ed_world[j].floor == to && ed_world[j].x == x && ed_world[j].y == ed_world[i].y) ++x, j = -1;
                        if (EdWorldPut(lo.wmenu_room, x, ed_world[i].y, to)) lo.wfloor = to, LvSetStatus("Oda haritada öteki kata alındı.");
                        else LvSetStatus(ed.error);
                        break;
                    }
                EdWorldRefresh();
            }
        } else if (lo.wmenu_kind == 2 && picked == 0)
            LoWorldUnlink(lo.wmenu_a, lo.wmenu_b);
        else if (lo.wmenu_kind == 3 && picked == 0) {
            int x = (int)floorf((lo.wmenu_x - area.x - ShDp(16)) / cell + lo.wpan_x);
            int y = (int)floorf((lo.wmenu_y - area.y - ShDp(16)) / (cell * 0.7f) + lo.wpan_y);
            bool used = false;
            for (int i = 0; i < ed_world_count; ++i) used |= ed_world[i].floor == lo.wfloor && ed_world[i].x == x && ed_world[i].y == y;
            LoWorldNewRoomAt(x, y, !used, selected);
        }
        lo.wmenu_kind = 0;
    }
    // Klavye: Delete secili baglantiyi kaldirir ya da secili odayi siler; F2 adlandirir.
    if (shu.focus == 0 && !shf.popup) {
        if (in->del) {
            if (lo.wlink)
                LoWorldUnlink(lo.wlink_a, lo.wlink_b);
            else if (room_sel)
                ShAskDelete(*selected);
            in->del = false;
        }
        if (in->f2 && room_sel) ShAskRename(*selected);
        if (in->escape && lo.wlink) lo.wlink = false;
    }
    uint64_t id = ShId("lo.world", 0);
    if (in->pressed && hover >= 0 && in->double_click) { // 27.5a: cift tik odayi Nesneler kipinde acar
        *selected = ed_world[hover].asset;
        ShPvSetRoom(ed.project.entries[*selected].file); // onizleme de o odada
        lv.mode = LV_MODE_OBJECTS;
        lo.world_drag = -1;
        LvSetStatus("Oda açıldı.");
        return;
    }
    if (in->pressed && hover >= 0 && !on_bar) {
        shu.active = id;
        lo.world_drag = hover;
        lo.wmx = in->mx;
        lo.wmy = in->my;
        *selected = ed_world[hover].asset;
        lo.wlink = false;
    } else if (in->pressed && hover_link >= 0) { // baglantiya tik: secilir
        lo.wlink = true;
        lo.wlink_a = ed_world[links[hover_link][0]].asset;
        lo.wlink_b = ed_world[links[hover_link][1]].asset;
        LvSetStatus("Bağlantı seçili: Delete ya da Bağlantıyı kaldır.");
    } else if (in->pressed && ShHover(area))
        lo.wlink = false;
    if (lo.world_drag >= 0 && (in->released || !in->down)) {
        int from = lo.world_drag;
        lo.world_drag = -1;
        if (shu.active == id) shu.active = 0;
        if (lo.world_connect) {
            if (hover >= 0 && hover != from) {
                if (EdWorldConnect(ed_world[from].asset, ed_world[hover].asset)) {
                    LvSetStatus("Kapı çifti eklendi (iki odaya da). Kaldırmak için çizgiye tıkla, Delete.");
                    ShToast("Odalar bağlandı (Ctrl+Z geri alır).");
                } else
                    LvSetStatus(ed.error);
            }
        } else {
            int dx = (int)floorf((in->mx - lo.wmx) / cell + 0.5f), dy = (int)floorf((in->my - lo.wmy) / (cell * 0.7f) + 0.5f);
            if ((dx || dy) && !EdWorldMove(ed_world[from].asset, ed_world[from].x + dx, ed_world[from].y + dy))
                LvSetStatus(ed.error);
        }
    }
    const char* hint = lo.world_connect ? "Bir odadan diğerine sürükle: kapı çifti açılır. Çizgiye tıkla + Delete: kaldırır."
                       : lo.wlink       ? "Bağlantı seçili: Delete kaldırır, Esc bırakır."
                                        : "Sürükle: yerleştir · çift tık: aç · sağ tık: menü · sağ sürükle: kaydır · tekerlek: yakınlaştır";
    ShPvLine((ShRect){r.x + ShDp(4), r.y + r.h - ShDp(22), r.w - ShDp(8), ShDp(22)}, 12, lv.status[0] ? 0xE5C07B : t->dim,
             lv.status[0] ? lv.status : hint);
}

