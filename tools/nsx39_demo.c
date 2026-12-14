/* SPDX-License-Identifier: GPL-3.0-only */
/* Host demo of the NSX-39 layer driving the formant voice: lyric SysEx, text mode (the pitch never picks the sound),
 * do-re-mi mode and vowel mode, as one WAV. usage: nsx39_demo [out.wav] */
#include "firmware/nsx39/nsx39.h"
#include "firmware/audio/fvoice/fvoice.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FS 44100
static void w16(FILE *f, unsigned v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
static void w32(FILE *f, unsigned v) { w16(f, v & 65535); w16(f, v >> 16); }
typedef struct { int32_t *b; uint32_t t, cap; FvVoice v; Nsx n; } D;
static void run(D *d, uint32_t ms) {
    uint32_t k = (uint32_t)((uint64_t)FS * ms / 1000u);
    if (d->t + k > d->cap) k = d->cap - d->t;
    fv_render(&d->v, d->b + 2u * d->t, k); d->t += k;
}
/* one key press: ask the NSX-39 layer what to sing, sing it, release */
static void key(D *d, uint8_t note, uint32_t hold_ms, uint32_t gap_ms) {
    NsxNote r = nsx_note_on(&d->n, note);
    fv_note_on_mora(&d->v, r.note, r.cons, r.vowel > 4 ? 0 : r.vowel, 110);
    run(d, hold_ms); fv_note_off(&d->v); run(d, gap_ms);
}
static void sysex_text(D *d, uint8_t slot, const char *romaji) {
    uint8_t codes[NSX_SLOTLEN], m[8 + NSX_SLOTLEN];
    int n = nsx_parse(romaji, codes, sizeof codes);
    if (n < 0) { fprintf(stderr, "cannot parse \"%s\"\n", romaji); exit(1); }
    static const uint8_t head[6] = { 0xF0, 0x43, 0x79, 0x09, 0x11, 0x0A };
    memcpy(m, head, 6); m[6] = slot; memcpy(m + 7, codes, (size_t)n); m[7 + n] = 0xF7;
    if (nsx_sysex(&d->n, m, (uint32_t)n + 8u) != NSX_OK) { fprintf(stderr, "sysex rejected\n"); exit(1); }
}
int main(int argc, char **argv) {
    D d; memset(&d, 0, sizeof d);
    d.cap = FS * 40; d.b = calloc((size_t)d.cap * 2, sizeof *d.b);
    fv_init(&d.v); d.v.human = 0; d.v.vib_depth = 20; d.v.vib_delay = 250; d.v.porta = 0; d.v.release = 70; d.v.scoop = 0;
    /* listening feedback: no frication noise on the sibilants */
    d.v.cnoise[FC_CH] = d.v.cnoise[FC_SH] = d.v.cnoise[FC_S] = d.v.cnoise[FC_F] = d.v.cnoise[FC_TS] = 0;
    nsx_init(&d.n);
    /* 1. text mode, the same key three times: "a i a" sent as lyric SysEx into slot 0 */
    sysex_text(&d, 0, "a i a");
    for (int i = 0; i < 3; i++) key(&d, 72, 450, 120);
    run(&d, 700);
    /* 2. text mode, preset lyric 1 (knob position 6), melody on other keys */
    nsx_select(&d.n, 6);
    static const uint8_t mel[] = { 72, 74, 76, 77, 79, 76, 65, 67, 71, 72 };
    for (int i = 0; i < 10; i++) key(&d, mel[i], i == 1 ? 300 : 420, 110);
    run(&d, 700);
    /* 3. do-re-mi mode (knob position 0): a C major scale */
    nsx_select(&d.n, 0);
    static const uint8_t sc[] = { 60, 62, 64, 65, 67, 69, 71, 72 };
    for (int i = 0; i < 8; i++) key(&d, sc[i], 380, 110);
    run(&d, 700);
    /* 4. vowel mode (knob positions 1..5): a i u e o on the same key */
    for (uint8_t k = 1; k <= 5; k++) { nsx_select(&d.n, k); key(&d, 69, 550, 150); }
    run(&d, 300);
    FILE *f = fopen(argc > 1 ? argv[1] : "nsx39_demo.wav", "wb");
    if (!f) { perror("open"); return 1; }
    fwrite("RIFF", 1, 4, f); w32(f, 36 + d.t * 4); fwrite("WAVEfmt ", 1, 8, f);
    w32(f, 16); w16(f, 1); w16(f, 2); w32(f, FS); w32(f, FS * 4); w16(f, 4); w16(f, 16);
    fwrite("data", 1, 4, f); w32(f, d.t * 4);
    for (uint32_t i = 0; i < d.t * 2; i++) { int32_t s = d.b[i]; w16(f, (unsigned)(s > 32767 ? 32767 : s < -32768 ? -32768 : s) & 65535); }
    fclose(f); free(d.b);
    printf("%.1f s written\n", d.t / (double)FS);
    return 0;
}
