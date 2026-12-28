// Bounded Unicode scalar decoder. Invalid input consumes one byte, never overreads.
static u32 MagUTF8(const char* text, size_t size, size_t* used) {
    *used = 0;
    if (!size || !text[0]) return 0;
    const u8* p = (const u8*)text;
    *used = 1;
    if (p[0] < 128) return p[0];
    int n = p[0] >= 0xC2 && p[0] <= 0xDF ? 2 : p[0] >= 0xE0 && p[0] <= 0xEF ? 3 : p[0] >= 0xF0 && p[0] <= 0xF4 ? 4 : 0;
    if (!n || (size_t)n > size) return 0xFFFD;
    u32 c = p[0] & (n == 2 ? 31u : n == 3 ? 15u : 7u);
    for (int i = 1; i < n; ++i) {
        if (!p[i] || (p[i] & 0xC0) != 0x80) return 0xFFFD;
        c = (c << 6) | (p[i] & 63u);
    }
    if ((n == 2 && c < 128) || (n == 3 && c < 2048) || (n == 4 && c < 65536) || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF))
        return 0xFFFD;
    *used = (size_t)n;
    return c;
}
static void MagUTF8Copy(char* out, size_t capacity, const char* in) {
    size_t at = 0;
    if (!capacity) return;
    if (in)
        while (in[at] && at < 256) {
            size_t n;
            (void)MagUTF8(in + at, 256 - at, &n);
            if (!n || at + n >= capacity) break;
            memcpy(out + at, in + at, n);
            at += n;
        }
    out[at] = 0;
}
// Boy siniri olmayan kesme: sigmazsa harf ortasindan bolmeden kirpar (ceviri ve dosya metinleri her uzunlukta olabilir).
static void MagTextCut(char* out, size_t capacity, const char* in) {
    if (!capacity) return;
    size_t n = in ? strlen(in) : 0;
    if (n >= capacity)
        for (n = capacity - 1; n && ((unsigned char)in[n] & 0xC0) == 0x80;) --n;
    if (n) memcpy(out, in, n);
    out[n] = 0;
}
int TextLength(const char* text) {
    int count = 0;
    if (!text) return 0;
    size_t at = 0, n;
    while (at < 256 && text[at]) {
        MagUTF8(text + at, 256 - at, &n);
        if (!n) break;
        at += n;
        ++count;
    }
    return count;
}
// TextWidth: fonts.c (varsayilan fontla olcer).
