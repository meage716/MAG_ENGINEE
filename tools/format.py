# Motor kodu bicimi (27.1): clang-format'i calistirir ve yalniz bosluk degistigini token dizisiyle kanitlar.
#   python tools/format.py            bicimler (src/engine, src/platform, tools; uretilen ve ucuncu taraf dosyalar haric)
#   python tools/format.py --check    bicimlenmis mi diye bakar, dosya degistirmez (cikis kodu 1: bicimsiz dosya var)
#   python tools/format.py --long     200 karakterden uzun satirlari sayar
# Token denetimi: metin sabitleri, karakter sabitleri ve yorumlar oldugu gibi; geri kalan her sey ad/sayi ya da tek isaret.
# Bicim oncesi ve sonrasi diziler ayni degilse dosya eski haline doner ve hata verilir.
import glob, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PATTERNS = ["src/engine/core/*.c", "src/engine/core/*.h", "src/engine/language/*.[ch]", "src/engine/renderer/*.[ch]",
            "src/engine/mag_engine.h", "src/engine/mag_types.h", "src/platform/*.c", "tools/*.c"]
CANDIDATES = [r"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\Llvm\bin\clang-format.exe",
              r"C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Tools\Llvm\bin\clang-format.exe",
              r"C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\Llvm\bin\clang-format.exe",
              r"C:\Program Files\LLVM\bin\clang-format.exe", "clang-format"]
TOKEN = re.compile(rb'''
    //[^\n]*                      # satir yorumu
  | /\*.*?\*/                     # blok yorumu
  | "(?:\\.|[^"\\\n])*"           # metin sabiti
  | '(?:\\.|[^'\\\n])*'           # karakter sabiti
  | [A-Za-z_0-9]+                 # ad ya da sayi (nokta ayri isaret: a.b satir sonunda bolunebilir)
  | \#                            # on islemci
  | \\\r?\n                       # satir devami (bosluk sayilir)
  | \S                            # tek isaret
''', re.S | re.X)


def tokens(data):
    out = []
    for m in TOKEN.finditer(data):
        t = m.group(0)
        if t[:1] == b"\\" and t.strip(b"\\\r\n") == b"":
            continue
        if t[:2] in (b"//", b"/*"):
            t = b" ".join(t.split())  # yorumun icindeki girinti degisebilir
        out.append(t)
    return out


def files():
    out = []
    for p in PATTERNS:
        out += sorted(glob.glob(os.path.join(ROOT, p)))
    return out


def tool():
    for c in CANDIDATES:
        if c == "clang-format" or os.path.exists(c):
            return c
    return None


def main():
    if "--long" in sys.argv:
        total = 0
        for f in files():
            n = sum(1 for line in open(f, "rb") if len(line.rstrip(b"\r\n")) > 200)
            if n:
                print("%4d  %s" % (n, os.path.relpath(f, ROOT)))
            total += n
        print("toplam uzun satir: %d" % total)
        return 0
    exe = tool()
    if not exe:
        print("clang-format bulunamadi (Visual Studio'nun C++ Clang araclari gerekir)")
        return 2
    check = "--check" in sys.argv
    changed = 0
    for f in files():
        before = open(f, "rb").read()
        r = subprocess.run([exe, "--style=file", "--assume-filename=" + f], input=before, capture_output=True)
        if r.returncode != 0:
            print("HATA clang-format: %s\n%s" % (f, r.stderr.decode("utf-8", "replace")))
            return 2
        after = r.stdout
        if after == before:
            continue
        if tokens(before) != tokens(after):
            print("HATA token dizisi degisti, dosya birakildi: %s" % os.path.relpath(f, ROOT))
            return 2
        changed += 1
        if check:
            print("bicimsiz: %s" % os.path.relpath(f, ROOT))
        else:
            open(f, "wb").write(after)
    print("%d dosya %s, %d dosya denetlendi" % (changed, "bicimsiz" if check else "bicimlendi", len(files())))
    return 1 if check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
