# Asama 19.2: ornek .aseprite dosyalarini uretir (Aseprite dosya bicimi, https://github.com/aseprite/aseprite/blob/main/docs/ase-file-specs.md).
#   examples/aseprite/walker.aseprite      : RGBA, katmanlar (gizli, grup, opaklik), bagli cel, etiketler, slice'lar
#   tests/fixtures/walker_v2.aseprite      : ayni karakterin yeni surumu (yeniden iceri alma testi)
#   tests/fixtures/indexed.aseprite        : indeksli renk, saydam indeks, ham ve sikistirilmamis (stored) cel
#   tests/fixtures/gray.aseprite           : gri tonlu, etiketsiz (butun kareler bekleme klibi)
# Calistir: python tools/make_aseprite_samples.py  (depo kokunde). Dosyalar commit edilir; bu betik yalniz yeniden uretmek icin.
import struct, zlib, os

def string(s):
    b = s.encode('utf-8')
    return struct.pack('<H', len(b)) + b

def chunk(kind, data):
    return struct.pack('<IH', len(data) + 6, kind) + data

def layer(name, flags=1, kind=0, level=0, opacity=255, blend=0):
    return chunk(0x2004, struct.pack('<HHHHHHB3x', flags, kind, level, 0, 0, blend, opacity) + string(name))

def cel_compressed(layer_index, x, y, w, h, pixels, level, opacity=255):
    data = zlib.compress(pixels, level)
    return chunk(0x2005, struct.pack('<HhhBHh5x', layer_index, x, y, opacity, 2, 0) + struct.pack('<HH', w, h) + data)

def cel_raw(layer_index, x, y, w, h, pixels, opacity=255):
    return chunk(0x2005, struct.pack('<HhhBHh5x', layer_index, x, y, opacity, 0, 0) + struct.pack('<HH', w, h) + pixels)

def cel_linked(layer_index, frame):
    return chunk(0x2005, struct.pack('<HhhBHh5x', layer_index, 0, 0, 255, 1, 0) + struct.pack('<H', frame))

def tags(items):
    data = struct.pack('<H8x', len(items))
    for name, a, b, direction, repeat in items:
        data += struct.pack('<HHBH6x3xB', a, b, direction, repeat, 0) + string(name)
    return chunk(0x2018, data)

def slice_chunk(name, keys, pivot):
    data = struct.pack('<III', len(keys), 2 if pivot else 0, 0) + string(name)
    for k in keys:
        data += struct.pack('<IiiII', *k[:5])
        if pivot:
            data += struct.pack('<ii', *k[5:7])
    return chunk(0x2022, data)

def palette(colors):
    data = struct.pack('<III8x', len(colors), 0, len(colors) - 1)
    for r, g, b, a in colors:
        data += struct.pack('<HBBBB', 0, r, g, b, a)
    return chunk(0x2019, data)

def old_palette(colors):
    data = struct.pack('<HBB', 1, 0, len(colors) & 255)
    for r, g, b, a in colors:
        data += struct.pack('<BBB', r, g, b)
    return chunk(0x0004, data)

def color_profile():
    return chunk(0x2007, struct.pack('<HHI8x', 1, 0, 0))

def write(path, width, height, depth, frames, transparent=0, colors=0):
    body = b''
    for duration, chunks in frames:
        data = b''.join(chunks)
        body += struct.pack('<IHHH2xI', 16 + len(data), 0xF1FA, len(chunks) if len(chunks) < 0xFFFF else 0xFFFF, duration, len(chunks)) + data
    header = struct.pack('<IHHHHHIHIIB3xHBBhhHH84x', 128 + len(body), 0xA5E0, len(frames), width, height, depth, 1, 100, 0, 0,
                         transparent, colors, 1, 1, 0, 0, 16, 16)
    assert len(header) == 128
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(header + body)

def rgba(w, h, fn):
    out = bytearray()
    for y in range(h):
        for x in range(w):
            out += bytes(fn(x, y))
    return bytes(out)

W, H = 16, 24
def body_pixels(frame):
    # Govde: frame'e gore mavi tonu; sag tarafa yakin sari isaret (aynalama denetimi), ayaklar adima gore.
    def px(x, y):
        if (x, y) == (10 + frame % 3, 6):
            return (255, 230, 0, 255)
        if 4 <= x < 12 and 3 <= y < 20:
            return (40 + frame * 10, 120 + (x * 7 + y * 13) % 50, 200 - (x * y) % 30, 255)
        if y >= 20 and ((x in (5, 6) and frame % 2 == 0) or (x in (9, 10) and frame % 2 == 1)):
            return (30, 30, 40, 255)
        return (0, 0, 0, 0)
    return rgba(W, H, px)

def walker(path, walk_frames, attack_ms, hand_keys, level):
    shadow = rgba(W, H, lambda x, y: (0, 0, 0, 255) if y >= 22 and 3 <= x < 13 else (0, 0, 0, 0))
    draft = rgba(W, H, lambda x, y: (255, 0, 0, 255))
    names = [('idle', 1, 500)] + [('walk_down', walk_frames, 125), ('walk_left', walk_frames, 125), ('walk_up', walk_frames, 125)] + [('attack', 3, None)]
    frames, items, index = [], [], 0
    for name, count, ms in names:
        items.append((name, index, index + count - 1, 0, 1 if name == 'attack' else 0))
        for i in range(count):
            duration = attack_ms[i] if name == 'attack' else ms
            frames.append(duration)
        index += count
    items.append(('notlar', 0, 0, 0, 0))  # bilinmeyen etiket: uyari
    out = []
    for f, duration in enumerate(frames):
        chunks = []
        if f == 0:
            chunks += [color_profile(), palette([(0, 0, 0, 0), (40, 120, 200, 255)]),
                       layer('Golge', opacity=128), layer('Grup', kind=1), layer('Govde', level=1), layer('Taslak', flags=0)]
            chunks.append(cel_compressed(0, 0, 0, W, H, shadow, level))
        else:
            chunks.append(cel_linked(0, 0))
        chunks.append(cel_compressed(2, 0, 0, W, H, body_pixels(f), level))
        chunks.append(cel_compressed(3, 0, 0, W, H, draft, level))
        if f == 0:
            chunks.append(tags(items))
            chunks.append(slice_chunk('pivot', [(0, 7, 22, 2, 2, 1, 2)], True))
            chunks.append(slice_chunk('hand', hand_keys, False))
        out.append((duration, chunks))
    write(path, W, H, 32, out)

first_attack = 1 + 3 * 4
walker('examples/aseprite/walker.aseprite', 4, [80, 80, 200], [(0, 11, 12, 2, 2), (first_attack + 1, 13, 10, 2, 2)], 9)
second_attack = 1 + 3 * 6
walker('tests/fixtures/walker_v2.aseprite', 6, [80, 80, 300], [(0, 11, 12, 2, 2), (second_attack + 1, 12, 9, 2, 2)], 6)

# Indeksli: 0 saydam, 1 kirmizi, 2 yesil. Kare 0 ham cel, kare 1 stored (seviye 0) zlib; iki etiket.
pal = [(0, 0, 0, 0), (255, 0, 0, 255), (0, 255, 0, 255)]
ind0 = bytes([1 if x < 4 else 0 for y in range(8) for x in range(8)])
ind1 = bytes([2 if y < 4 else 0 for y in range(8) for x in range(8)])
write('tests/fixtures/indexed.aseprite', 8, 8, 8, [
    (100, [old_palette(pal), palette(pal), layer('Arka'), cel_raw(0, 0, 0, 8, 8, ind0), tags([('Bekle', 0, 0, 0, 0), ('Kos', 0, 1, 2, 0)])]),
    (100, [chunk(0x2005, struct.pack('<HhhBHh5x', 0, 0, 0, 255, 2, 0) + struct.pack('<HH', 8, 8) + zlib.compress(ind1, 0))]),
], transparent=0, colors=3)

# Gri tonlu, etiketsiz, cel kaydirmali (x=2, y=1) ve %50 cel opakligi.
gray = bytes([v for y in range(4) for x in range(4) for v in (200, 255)])
write('tests/fixtures/gray.aseprite', 8, 8, 16, [
    (50, [layer('Tek'), cel_compressed(0, 2, 1, 4, 4, gray, 9, opacity=128)]),
    (150, [cel_compressed(0, 0, 0, 4, 4, gray, 9)]),
])
print('ok')
