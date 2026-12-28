# Asama 19.3: test icin OGG Vorbis ornekleri. Kodlayici: libsndfile (Audacity ile gelen sndfile.dll + vorbis DLL'leri).
#   tests/fixtures/step_wood.ogg   : kisa, mono 48000 Hz, tok (tahta)
#   tests/fixtures/step_stone.ogg  : kisa, mono 48000 Hz, tiz (tas)
#   tests/fixtures/music.ogg       : 3 sn, stereo 44100 Hz, iki ton (akis ve dongu testi)
# Calistir (depo kokunde): python tools/make_ogg_samples.py [sndfile.dll klasoru]. Dosyalar commit edilir.
import ctypes, math, os, struct, sys

folder = sys.argv[1] if len(sys.argv) > 1 else r'C:\Program Files\Audacity'
os.add_dll_directory(folder)
sf = ctypes.CDLL(os.path.join(folder, 'sndfile.dll'))

class SF_INFO(ctypes.Structure):
    _fields_ = [('frames', ctypes.c_int64), ('samplerate', ctypes.c_int), ('channels', ctypes.c_int),
                ('format', ctypes.c_int), ('sections', ctypes.c_int), ('seekable', ctypes.c_int)]

SFM_WRITE, SF_FORMAT_OGG, SF_FORMAT_VORBIS = 0x20, 0x200000, 0x0060
sf.sf_open.restype = ctypes.c_void_p
sf.sf_open.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.POINTER(SF_INFO)]
sf.sf_writef_short.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_short), ctypes.c_int64]
sf.sf_writef_short.restype = ctypes.c_int64
sf.sf_close.argtypes = [ctypes.c_void_p]
sf.sf_strerror.restype = ctypes.c_char_p
sf.sf_strerror.argtypes = [ctypes.c_void_p]

def write(path, rate, channels, samples):
    info = SF_INFO(0, rate, channels, SF_FORMAT_OGG | SF_FORMAT_VORBIS, 0, 0)
    handle = sf.sf_open(path.encode(), SFM_WRITE, ctypes.byref(info))
    if not handle:
        raise SystemExit('sf_open: ' + sf.sf_strerror(None).decode())
    frames = len(samples) // channels
    data = (ctypes.c_short * len(samples))(*samples)
    assert sf.sf_writef_short(handle, data, frames) == frames
    sf.sf_close(handle)

def step(hz, seconds=0.12, rate=48000):
    count = int(rate * seconds)
    out = []
    for i in range(count):
        envelope = min(1, i / 120) * (1 - i / count) ** 3
        noise = math.sin(i * 12.9898) * 43758.5453 % 1 - 0.5
        out.append(int((math.sin(2 * math.pi * hz * i / rate) * 0.7 + noise * 0.3) * envelope * 16000))
    return out

os.makedirs('tests/fixtures', exist_ok=True)
write('tests/fixtures/step_wood.ogg', 48000, 1, step(140))
write('tests/fixtures/step_stone.ogg', 48000, 1, step(900))
music = []
for i in range(44100 * 3):
    t = i / 44100
    music += [int(math.sin(2 * math.pi * 220 * t) * 9000), int(math.sin(2 * math.pi * 330 * t) * 9000)]
write('tests/fixtures/music.ogg', 44100, 2, music)
print('ok')
