# 28.4: takili parca katmanlari ('+' ile baslayan) icin kucuk .aseprite fiksturleri (tests/wear_tests.c).
#   tests/fixtures/wear_char.aseprite     32x48: idle 4 yon x 1, walk 4 yon x 2 kare (12 kare). Katmanlar: 'govde' (gri dolgu),
#                                         '+Kolye' 2x2 kirmizi (15 + kare sirasi % 2, 14), '+Yara' (gizli) 3x3 yesil (10, 20),
#                                         grup '+Pelerin' > 'kumas' 1x6 mavi (24, 16)
#   tests/fixtures/wear_char_v2.aseprite  ayni, kolye sari
# Calistir: python tools/make_aseprite_wear.py (depo kokunde).
import struct
from make_aseprite_multi import chunk, string, tags, write
import zlib

W, H, DIR4 = 32, 48, ['asagi', 'sol', 'sag', 'yukari']

def layer(name, flags=1, kind=0, level=0):
    return chunk(0x2004, struct.pack('<HHHHHHB3x', flags, kind, level, 0, 0, 0, 255) + string(name))

def cel(index, x, y, w, h, color):
    return chunk(0x2005, struct.pack('<HhhBHh5x', index, x, y, 255, 2, 0) + struct.pack('<HH', w, h) + zlib.compress(bytes(color) * (w * h), 6))

def build(path, chain):
    items, total = [], 0
    for name, count in (('idle', 1), ('walk', 2)):
        for d in DIR4:
            items.append((name + '_' + d, total, total + count - 1, 0))
            total += count
    frames = []
    for f in range(total):
        chunks = [layer('govde'), layer('+Kolye'), layer('+Yara', 0), layer('+Pelerin', 1, 1), layer('kumas', 1, 0, 1)] if f == 0 else []
        chunks += [cel(0, 8, 8, 16, 40, (90, 90 + f, 90, 255)), cel(1, 15 + f % 2, 14, 2, 2, chain), cel(2, 10, 20, 3, 3, (40, 200, 40, 255)),
                   cel(4, 24, 16, 1, 6, (40, 40, 200, 255))]
        if f == 0:
            chunks.append(tags(items))
        frames.append((100, chunks))
    write(path, W, H, frames)

if __name__ == '__main__':
    build('tests/fixtures/wear_char.aseprite', (200, 40, 40, 255))
    build('tests/fixtures/wear_char_v2.aseprite', (220, 200, 40, 255))
