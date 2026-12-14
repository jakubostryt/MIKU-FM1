/* SPDX-License-Identifier: GPL-3.0-only */
#include "firmware/nsx39/nsx39.h"
#include "firmware/song/mora.h"

/* The manual's character table (page 16), by code. Sounds the voice engine has no exact class for are approximated by
 * the plain mora they start from (kya -> ka, nyo -> no, ...), flagged `approx`. The five moraic-n entries (0x7B..0x7F)
 * differ only in how the nasal is articulated; the voice has one hum for them all. */
#define NSX_X(r, c, v, a) { r, MC_##c, MV_##v, a }
static const NsxChar nsx_tab[NSX_NCHAR] = {
    /* 00 */ NSX_X("a", NONE, A, 0), NSX_X("i", NONE, I, 0), NSX_X("u", NONE, U, 0), NSX_X("e", NONE, E, 0), NSX_X("o", NONE, O, 0),
    /* 05 */ NSX_X("ka", K, A, 0), NSX_X("ki", K, I, 0), NSX_X("ku", K, U, 0), NSX_X("ke", K, E, 0), NSX_X("ko", K, O, 0),
    /* 0A */ NSX_X("ga", G, A, 0), NSX_X("gi", G, I, 0), NSX_X("gu", G, U, 0), NSX_X("ge", G, E, 0), NSX_X("go", G, O, 0),
    /* 0F */ NSX_X("kya", K, A, 1), NSX_X("kyu", K, U, 1), NSX_X("kyo", K, O, 1), NSX_X("gya", G, A, 1), NSX_X("gyu", G, U, 1), NSX_X("gyo", G, O, 1),
    /* 15 */ NSX_X("sa", S, A, 0), NSX_X("si", S, I, 0), NSX_X("su", S, U, 0), NSX_X("se", S, E, 0), NSX_X("so", S, O, 0),
    /* 1A */ NSX_X("za", Z, A, 0), NSX_X("zi", Z, I, 0), NSX_X("zu", Z, U, 0), NSX_X("ze", Z, E, 0), NSX_X("zo", Z, O, 0),
    /* 1F */ NSX_X("sha", SH, A, 0), NSX_X("shi", SH, I, 0), NSX_X("shu", SH, U, 0), NSX_X("she", SH, E, 0), NSX_X("sho", SH, O, 0),
    /* 24 */ NSX_X("ja", J, A, 0), NSX_X("ji", J, I, 0), NSX_X("jyu", J, U, 1), NSX_X("je", J, E, 0), NSX_X("jyo", J, O, 1),
    /* 29 */ NSX_X("ta", T, A, 0), NSX_X("ti", T, I, 0), NSX_X("tu", T, U, 0), NSX_X("te", T, E, 0), NSX_X("to", T, O, 0),
    /* 2E */ NSX_X("da", D, A, 0), NSX_X("di", D, I, 0), NSX_X("du", D, U, 0), NSX_X("de", D, E, 0), NSX_X("do", D, O, 0),
    /* 33 */ NSX_X("tyu", CH, U, 1), NSX_X("dyu", J, U, 1),
    /* 35 */ NSX_X("cha", CH, A, 0), NSX_X("chi", CH, I, 0), NSX_X("chu", CH, U, 0), NSX_X("che", CH, E, 0), NSX_X("cho", CH, O, 0),
    /* 3A */ NSX_X("tsa", TS, A, 0), NSX_X("tsi", TS, I, 0), NSX_X("tsu", TS, U, 0), NSX_X("tse", TS, E, 0), NSX_X("tso", TS, O, 0),
    /* 3F */ NSX_X("na", N, A, 0), NSX_X("ni", N, I, 0), NSX_X("nu", N, U, 0), NSX_X("ne", N, E, 0), NSX_X("no", N, O, 0),
    /* 44 */ NSX_X("nya", N, A, 1), NSX_X("nyu", N, U, 1), NSX_X("nyo", N, O, 1),
    /* 47 */ NSX_X("ha", H, A, 0), NSX_X("hi", H, I, 0), NSX_X("fu", F, U, 0), NSX_X("he", H, E, 0), NSX_X("ho", H, O, 0),
    /* 4C */ NSX_X("ba", B, A, 0), NSX_X("bi", B, I, 0), NSX_X("bu", B, U, 0), NSX_X("be", B, E, 0), NSX_X("bo", B, O, 0),
    /* 51 */ NSX_X("pa", P, A, 0), NSX_X("pi", P, I, 0), NSX_X("pu", P, U, 0), NSX_X("pe", P, E, 0), NSX_X("po", P, O, 0),
    /* 56 */ NSX_X("hya", H, A, 1), NSX_X("hyu", H, U, 1), NSX_X("hyo", H, O, 1),
    /* 59 */ NSX_X("bya", B, A, 1), NSX_X("byu", B, U, 1), NSX_X("byo", B, O, 1),
    /* 5C */ NSX_X("pya", P, A, 1), NSX_X("pyu", P, U, 1), NSX_X("pyo", P, O, 1),
    /* 5F */ NSX_X("fa", F, A, 0), NSX_X("fi", F, I, 0), NSX_X("fyu", F, U, 1), NSX_X("fe", F, E, 0), NSX_X("fo", F, O, 0),
    /* 64 */ NSX_X("ma", M, A, 0), NSX_X("mi", M, I, 0), NSX_X("mu", M, U, 0), NSX_X("me", M, E, 0), NSX_X("mo", M, O, 0),
    /* 69 */ NSX_X("mya", M, A, 1), NSX_X("myu", M, U, 1), NSX_X("myo", M, O, 1),
    /* 6C */ NSX_X("ya", Y, A, 0), NSX_X("yu", Y, U, 0), NSX_X("yo", Y, O, 0),
    /* 6F */ NSX_X("ra", R, A, 0), NSX_X("ri", R, I, 0), NSX_X("ru", R, U, 0), NSX_X("re", R, E, 0), NSX_X("ro", R, O, 0),
    /* 74 */ NSX_X("rya", R, A, 1), NSX_X("ryu", R, U, 1), NSX_X("ryo", R, O, 1),
    /* 77 */ NSX_X("wa", W, A, 0), NSX_X("wi", W, I, 0), NSX_X("we", W, E, 0), NSX_X("wo", W, O, 0),
    /* 7B */ NSX_X("n", NN, N, 0), NSX_X("n", NN, N, 0), NSX_X("n", NN, N, 0), NSX_X("n", NN, N, 0), NSX_X("n", NN, N, 0),
};
#undef NSX_X

const NsxChar *nsx_char(uint8_t code) { return &nsx_tab[code & 0x7Fu]; }

static int nsx_lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

/* Length of the entry's name if `s` starts with it, else 0. */
static uint32_t nsx_prefix_len(const char *name, const char *s) {
    uint32_t k = 0;
    while (name[k]) { if (nsx_lower((unsigned char)s[k]) != name[k]) return 0; k++; }
    return k;
}

int nsx_find(const char *romaji) {
    for (int i = 0; i < NSX_NCHAR; i++) {
        uint32_t k = nsx_prefix_len(nsx_tab[i].name, romaji);
        if (k && !romaji[k]) return i;
    }
    return -1;
}

int nsx_parse(const char *s, uint8_t *out, uint32_t max) {
    uint32_t n = 0;
    while (*s) {
        if (*s == ' ' || *s == '-' || *s == '\t' || *s == '\n' || *s == '\r') { s++; continue; }
        int best = -1; uint32_t blen = 0;
        for (int i = 0; i < NSX_NCHAR; i++) {                 /* longest match wins; among equals the lowest code */
            uint32_t k = nsx_prefix_len(nsx_tab[i].name, s);
            if (k > blen) { blen = k; best = i; }
        }
        if (best < 0 || n >= max) return -1;
        out[n++] = (uint8_t)best; s += blen;
    }
    return (int)n;
}

/* The preset lyrics of the manual (page 6: songs in the public domain), in the manual's own romanisation. They are the
 * factory content of slots 1..5, which the A/I/U/E/O buttons (alone, or with SHIFT, or with VIBRATO) select on the NSX-39. */
static const char *const nsx_preset[5] = {
    "Konnichiwa Arigatou",
    "Choocho choocho nanohanitomare nanohaniaitara sakuranitomare sakuranohanano hanakarahanahe tomareyoasobe asobeyotomare",
    "Sakurasakura yayoinosoraawa miwatasukagiiri kasumikakumooka nioizoizuuru izayaizaya miniyuukan",
    "Hotarunohikaarimadonoyuuki fumiyomutsukiihikasanetsuutsu itsushikatoshiimosugiinotowo aketezokesaawawakareyuuku",
    "Irohanihoheto chirinuruwo wakayotareso tsunenaramu uenookuyama kefukoete asakiyumemishi ehimosesu n",
};

#define NSX_CODE_N 0x7B          /* the moraic n: what an empty or exhausted lyric sings (the manual: "n" just after power on) */
#define NSX_CODE_VOWEL(v) ((uint8_t)(v))   /* codes 0..4 are a i u e o */

void nsx_init(Nsx *n) {
    uint8_t *b = (uint8_t *)n;
    for (uint32_t i = 0; i < sizeof *n; i++) b[i] = 0;
    n->mode = NSX_DOREMI;
    for (int i = 0; i < 5; i++) {
        int c = nsx_parse(nsx_preset[i], n->slot[i + 1], NSX_SLOTLEN);
        n->len[i + 1] = (uint8_t)(c < 0 ? 0 : c);
    }
    n->cur = 1;
}

void nsx_rewind(Nsx *n) { n->pos = 0; }

void nsx_select(Nsx *n, uint8_t index) {
    if (index == 0) { n->mode = NSX_DOREMI; return; }
    if (index <= 5) { n->mode = NSX_VOWEL; n->vowel = (uint8_t)(index - 1); return; }
    if (index >= NSX_NSELECT) index = NSX_NSELECT - 1;
    /* ASSUMPTION (manual p.9: "the button used to select the lyrics must be pressed again" to return to the beginning):
     * selecting a text slot always starts it from its first character. */
    n->mode = NSX_TEXT; n->cur = (uint8_t)(index - 5); n->pos = 0;
}

uint8_t nsx_selected_index(const Nsx *n) {
    if (n->mode == NSX_DOREMI) return 0;
    if (n->mode == NSX_VOWEL) return (uint8_t)(1 + n->vowel);
    return n->cur ? (uint8_t)(5 + n->cur) : 0xFF;     /* 0xFF: slot 0, the RAM slot of the MIDI guide, has no knob position */
}

/* F0 43 79 09 11 0A <slot> <char>.. F7. Only the lyric input message (0A) is implemented; the others of the guide (status
 * requests, command slots) answer NSX_E_UNSUPPORTED so the caller can ignore or log them. */
int nsx_sysex(Nsx *n, const uint8_t *m, uint32_t len) {
    static const uint8_t head[5] = { 0xF0, 0x43, 0x79, 0x09, 0x11 };
    if (len < 7 || m[len - 1] != 0xF7) return NSX_E_FORMAT;
    for (int i = 0; i < 5; i++) if (m[i] != head[i]) return NSX_E_FORMAT;
    if (m[5] != 0x0A) return NSX_E_UNSUPPORTED;
    if (len < 8) return NSX_E_FORMAT;                        /* no slot byte */
    if (m[6] >= NSX_NSLOT) return NSX_E_SLOT;
    uint32_t cnt = len - 8;
    if (cnt > NSX_SLOTLEN) return NSX_E_LEN;
    for (uint32_t i = 0; i < cnt; i++) if (m[7 + i] > 0x7F) return NSX_E_DATA;
    uint8_t s = m[6];
    for (uint32_t i = 0; i < cnt; i++) n->slot[s][i] = m[7 + i];
    n->len[s] = (uint8_t)cnt;
    /* ASSUMPTION: new text in the slot being read starts from its beginning; and slot 0, the real-time slot a sequencer writes
     * just before a note, is then the slot that is read (it cannot be chosen with a button on the NSX-39). */
    if (s == 0 || (n->mode == NSX_TEXT && n->cur == s)) { n->mode = NSX_TEXT; n->cur = s; n->pos = 0; }
    return NSX_OK;
}

int nsx_sysex_frame(Nsx *n, const uint8_t *body, uint32_t len) {
    uint8_t m[NSX_SLOTLEN + 16];
    if (len + 2u > sizeof m) return NSX_E_LEN;
    m[0] = 0xF0;
    for (uint32_t i = 0; i < len; i++) m[1 + i] = body[i];
    m[len + 1u] = 0xF7;
    return nsx_sysex(n, m, len + 2u);
}

/* The mora table (firmware/song/mora.h) holds every consonant class + vowel pair of the character table (palatalised sounds
 * through their plain pair), so the first mora with the same class and vowel is the sound; the first, because the sung
 * result of equal pairs is the same. */
uint32_t nsx_mora(const NsxNote *r) {
    for (uint32_t i = 1; i < MORA_N; i++)
        if (mora_cons(i) == r->cons && mora_vowel(i) == r->vowel) return i;
    return 0;
}

/* do re mi fa so ra shi by pitch class (the guide: do, re, mi, fa, so, ra, shi). ASSUMPTION: a sharp sings the syllable of the
 * natural below it (the manual does not say what the sharp keys of the ribbon sing). */
static const uint8_t nsx_doremi[12] = { 0x32, 0x32, 0x72, 0x72, 0x65, 0x5F, 0x5F, 0x19, 0x19, 0x6F, 0x6F, 0x20 };

NsxNote nsx_note_on(Nsx *n, uint8_t midi_note) {
    uint8_t code;
    if (n->mode == NSX_DOREMI) code = nsx_doremi[midi_note % 12u];
    else if (n->mode == NSX_VOWEL) code = NSX_CODE_VOWEL(n->vowel);
    else if (!n->len[n->cur]) code = NSX_CODE_N;
    else {
        /* ASSUMPTION: past the last character the last one keeps being sung until the slot is selected or rewritten again. */
        uint8_t at = n->pos < n->len[n->cur] ? n->pos : (uint8_t)(n->len[n->cur] - 1u);
        code = n->slot[n->cur][at];
        if (n->pos < n->len[n->cur]) n->pos++;
    }
    const NsxChar *c = &nsx_tab[code & 0x7Fu];
    NsxNote r = { (uint8_t)(code & 0x7Fu), c->cons, c->vowel, midi_note, c->approx };
    return r;
}
