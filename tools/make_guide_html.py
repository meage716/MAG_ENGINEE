# Kullanici belgelerinin tarayicida acilan hali: docs/kullanici/KILAVUZ.md ve README.md -> .html (cift tikla acilir;
# editorde ⋯ -> Kullanim kilavuzu). Belge degisince: python tools/make_guide_html.py. tests/guide_doc_tests.c eskiyeni yakalar.
import html, os, re

FOLDER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "docs", "kullanici")
PAGES = {"KILAVUZ.md": "MAG Engine kullanım kılavuzu", "README.md": "MAG Engine: bütün özellikler"}
STYLE = """
:root{--bg:#fbfaf7;--ink:#24211c;--dim:#6d675c;--line:#e2ddd2;--soft:#f1ede4;--accent:#8a6420;color-scheme:light dark}
@media(prefers-color-scheme:dark){:root{--bg:#191817;--ink:#e6e2da;--dim:#a19b8f;--line:#35322d;--soft:#24221f;--accent:#d8ad62}}
*{box-sizing:border-box}html{scroll-behavior:smooth;scroll-padding-top:1rem}
body{margin:0;background:var(--bg);color:var(--ink);font:17px/1.65 "Segoe UI",system-ui,sans-serif;display:grid;grid-template-columns:290px minmax(0,1fr)}
nav{position:sticky;top:0;height:100vh;overflow:auto;padding:1.5rem 1.25rem;border-right:1px solid var(--line);font-size:14.5px;line-height:1.4}
nav a{display:block;padding:.28rem 0;color:var(--dim);text-decoration:none}nav a:hover{color:var(--accent)}
nav a.h3{padding-left:1rem;font-size:13.5px}nav b{display:block;margin-bottom:.75rem;font-size:15px}
nav .other{margin-top:1.25rem;padding-top:1rem;border-top:1px solid var(--line)}
main{max-width:860px;padding:2.5rem 2.5rem 6rem}
h1{font-size:2.1rem;line-height:1.2;margin:0 0 1rem}h2{font-size:1.55rem;margin:3rem 0 1rem;padding-top:1.5rem;border-top:1px solid var(--line)}
h3{font-size:1.2rem;margin:2.2rem 0 .6rem}p{margin:.8rem 0}a{color:var(--accent)}
img{display:block;max-width:100%;height:auto;border:1px solid var(--line);border-radius:6px;margin:1.2rem 0}
code{font:.88em Consolas,monospace;background:var(--soft);padding:.1em .35em;border-radius:4px}
pre{background:var(--soft);padding:1rem;border-radius:6px;overflow:auto;line-height:1.5}pre code{background:none;padding:0}
table{border-collapse:collapse;width:100%;margin:1rem 0;font-size:.95em}th,td{text-align:left;vertical-align:top;padding:.5rem .75rem;border-bottom:1px solid var(--line)}th{color:var(--dim);font-weight:600}
blockquote{margin:1rem 0;padding:.1rem 1rem;background:var(--soft);border-radius:6px}li{margin:.3rem 0}li input{margin-right:.5rem}li:has(>input){list-style:none;margin-left:-1.4rem}hr{display:none}
@media(max-width:900px){body{display:block}nav{position:static;height:auto;border:0;border-bottom:1px solid var(--line)}main{padding:1.5rem 1.1rem 4rem}table{display:block;overflow-x:auto}}
@media print{nav{display:none}body{display:block}main{max-width:none}}
"""


def slug(text):
    text = text.replace("İ", "i").lower()
    return "".join("-" if c == " " else c for c in text if c.isalnum() or c in " -_")


def link(target):
    target = target.replace("../reference/functions.md", "../reference/index.html")
    return re.sub(r"^(KILAVUZ|README)\.md", r"\1.html", target)


def inline(text):
    keep = []

    def code(m):
        keep.append("<code>%s</code>" % html.escape(m.group(2).strip(), quote=False))
        return "\0%d\0" % (len(keep) - 1)

    text = re.sub(r"(`+)(.+?)\1", code, text)
    text = html.escape(text, quote=False)
    text = re.sub(r"!\[([^\]]*)\]\(([^)]+)\)", lambda m: '<img src="%s" alt="%s" loading="lazy">' % (m.group(2), m.group(1)), text)
    text = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", lambda m: '<a href="%s">%s</a>' % (html.escape(link(m.group(2))), m.group(1)), text)
    text = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"(?<![\w*])\*([^*\s][^*]*?)\*(?![\w*])", r"<em>\1</em>", text)
    return re.sub("\0(\\d+)\0", lambda m: keep[int(m.group(1))], text)


def cells(row):
    row = re.sub(r"`[^`]*`", lambda m: m.group(0).replace("\\|", "\1").replace("|", "\1"), row.strip().strip("|"))
    return [c.strip().replace("\1", "|") for c in row.replace("\\|", "\1").split("|")]


ITEM = re.compile(r"^(\s*)([-*]|\d+\.)\s+(.*)$")


def blocks(lines):
    out, i = [], 0
    while i < len(lines):
        s = lines[i]
        if not s.strip():
            i += 1
        elif s.strip().startswith("```"):
            pad, body = len(s) - len(s.lstrip()), []
            i += 1
            while i < len(lines) and not lines[i].strip().startswith("```"):
                body.append(lines[i][pad:] if not lines[i][:pad].strip() else lines[i])
                i += 1
            i += 1
            out.append("<pre><code>%s</code></pre>" % html.escape("\n".join(body), quote=False))
        elif re.match(r"^#{1,6} ", s):
            level, text = len(s) - len(s.lstrip("#")), s.lstrip("#").strip()
            out.append('<h%d id="%s">%s</h%d>' % (level, slug(text), inline(text), level))
            i += 1
        elif re.match(r"^---+\s*$", s):
            i += 1
        elif s.startswith(">"):
            body = []
            while i < len(lines) and lines[i].startswith(">"):
                body.append(lines[i][1:].removeprefix(" "))
                i += 1
            out.append("<blockquote>%s</blockquote>" % "\n".join(blocks(body)))
        elif s.lstrip().startswith("|") and i + 1 < len(lines) and re.match(r"^\s*\|[\s:|-]+\|\s*$", lines[i + 1]):
            head = "".join("<th>%s</th>" % inline(c) for c in cells(s))
            i += 2
            rows = []
            while i < len(lines) and lines[i].lstrip().startswith("|"):
                rows.append("<tr>%s</tr>" % "".join("<td>%s</td>" % inline(c) for c in cells(lines[i])))
                i += 1
            out.append("<table><thead><tr>%s</tr></thead><tbody>%s</tbody></table>" % (head, "\n".join(rows)))
        elif ITEM.match(s):
            pad, mark, _ = ITEM.match(s).groups()
            pad, ordered, items = len(pad), mark[0].isdigit(), []
            while i < len(lines):
                m = ITEM.match(lines[i])
                if not m or len(m.group(1)) != pad or m.group(2)[0].isdigit() != ordered:
                    break
                body, inner = [m.group(3)], len(m.group(1)) + len(m.group(2)) + 1
                i += 1
                while i < len(lines):  # maddenin girintili devami
                    n = lines[i]
                    if n.strip() and len(n) - len(n.lstrip()) <= pad:
                        break
                    if not n.strip() and (i + 1 >= len(lines) or not lines[i + 1].strip() or len(lines[i + 1]) - len(lines[i + 1].lstrip()) <= pad):
                        break
                    body.append(n[min(inner, len(n) - len(n.lstrip())):])
                    i += 1
                box = ""
                if re.match(r"^\[[ x]\] ", body[0]):
                    box, body[0] = '<input type="checkbox">', body[0][4:]
                first = inline(body[0])
                items.append("<li>%s%s%s</li>" % (box, first, "\n".join(blocks(body[1:]))))
                j = i
                while j < len(lines) and not lines[j].strip():
                    j += 1
                n = ITEM.match(lines[j]) if j < len(lines) else None
                if n and len(n.group(1)) == pad and n.group(2)[0].isdigit() == ordered:
                    i = j
            tag = "ol" if ordered else "ul"
            out.append("<%s>%s</%s>" % (tag, "\n".join(items), tag))
        else:
            body = []
            while i < len(lines) and lines[i].strip() and not re.match(r"^(#{1,6} |```|>|\s*\||---+\s*$)", lines[i]) and not (body and ITEM.match(lines[i])):
                body.append(lines[i].strip())
                i += 1
            if not body:  # tablo degilmis
                body.append(lines[i].strip())
                i += 1
            text = inline("\n".join(body))
            out.append(text if text.startswith("<img") and text.count("<") == 1 else "<p>%s</p>" % text)
    return out


for name, title in PAGES.items():
    raw = open(os.path.join(FOLDER, name), "rb").read().replace(b"\r", b"")
    mark = 2166136261  # kaynagin ozeti (FNV-1a): test belgenin yeniden uretildigini buradan bilir
    for b in raw:
        mark = ((mark ^ b) * 16777619) & 0xFFFFFFFF
    lines = raw.decode("utf8").split("\n")
    code, menu, body = False, [], []
    for s in lines:
        code ^= s.strip().startswith("```")
        m = None if code else re.match(r"^(##|###) (.*)$", s)
        if m and (m.group(1) == "##" or name == "KILAVUZ.md"):
            menu.append('<a class="h%d" href="#%s">%s</a>' % (len(m.group(1)), slug(m.group(2)), inline(m.group(2))))
    # Dosyadaki "Icindekiler" listesi yandaki menude zaten var.
    start = next((i for i, s in enumerate(lines) if s.strip() == "İçindekiler:"), -1)
    if start >= 0:
        end = start + 1
        while not lines[end].strip() or re.match(r"^\d+\.", lines[end]):
            end += 1
        del lines[start:end]
    other = [k for k in PAGES if k != name][0]
    menu.append('<div class="other"><a href="%s">%s</a><a href="../reference/index.html">Fonksiyon listesi</a></div>' % (link(other), PAGES[other]))
    page = ('<!doctype html>\n<!-- kaynak %s %08X; tools/make_guide_html.py uretir, elle degistirme -->\n<html lang="tr"><head><meta charset="utf-8">'
            '<meta name="viewport" content="width=device-width,initial-scale=1"><title>%s</title><style>%s</style></head>\n<body><nav><b>%s</b>%s</nav>\n<main>%s</main></body></html>\n'
            % (name, mark, title, STYLE, title, "\n".join(menu), "\n".join(blocks(lines))))
    with open(os.path.join(FOLDER, link(name)), "w", encoding="utf8", newline="\n") as f:
        f.write(page)
    print(link(name), len(page))
