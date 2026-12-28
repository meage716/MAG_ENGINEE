# cok dosyali karakter ve sigdirilmis sayfa icin kucuk .aseprite fikstürleri (tests/aseprite_multi_tests.c).
#   tests/fixtures/multi_move.aseprite  32x48: idle 8 yon x 2 kare, walk yalniz 4 yon x 2 kare, 'hand' slice'i her karede
#   tests/fixtures/multi_whip.aseprite  32x48: kamci (ozel) 8 yon x 3 kare, tek_on yalniz asagi x 2, hasar 4 yon x 2,
#                                       idle_asagi x 1 (ikinci dosyada ayni klip: ilki alinir), 'hand' kamcida her karede
#   tests/fixtures/multi_small.aseprite 16x16: tuvali farkli yukseklikte (birlestirme reddedilir)
#   tests/fixtures/multi_wide.aseprite  48x48: ayni yukseklik, genis tuval (kamcili klip gibi): genis 4 yon x 2 kare, 'hand'
#   tests/fixtures/multi_big.aseprite   96x96: 4 ozel klip + idle x 8 yon x 1 kare (eski yerlesim 8192'yi asar: tek dosya sigdirilir)
#   tests/fixtures/fx_char.aseprite     32x48: idle 8 yon x 1, vur1 ve vur2 8 yon x 3 kare; yaninda fx_char_baglari.json
#                                       (vurus kareleri, efekt baglari) ve fx_char_efekt/vur1.aseprite (64x64, 'saldiri' 2 kare:
#                                       kare 0 (30..33, 31..33) kirmizi, kare 1 (34..39, 30..31) yesil) (tests/melee_editor_tests.c)
# Her karenin (0,0) pikseli isaret: R = dosya*40+10, G = dosyadaki kare sirasi, B = 77. Calistir: python tools/make_aseprite_multi.py
import struct, zlib, os

def string(s):
    b = s.encode('utf-8')
    return struct.pack('<H', len(b)) + b

def chunk(kind, data):
    return struct.pack('<IH', len(data) + 6, kind) + data

def layer(name, flags=1):
    return chunk(0x2004, struct.pack('<HHHHHHB3x', flags, 0, 0, 0, 0, 0, 255) + string(name))

def cel(layer_index, w, h, pixels):
    return chunk(0x2005, struct.pack('<HhhBHh5x', layer_index, 0, 0, 255, 2, 0) + struct.pack('<HH', w, h) + zlib.compress(pixels, 6))

def tags(items):
    data = struct.pack('<H8x', len(items))
    for name, a, b, repeat in items:
        data += struct.pack('<HHBH6x3xB', a, b, 0, repeat, 0) + string(name)
    return chunk(0x2018, data)

def slice_chunk(name, keys):
    data = struct.pack('<III', len(keys), 0, 0) + string(name)
    for k in keys:
        data += struct.pack('<IiiII', *k)
    return chunk(0x2022, data)

def write(path, width, height, frames):
    body = b''
    for duration, chunks in frames:
        data = b''.join(chunks)
        body += struct.pack('<IHHH2xI', 16 + len(data), 0xF1FA, len(chunks), duration, len(chunks)) + data
    header = struct.pack('<IHHHHHIHIIB3xHBBhhHH84x', 128 + len(body), 0xA5E0, len(frames), width, height, 32, 1, 100, 0, 0,
                         0, 0, 1, 1, 0, 0, 16, 16)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(header + body)

def frame_pixels(w, h, file_id, index):
    out = bytearray()
    for y in range(h):
        for x in range(w):
            if (x, y) == (0, 0):
                out += bytes((file_id * 40 + 10, index, 77, 255))
            elif w // 4 <= x < w - w // 4 and h // 3 <= y < h:
                out += bytes((90, 60 + (index * 7) % 150, 140, 255))
            else:
                out += bytes((0, 0, 0, 0))
    return bytes(out)

DIR8 = ['asagi', 'sol', 'sag', 'yukari', 'asagisol', 'asagisag', 'yukarisol', 'yukarisag']
DIR4 = DIR8[:4]

def build(path, file_id, w, h, clips, hand_clip=None, ms=100):
    """clips: [(ad, yonler, kare, tekrar)]; hand_clip: bu klibin her karesinde 'hand' anahtari (x = 3 + kare sirasi)."""
    items, total, keys = [], 0, []
    for name, dirs, count, repeat in clips:
        for d in dirs:
            tag = name if d is None else name + '_' + d
            items.append((tag, total, total + count - 1, repeat))
            if hand_clip == name:
                for i in range(count):
                    keys.append((total + i, 3 + i, 10 + DIR8.index(d) if d else 10, 1, 1))
            total += count
    frames = []
    for f in range(total):
        chunks = []
        if f == 0:
            chunks += [layer('cizim')]
        chunks.append(cel(0, w, h, frame_pixels(w, h, file_id, f)))
        if f == 0:
            chunks.append(tags(items))
            if keys:
                chunks.append(slice_chunk('hand', keys))
        frames.append((ms, chunks))
    write(path, w, h, frames)

build('tests/fixtures/multi_move.aseprite', 1, 32, 48, [('idle', DIR8, 2, 0), ('walk', DIR4, 2, 0)], hand_clip='idle')
build('tests/fixtures/multi_whip.aseprite', 2, 32, 48,
      [('kamci', DIR8, 3, 1), ('tek', ['asagi'], 2, 1), ('hasar', DIR4, 2, 1), ('idle', ['asagi'], 1, 0)], hand_clip='kamci', ms=55)
build('tests/fixtures/multi_small.aseprite', 3, 16, 16, [('idle', ['asagi'], 1, 0)])
build('tests/fixtures/multi_wide.aseprite', 5, 48, 48, [('genis', DIR4, 2, 1)], hand_clip='genis')
build('tests/fixtures/multi_big.aseprite', 4, 96, 96, [('ozel%02d' % i, DIR8, 1, 1) for i in range(4)] + [('idle', DIR8, 1, 0)])
build('tests/fixtures/fx_char.aseprite', 6, 32, 48, [('idle', DIR8, 1, 0), ('vur1', DIR8, 3, 1), ('vur2', DIR8, 3, 1)])

def fx_pixels(index):
    out = bytearray()
    for y in range(64):
        for x in range(64):
            if index == 0 and 30 <= x <= 33 and 31 <= y <= 33:
                out += bytes((230, 40, 40, 255))
            elif index == 1 and 34 <= x <= 39 and 30 <= y <= 31:
                out += bytes((40, 230, 40, 255))
            else:
                out += bytes((0, 0, 0, 0))
    return bytes(out)

write('tests/fixtures/fx_char_efekt/vur1.aseprite', 64, 64,
      [(30, [layer('Elektrik'), cel(0, 64, 64, fx_pixels(0)), tags([('saldiri', 0, 1, 1)])]), (30, [cel(0, 64, 64, fx_pixels(1))])])
with open('tests/fixtures/fx_char_baglari.json', 'w', encoding='utf-8', newline='\n') as f:
    f.write('''{
  "character_file": "fx_char.aseprite",
  "frame_indexing": "1-based",
  "bindings": [
    {"clip": "vur1_sag", "on_vurus_frame": 2, "effect": "fx_char_efekt/vur1.aseprite", "effect_start_frame": 2,
     "anchors_px": [[10, 20], [12, 22], [14, 24]], "effect_origin_px": [32, 32], "effect_scale_in_source_pixels": 1,
     "effect_behind_body": false},
    {"clip": "vur1_sol", "on_vurus_frame": 2, "effect": "fx_char_efekt/vur1.aseprite", "effect_start_frame": 2,
     "anchors_px": [[10, 20], [12, 22], [14, 24]], "effect_origin_px": [32, 32], "effect_scale_in_source_pixels": 1,
     "effect_behind_body": true},
    {"clip": "vur2_sag", "on_vurus_frame": 1, "effect": "fx_char_efekt/yok.aseprite", "effect_start_frame": 1,
     "anchors_px": [[0, 0]], "effect_origin_px": [32, 32]},
    {"clip": "vur1_capraz", "on_vurus_frame": 1}
  ]
}
''')
print('ok')
