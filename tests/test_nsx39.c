/* SPDX-License-Identifier: GPL-3.0-only */
/* NSX-39 layer: character table, romaji parsing, preset lyrics, lyric SysEx, the three ways a note picks its sound. */
#include "firmware/nsx39/nsx39.h"
#include "firmware/song/mora.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static const uint8_t HEAD[] = { 0xF0, 0x43, 0x79, 0x09, 0x11, 0x0A };
static uint32_t lyric_msg(uint8_t *m, uint8_t slot, const uint8_t *chars, uint32_t n) {
    memcpy(m, HEAD, 6); m[6] = slot;
    for (uint32_t i = 0; i < n; i++) m[7 + i] = chars[i];
    m[7 + n] = 0xF7; return 8 + n;
}

static void table(void) {
    /* spot checks against the manual's table (code: sound) */
    static const struct { uint8_t code; const char *name; } t[] = {
        {0x00,"a"},{0x04,"o"},{0x09,"ko"},{0x0A,"ga"},{0x0F,"kya"},{0x16,"si"},{0x1F,"sha"},{0x20,"shi"},{0x2A,"ti"},
        {0x2D,"to"},{0x32,"do"},{0x36,"chi"},{0x3A,"tsa"},{0x3F,"na"},{0x49,"fu"},{0x5F,"fa"},{0x61,"fyu"},{0x6F,"ra"},
        {0x70,"ri"},{0x77,"wa"},{0x7A,"wo"},{0x7B,"n"},{0x7F,"n"} };
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) CHECK(!strcmp(nsx_char(t[i].code)->name, t[i].name));
    int approx = 0, plain_n = 0;
    for (int c = 0; c < NSX_NCHAR; c++) {
        const NsxChar *x = nsx_char((uint8_t)c);
        CHECK(x->name && x->name[0]);
        CHECK(x->cons <= MC_NN && x->vowel <= MV_N);
        CHECK((x->cons == MC_NN) == (x->vowel == MV_N));          /* only the moraic n is a hum without a vowel */
        approx += x->approx; plain_n += !strcmp(x->name, "n");
    }
    CHECK(approx == 29);                                         /* the palatalised sounds the engine only approximates */
    CHECK(plain_n == 5);
    CHECK(nsx_char(0xFF) == nsx_char(0x7F));                     /* the code is masked to 7 bits */
    CHECK(nsx_find("ko") == 0x09 && nsx_find("n") == 0x7B && nsx_find("chi") == 0x36 && nsx_find("la") == -1);
    /* every sound the engine's own mora table has is the same consonant class and vowel here */
    for (uint32_t i = 1; i < MORA_N; i++) {
        int c = nsx_find(mora_str(i));
        CHECK(c >= 0);
        if (c >= 0 && strcmp(mora_str(i), "rya")) {
            CHECK(nsx_char((uint8_t)c)->cons == mora_cons(i));
            CHECK(nsx_char((uint8_t)c)->vowel == mora_vowel(i));
        }
    }
}

static void parse(void) {
    uint8_t o[64];
    int n = nsx_parse("Konnichiwa Arigatou", o, sizeof o);
    static const uint8_t want[] = { 0x09, 0x7B, 0x40, 0x36, 0x77, 0x00, 0x70, 0x0A, 0x2D, 0x02 };
    CHECK(n == 10 && !memcmp(o, want, 10));
    CHECK(nsx_parse("ko-n ni", o, sizeof o) == 3);               /* spaces and hyphens are ignored */
    CHECK(nsx_parse("KONNICHIWA", o, sizeof o) == 5);            /* case-insensitive */
    CHECK(nsx_parse("tsu", o, sizeof o) == 1 && o[0] == 0x3C);    /* longest match: tsu, not t..su */
    CHECK(nsx_parse("la", o, sizeof o) == -1);                   /* no such sound */
    CHECK(nsx_parse("konnichiwa", o, 3) == -1);                  /* too long for the buffer */
    CHECK(nsx_parse("", o, sizeof o) == 0);
}

static void presets(void) {
    Nsx n; nsx_init(&n);
    CHECK(n.mode == NSX_DOREMI);
    for (int s = 1; s <= 5; s++) CHECK(n.len[s] > 0 && n.len[s] <= NSX_SLOTLEN);
    CHECK(n.len[0] == 0 && n.len[6] == 0);
    CHECK(n.len[1] == 10 && n.slot[1][0] == 0x09);
    printf("preset lengths: %u %u %u %u %u\n", n.len[1], n.len[2], n.len[3], n.len[4], n.len[5]);
}

static void text_mode(void) {
    Nsx n; nsx_init(&n);
    nsx_select(&n, 6);                                           /* text slot 1 = "Konnichiwa Arigatou" */
    CHECK(n.mode == NSX_TEXT && nsx_selected_index(&n) == 6);
    static const uint8_t want[] = { 0x09, 0x7B, 0x40, 0x36, 0x77, 0x00, 0x70, 0x0A, 0x2D, 0x02 };
    static const uint8_t pitch[] = { 72, 72, 72, 72, 72, 67, 69, 67, 64, 60 };   /* the pitch never chooses the sound here */
    for (int i = 0; i < 10; i++) {
        NsxNote r = nsx_note_on(&n, pitch[i]);
        CHECK(r.code == want[i] && r.note == pitch[i]);
    }
    CHECK(n.pos == 10);
    CHECK(nsx_note_on(&n, 60).code == 0x02);                     /* past the end: the last character again */
    CHECK(n.pos == 10);
    nsx_select(&n, 6);                                           /* the same slot selected again: back to the start */
    CHECK(n.pos == 0 && nsx_note_on(&n, 60).code == 0x09);
    nsx_rewind(&n); CHECK(n.pos == 0);
    NsxNote ch = nsx_note_on(&n, 60); (void)ch;                  /* ko */
    ch = nsx_note_on(&n, 60);                                    /* n */
    CHECK(ch.cons == MC_NN && ch.vowel == MV_N);
    ch = nsx_note_on(&n, 60);                                    /* ni */
    CHECK(ch.cons == MC_N && ch.vowel == MV_I && !ch.approx);
    ch = nsx_note_on(&n, 60);                                    /* chi */
    CHECK(ch.cons == MC_CH && ch.vowel == MV_I);
    nsx_select(&n, 20);                                          /* slot 15 is empty: the hum "n" */
    CHECK(nsx_selected_index(&n) == 20 && nsx_note_on(&n, 60).code == 0x7B);
    nsx_select(&n, 200);                                         /* out of range clamps to the last position */
    CHECK(nsx_selected_index(&n) == NSX_NSELECT - 1);
}

static void doremi_mode(void) {
    Nsx n; nsx_init(&n);
    static const char *const want[12] = { "do","do","re","re","mi","fa","fa","so","so","ra","ra","shi" };
    for (int pc = 0; pc < 12; pc++)
        for (int oct = 2; oct <= 8; oct++) {
            NsxNote r = nsx_note_on(&n, (uint8_t)(12 * oct + pc));
            CHECK(!strcmp(nsx_char(r.code)->name, want[pc]));
            CHECK(r.note == 12 * oct + pc);
        }
    CHECK(nsx_selected_index(&n) == 0);
}

static void vowel_mode(void) {
    Nsx n; nsx_init(&n);
    static const char *const v[5] = { "a", "i", "u", "e", "o" };
    for (uint8_t k = 1; k <= 5; k++) {
        nsx_select(&n, k);
        CHECK(n.mode == NSX_VOWEL && nsx_selected_index(&n) == k);
        for (uint8_t note = 48; note < 90; note += 7) CHECK(!strcmp(nsx_char(nsx_note_on(&n, note).code)->name, v[k - 1]));
    }
}

static void sysex(void) {
    Nsx n; nsx_init(&n);
    uint8_t m[8 + NSX_SLOTLEN + 4], ch[NSX_SLOTLEN + 1];
    static const uint8_t aia[] = { 0x00, 0x01, 0x00 };           /* a i a */
    CHECK(nsx_sysex(&n, m, lyric_msg(m, 3, aia, 3)) == NSX_OK);
    CHECK(n.len[3] == 3 && n.slot[3][1] == 0x01);                /* slot 3 rewritten, the knob mode untouched */
    CHECK(n.mode == NSX_DOREMI);
    nsx_select(&n, 8);                                           /* text slot 3 */
    CHECK(nsx_note_on(&n, 60).code == 0x00 && nsx_note_on(&n, 60).code == 0x01 && nsx_note_on(&n, 60).code == 0x00);
    /* slot 0 (RAM, real time): writing it selects it and starts it */
    nsx_select(&n, 1);
    static const uint8_t ko[] = { 0x09 };
    CHECK(nsx_sysex(&n, m, lyric_msg(m, 0, ko, 1)) == NSX_OK);
    CHECK(n.mode == NSX_TEXT && n.cur == 0 && n.pos == 0 && nsx_selected_index(&n) == 0xFF);
    CHECK(nsx_note_on(&n, 60).code == 0x09);
    /* a full slot, and one too long */
    for (int i = 0; i < NSX_SLOTLEN; i++) ch[i] = (uint8_t)(i & 0x7F);
    CHECK(nsx_sysex(&n, m, lyric_msg(m, 15, ch, NSX_SLOTLEN)) == NSX_OK && n.len[15] == NSX_SLOTLEN);
    CHECK(nsx_sysex(&n, m, lyric_msg(m, 15, ch, NSX_SLOTLEN + 0)) == NSX_OK);
    { uint8_t big[8 + NSX_SLOTLEN + 1]; memcpy(big, HEAD, 6); big[6] = 15;
      for (int i = 0; i < NSX_SLOTLEN + 1; i++) big[7 + i] = 0;
      big[7 + NSX_SLOTLEN + 1] = 0xF7;
      CHECK(nsx_sysex(&n, big, 8 + NSX_SLOTLEN + 1) == NSX_E_LEN); }
    /* malformed messages change nothing */
    uint8_t before[sizeof n]; memcpy(before, &n, sizeof n);
    uint32_t len = lyric_msg(m, 2, aia, 3);
    uint8_t bad[16];
    memcpy(bad, m, len); bad[6] = 16;                    CHECK(nsx_sysex(&n, bad, len) == NSX_E_SLOT);
    memcpy(bad, m, len); bad[len - 1] = 0x00;            CHECK(nsx_sysex(&n, bad, len) == NSX_E_FORMAT);
    memcpy(bad, m, len); bad[2] = 0x7A;                  CHECK(nsx_sysex(&n, bad, len) == NSX_E_FORMAT);
    memcpy(bad, m, len); bad[8] = 0x80;                  CHECK(nsx_sysex(&n, bad, len) == NSX_E_DATA);
    memcpy(bad, m, len); bad[5] = 0x01; bad[6] = 0xF7;   CHECK(nsx_sysex(&n, bad, 7) == NSX_E_UNSUPPORTED);  /* version request */
    CHECK(nsx_sysex(&n, m, 3) == NSX_E_FORMAT);
    CHECK(!memcmp(before, &n, sizeof n));
}

static void wiring(void) {
    /* every one of the 128 codes is sung by some mora of the engine's table, with the same class and vowel */
    for (int c = 0; c < NSX_NCHAR; c++) {
        NsxNote r = { (uint8_t)c, nsx_char((uint8_t)c)->cons, nsx_char((uint8_t)c)->vowel, 60, nsx_char((uint8_t)c)->approx };
        uint32_t m = nsx_mora(&r);
        CHECK(m != 0 && m < MORA_N);
        CHECK(mora_cons(m) == r.cons && mora_vowel(m) == r.vowel);
    }
    /* the mora numbers the songs already use did not move */
    CHECK(!strcmp(mora_str(6), "ka") && !strcmp(mora_str(46), "n") && !strcmp(mora_str(72), "rya") && MORA_N > 73);
    /* a frame as Dinghy hands it over (no F0, no F7) */
    Nsx n; nsx_init(&n);
    static const uint8_t frame[] = { 0x43, 0x79, 0x09, 0x11, 0x0A, 0x00, 0x09, 0x7B };   /* slot 0: ko n */
    CHECK(nsx_sysex_frame(&n, frame, sizeof frame) == NSX_OK);
    CHECK(n.mode == NSX_TEXT && n.cur == 0 && n.len[0] == 2);
    NsxNote a = nsx_note_on(&n, 60), b = nsx_note_on(&n, 60);
    CHECK(nsx_mora(&a) == mora_find("ko") && nsx_mora(&b) == mora_find("n"));
    uint8_t big[NSX_SLOTLEN + 20] = { 0x43, 0x79, 0x09, 0x11, 0x0A, 0x01 };
    CHECK(nsx_sysex_frame(&n, big, sizeof big) == NSX_E_LEN);
    CHECK(nsx_sysex_frame(&n, frame, 3) == NSX_E_FORMAT);
}

int main(void) {
    table(); parse(); presets(); text_mode(); doremi_mode(); vowel_mode(); sysex(); wiring();
    if (fails) { printf("%d check(s) failed\n", fails); return 1; }
    puts("nsx39 tests passed");
    return 0;
}
