# Kullanim kilavuzunun (docs/kullanici/KILAVUZ.md) ornek dosyalari: "Kayip Anahtar" oyununun cizimleri ve sesleri.
#   examples/kilavuz/kahraman.aseprite  : oyuncu, dort yon, etiketler bekle_* ve yuru_*
#   examples/kilavuz/*.png              : Nermin Teyze (ayakta ve iki portre), esyalar, kapi, anahtar
#   examples/kilavuz/*.wav              : ruzgar (dongu), kapi, adim
# Calistir (depo kokunde): python tools/make_guide_samples.py   Dosyalar commit edilir; betik yalniz yeniden uretmek icindir.
import math, os, random, struct, zlib

OUT = 'examples/kilavuz'
INK = (34, 30, 42, 255)
CLEAR = (0, 0, 0, 0)


class Canvas:
    def __init__(self, w, h):
        self.w, self.h, self.px = w, h, [CLEAR] * (w * h)

    def dot(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y * self.w + x] = c if len(c) == 4 else c + (255,)

    def box(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.dot(i, j, c)

    def oval(self, cx, cy, rx, ry, c):
        for j in range(int(cy - ry), int(cy + ry) + 1):
            for i in range(int(cx - rx), int(cx + rx) + 1):
                if ((i - cx) / rx) ** 2 + ((j - cy) / ry) ** 2 <= 1:
                    self.dot(i, j, c)

    def outline(self, c=INK):
        src = list(self.px)
        for y in range(self.h):
            for x in range(self.w):
                if src[y * self.w + x][3]:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    i, j = x + dx, y + dy
                    if 0 <= i < self.w and 0 <= j < self.h and src[j * self.w + i][3]:
                        self.dot(x, y, c)
                        break
        return self

    def bytes(self):
        return b''.join(bytes(p) for p in self.px)

    def save(self, name):
        raw = b''.join(b'\0' + self.bytes()[y * self.w * 4:(y + 1) * self.w * 4] for y in range(self.h))
        def part(kind, data):
            return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
        with open(f'{OUT}/{name}', 'wb') as f:
            f.write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', self.w, self.h, 8, 6, 0, 0, 0)) +
                    part(b'IDAT', zlib.compress(raw, 9)) + part(b'IEND', b''))


SKIN, SKIN2 = (226, 178, 142), (196, 142, 110)


def person(side, step, coat, coat2, hair, hair2, legs, skirt=False, bun=False):
    """side: 0 onden, 1 sola, 2 saga, 3 arkadan. step: 0 durur, 1..4 yurur."""
    c = Canvas(32, 48)
    lift = {0: (0, 0), 1: (2, 0), 2: (0, 0), 3: (0, 2), 4: (0, 0)}[step]
    bob = 1 if step in (1, 3) else 0
    y = 3 - bob + 1
    profile = side in (1, 2)
    # bacaklar
    if skirt:
        c.box(11, y + 28, 10, 11, coat2), c.box(10, y + 33, 12, 6, coat2)
        c.box(12, y + 39, 3, 3, INK), c.box(17, y + 39, 3, 3, INK)
    elif profile:
        swing = {0: 0, 1: 3, 2: 0, 3: -3, 4: 0}[step]
        c.box(14 - swing, y + 29, 4, 11, tuple(v * 3 // 4 for v in legs)), c.box(13 - swing, y + 40, 5, 2, INK)
        c.box(14 + swing, y + 29, 4, 11, legs), c.box(13 + swing, y + 40, 5, 2, INK)
    else:
        c.box(11, y + 29, 4, 11 - lift[0], legs), c.box(17, y + 29, 4, 11 - lift[1], legs)
        c.box(11, y + 40 - lift[0], 4, 2, INK), c.box(17, y + 40 - lift[1], 4, 2, INK)
    # govde
    if profile:
        c.box(11, y + 15, 10, 15, coat), c.box(11 if side == 2 else 18, y + 15, 3, 15, coat2)
        arm = {0: 0, 1: -2, 2: 0, 3: 2, 4: 0}[step]
        c.box(14 + arm, y + 17, 4, 10, coat2), c.box(14 + arm, y + 27, 4, 2, SKIN)
    else:
        c.box(9, y + 15, 14, 15, coat), c.box(9, y + 27, 14, 3, coat2)
        c.box(7, y + 16, 3, 10, coat2), c.box(22, y + 16, 3, 10, coat2)
        c.box(7, y + 26 - lift[1] // 2, 3, 2, SKIN), c.box(22, y + 26 - lift[0] // 2, 3, 2, SKIN)
        if side == 0:
            c.box(15, y + 15, 2, 12, coat2)
    # bas
    c.oval(16, y + 8, 7, 7, SKIN)
    if side == 0:
        c.box(9, y + 1, 14, 4, hair), c.box(9, y + 4, 2, 5, hair), c.box(21, y + 4, 2, 5, hair), c.box(11, y + 1, 7, 2, hair2)
        c.box(13, y + 8, 2, 2, INK), c.box(18, y + 8, 2, 2, INK), c.box(15, y + 12, 3, 1, SKIN2)
    elif side == 3:
        c.oval(16, y + 7, 7, 6, hair), c.box(11, y + 2, 7, 2, hair2)
    else:
        flip = -1 if side == 1 else 1
        c.box(9, y + 1, 14, 4, hair)
        c.box(9 if side == 2 else 18, y + 3, 5, 8, hair), c.box(11, y + 1, 7, 2, hair2)
        c.box(16 + 4 * flip - (1 if side == 1 else 0), y + 8, 2, 2, INK)
        c.dot(16 + 7 * flip, y + 10, SKIN)
    if bun:
        c.oval(16 if side in (0, 3) else (9 if side == 2 else 23), y - 0, 4, 3, hair2)
        if side == 0:
            c.box(12, y + 7, 4, 4, (236, 226, 190)), c.box(17, y + 7, 4, 4, (236, 226, 190))
            c.box(13, y + 8, 2, 2, INK), c.box(18, y + 8, 2, 2, INK), c.dot(16, y + 8, INK)
    return c.outline()


def hero(side, step):
    return person(side, step, (74, 104, 140), (52, 74, 108), (92, 58, 42), (126, 82, 56), (66, 60, 78))


# --- Aseprite dosyasi (tools/make_aseprite_samples.py ile ayni bicim) ---
def text(s):
    b = s.encode('utf-8')
    return struct.pack('<H', len(b)) + b


def chunk(kind, data):
    return struct.pack('<IH', len(data) + 6, kind) + data


def aseprite(path, frames, tags):
    w, h, body = frames[0][1].w, frames[0][1].h, b''
    for i, (ms, c) in enumerate(frames):
        parts = []
        if not i:
            parts.append(chunk(0x2004, struct.pack('<HHHHHHB3x', 1, 0, 0, 0, 0, 0, 255) + text('Kahraman')))
        parts.append(chunk(0x2005, struct.pack('<HhhBHh5x', 0, 0, 0, 255, 2, 0) + struct.pack('<HH', w, h) + zlib.compress(c.bytes(), 9)))
        if not i:
            data = struct.pack('<H8x', len(tags))
            for name, a, b in tags:
                data += struct.pack('<HHBH6x3xB', a, b, 0, 0, 0) + text(name)
            parts.append(chunk(0x2018, data))
        data = b''.join(parts)
        body += struct.pack('<IHHH2xI', 16 + len(data), 0xF1FA, len(parts), ms, len(parts)) + data
    head = struct.pack('<IHHHHHIHIIB3xHBBhhHH84x', 128 + len(body), 0xA5E0, len(frames), w, h, 32, 1, 100, 0, 0, 0, 0, 1, 1, 0, 0, 16, 16)
    with open(path, 'wb') as f:
        f.write(head + body)


def portrait(happy):
    c = Canvas(96, 96)
    hair, hair2, dress, dress2 = (176, 172, 184), (214, 210, 218), (122, 70, 92), (92, 50, 72)
    c.oval(48, 14, 15, 11, hair), c.oval(45, 11, 8, 5, hair2)
    c.oval(48, 104, 40, 34, dress), c.oval(48, 112, 30, 30, dress2)
    c.box(41, 66, 14, 12, SKIN2)
    c.oval(48, 46, 27, 30, SKIN)
    for x in range(20, 77):
        top = 18 + int(((x - 48) / 28) ** 2 * 26)
        c.box(x, max(14, top - 6), 1, 14 if 26 < x < 70 else 22, hair if (x // 3) % 3 else hair2)
    for ex in (36, 60):
        c.oval(ex, 47, 10, 9, INK), c.oval(ex, 47, 8, 7, (238, 232, 208))
        if happy:
            for i in range(-5, 6):
                c.box(ex + i, 47 + abs(i) // 2 - 1, 1, 2, INK)
        else:
            c.oval(ex, 48, 3, 3, INK), c.dot(ex - 1, 46, (255, 255, 255))
        c.box(ex - 6, 36 - (2 if happy else 0), 12, 2, hair)
    c.box(46, 46, 4, 2, INK), c.box(47, 52, 3, 7, SKIN2)
    if happy:
        for i in range(-9, 10):
            c.box(48 + i, 68 - i * i // 18, 1, 3, (150, 60, 62))
        c.oval(30, 60, 5, 3, (232, 150, 128)), c.oval(66, 60, 5, 3, (232, 150, 128))
    else:
        c.box(41, 67, 14, 2, (150, 80, 74))
    return c.outline()


def wood(c, x, y, w, h, base, seed):
    r = random.Random(seed)
    c.box(x, y, w, h, base)
    for _ in range(w * h // 40):
        i, j, n = x + r.randrange(w), y + r.randrange(h), r.randrange(3, 9)
        c.box(i, j, min(n, x + w - i), 1, tuple(v * 9 // 10 for v in base))


def things():
    c = Canvas(48, 68)  # dolap
    wood(c, 2, 4, 44, 58, (122, 82, 56), 1)
    c.box(2, 2, 44, 5, (150, 104, 70)), c.box(4, 62, 6, 5, (88, 58, 42)), c.box(38, 62, 6, 5, (88, 58, 42))
    for x in (5, 25):
        wood(c, x, 11, 18, 47, (142, 98, 66), x)
        c.box(x, 11, 18, 1, (170, 122, 84)), c.box(x, 57, 18, 1, (92, 60, 42))
    c.box(20, 33, 2, 5, (226, 190, 96)), c.box(26, 33, 2, 5, (226, 190, 96))
    c.outline().save('dolap.png')
    c = Canvas(64, 44)  # masa
    wood(c, 2, 8, 60, 14, (150, 106, 72), 2)
    c.box(2, 22, 60, 5, (110, 74, 52)), c.box(5, 27, 5, 15, (92, 60, 42)), c.box(54, 27, 5, 15, (92, 60, 42))
    c.oval(22, 11, 9, 4, (222, 214, 196)), c.oval(22, 10, 5, 2, (120, 70, 48)), c.box(38, 9, 14, 8, (232, 224, 200)), c.box(40, 11, 10, 1, (120, 120, 130)), c.box(40, 13, 8, 1, (120, 120, 130))
    c.outline().save('masa.png')
    c = Canvas(28, 46)  # saksi
    for a in range(0, 360, 30):
        for d in range(3, 14):
            c.oval(14 + math.cos(math.radians(a)) * d * 0.8, 15 + math.sin(math.radians(a)) * d * 0.9, 1.6, 1.6, (78, 132, 86) if (a // 30) % 2 else (104, 160, 98))
    c.box(6, 29, 16, 4, (186, 102, 72)), c.box(8, 33, 12, 11, (158, 82, 58))
    c.outline().save('saksi.png')
    c = Canvas(34, 62)  # kapi
    wood(c, 2, 2, 30, 58, (104, 70, 50), 3)
    c.box(6, 7, 22, 20, (82, 54, 40)), c.box(6, 33, 22, 22, (82, 54, 40)), c.box(8, 9, 18, 16, (126, 170, 180)), c.box(16, 9, 2, 16, (82, 54, 40)), c.box(26, 29, 3, 4, (226, 190, 96))
    c.outline().save('kapi.png')
    c = Canvas(24, 24)  # anahtar
    gold, dark = (226, 186, 88), (176, 134, 56)
    c.oval(7, 8, 5, 5, gold), c.oval(7, 8, 2, 2, CLEAR), c.box(11, 7, 10, 3, gold), c.box(17, 10, 2, 4, dark), c.box(20, 10, 2, 3, dark)
    c.outline().save('anahtar.png')
    c = Canvas(56, 84)  # agac
    c.box(24, 52, 9, 30, (104, 74, 54)), c.box(24, 52, 3, 30, (80, 56, 42))
    for x, y, r, col in ((28, 24, 22, (64, 108, 74)), (16, 36, 14, (56, 96, 68)), (40, 36, 14, (56, 96, 68)), (24, 18, 13, (92, 144, 92)), (34, 28, 9, (92, 144, 92))):
        c.oval(x, y, r, r * 0.9, col)
    c.outline().save('agac.png')


def wav(name, seconds, fn, rate=44100):
    n = int(seconds * rate)
    data = b''.join(struct.pack('<h', max(-32767, min(32767, int(fn(i / rate, i / n) * 32767)))) for i in range(n))
    with open(f'{OUT}/{name}', 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, rate, rate * 2, 2, 16) + b'data' + struct.pack('<I', len(data)) + data)


def sounds():
    r = random.Random(7)
    state = [0.0]
    def wind(t, k):  # dongu: basi ve sonu ayni yukseklikte
        state[0] += (r.uniform(-1, 1) - state[0]) * 0.02
        return state[0] * (0.9 + 0.5 * math.sin(2 * math.pi * k)) * min(1, k * 20, (1 - k) * 20)
    wav('ruzgar.wav', 4, wind)
    wav('kapi.wav', 0.6, lambda t, k: 0.35 * math.sin(2 * math.pi * (170 + 90 * math.sin(t * 9)) * t) * (1 - k) ** 2 + (0.5 * math.sin(2 * math.pi * 70 * t) * math.exp(-t * 30)))
    wav('adim.wav', 0.12, lambda t, k: 0.6 * math.sin(2 * math.pi * 90 * t) * math.exp(-t * 45) + r.uniform(-0.12, 0.12) * math.exp(-t * 60))


def main():
    os.makedirs(OUT, exist_ok=True)
    names, frames, tags = ('asagi', 'sol', 'sag', 'yukari'), [], []
    for side, name in enumerate(names):
        tags.append((f'bekle_{name}', len(frames), len(frames)))
        frames.append((400, hero(side, 0)))
    for side, name in enumerate(names):
        tags.append((f'yuru_{name}', len(frames), len(frames) + 3))
        frames += [(125, hero(side, step)) for step in (1, 2, 3, 4)]
    aseprite(f'{OUT}/kahraman.aseprite', frames, tags)
    person(0, 0, (122, 70, 92), (92, 50, 72), (176, 172, 184), (214, 210, 218), (0, 0, 0), True, True).save('nermin.png')
    portrait(False).save('nermin_normal.png')
    portrait(True).save('nermin_mutlu.png')
    things()
    sounds()


main()
