// Sesin odada yayilmasi (Eksikler 18): odanin yankisi (oda kaydi echo) ve duvarin arkasindaki konumlu sesin boguklugu
// (ayar sound_walls). Ikisi de oda verisinden ve konumlardan her karede hesaplanir; durum tutmaz, kayda girmez.
static int MagRoomEcho(int* kind) { // donus: yuzde (0: yanki yok)
    if (mag_echo_cache.room != mag_room_id) {
        mag_echo_cache.room = mag_room_id;
        mag_echo_cache.kind = mag_echo_cache.amount = 0;
        const char* file = mag_room_id <= MAG_ROOM_BASE ? MagContentFileAt(MAG_CONTENT_ROOM, MAG_ROOM_BASE - mag_room_id) : NULL;
        static char text[MAG_ROOM_TEXT_BYTES];
        if (file && MagReadRoomText(file, text, sizeof(text))) {
            char *context = NULL, *inner = NULL;
            for (char* row = strtok_s(text, "\r\n", &context); row; row = strtok_s(NULL, "\r\n", &context)) {
                while (*row == ' ' || *row == '\t') ++row;
                if (strncmp(row, "echo", 4) || (row[4] != ' ' && row[4] != '\t')) continue;
                char* hash = strchr(row, '#');
                if (hash) *hash = 0;
                char* w[4];
                int n = 0;
                for (char* word = strtok_s(row, " \t", &inner); word && n < 4; word = strtok_s(NULL, " \t", &inner))
                    w[n++] = word;
                (void)MagEchoRecord(w, n, &mag_echo_cache.kind, &mag_echo_cache.amount);
            }
        }
    }
    *kind = mag_echo_cache.kind;
    return mag_echo_cache.amount;
}
// Kaynakla oyuncunun ayagi arasinda gecilmez karo ya da bolme duvari var mi. Duvara asili kaynak (saat, cesme) once
// oyuncuya dogru duvardan cikarilir; yoksa kendi duvari onu hep bogardi.
static bool MagVoiceMuffled(const MagVoice* v) {
    if (!mag_ui_config.sound_walls || !(v->flags & MAG_VOICE_POSITIONED) || !mag_player.active) return false;
    const f32 lx = mag_player.x + mag_player.width * 0.5f, ly = mag_player.y + mag_player.height;
    const f32 dx = lx - v->x, dy = ly - v->y, d = sqrtf(dx * dx + dy * dy);
    if (d < 1) return false;
    f32 x = v->x, y = v->y;
    for (f32 out = 0; out < 96 && out < d; out += 8, x += dx / d * 8, y += dy / d * 8)
        if (!MagTilesRect(x, y, 1, 1, MAG_TILE_SOLID) && !MagPartitionRect(x, y, 1, 1, MAG_TILE_SOLID)) break;
    return MagTilesSight(x, y, lx, ly) || MagPartitionPath(x, y, lx, ly, 0, 0, MAG_TILE_SOLID);
}
