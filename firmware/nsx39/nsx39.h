/* SPDX-License-Identifier: GPL-3.0-only */
/* NSX-39 ("Pocket Miku") behaviour layer: the 128-entry character table, 16 lyric slots with a read position, the lyric
 * SysEx (F0 43 79 09 11 0A slot chars.. F7) and the three ways a key chooses what is sung:
 *   DOREMI  the key's pitch picks the syllable (do re mi fa so ra shi),
 *   VOWEL   one fixed vowel (a i u e o) whatever the key,
 *   TEXT    each new note sings the next character of the selected lyric slot, then the position advances.
 * Pure C11, integer only, no heap, no float: it only turns events into (consonant class, vowel, note) for the voice
 * (fv_note_on_mora), so it can sit behind a USB-MIDI channel-1 handler or the FM-1's keys alike. It does not know the
 * voice engine; consonant and vowel numbers are those of firmware/song/mora.h (MC_*, MV_*).
 *
 * Sources: the Pocket Miku manual (character table, preset lyrics, modes) and the NSX-39 MIDI guide (SysEx, slots).
 * Behaviour the documents leave open is marked ASSUMPTION in nsx39.c and pinned by tests/test_nsx39.c. */
#ifndef NSX39_H
#define NSX39_H
#include <stdint.h>

#define NSX_NCHAR 128
#define NSX_NSLOT 16        /* lyric slots 0..15 (slot 0 is the RAM-only one the MIDI guide uses for real-time text) */
#define NSX_SLOTLEN 64      /* characters per slot */
#define NSX_NSELECT 21      /* nsx_select(): 0 do-re-mi, 1..5 vowels a i u e o, 6..20 text slots 1..15 */

typedef struct {
    const char *name;       /* romaji as in the manual's table ("n" for the five moraic-n entries 0x7B..0x7F) */
    uint8_t cons;           /* MC_* of firmware/song/mora.h */
    uint8_t vowel;          /* MV_* (MV_N: moraic n, a hum, no vowel) */
    uint8_t approx;         /* 1: the engine has no exact sound (palatalised kya, nyo, ..): the nearest plain mora is sung */
} NsxChar;

typedef enum { NSX_DOREMI, NSX_VOWEL, NSX_TEXT } NsxMode;

typedef struct {
    uint8_t slot[NSX_NSLOT][NSX_SLOTLEN];
    uint8_t len[NSX_NSLOT];
    uint8_t mode, vowel;    /* vowel: 0..4 = a i u e o, for NSX_VOWEL */
    uint8_t cur, pos;       /* selected lyric slot and the read position in it */
} Nsx;

/* What a note on makes the voice sing. note = the MIDI note as given (the caller applies octave/transpose). */
typedef struct { uint8_t code, cons, vowel, note, approx; } NsxNote;

enum { NSX_OK = 0, NSX_E_FORMAT = -1, NSX_E_SLOT = -2, NSX_E_LEN = -3, NSX_E_DATA = -4, NSX_E_UNSUPPORTED = -5 };

const NsxChar *nsx_char(uint8_t code);                       /* code is masked to 0..127 */
int nsx_find(const char *romaji);                            /* code of the first entry with exactly that name, -1 if none */
int nsx_parse(const char *romaji, uint8_t *out, uint32_t max); /* romaji text -> codes (longest match, spaces and '-' ignored,
                                                                 case-insensitive); count, or -1 on an unknown sound / overflow */
void nsx_init(Nsx *n);                                       /* do-re-mi mode; the five preset lyrics of the manual in slots 1..5 */
void nsx_select(Nsx *n, uint8_t index);                      /* knob position, see NSX_NSELECT; the same text slot again rewinds it */
void nsx_rewind(Nsx *n);                                     /* read position back to the start of the selected slot */
int nsx_sysex(Nsx *n, const uint8_t *msg, uint32_t len);     /* a complete SysEx message incl. F0 and F7; NSX_OK or NSX_E_* */
NsxNote nsx_note_on(Nsx *n, uint8_t midi_note);              /* the next thing to sing; advances the text position in TEXT mode */
int nsx_sysex_frame(Nsx *n, const uint8_t *body, uint32_t len); /* the same for a frame as Dinghy hands it over: the bytes between F0 and F7 */
uint32_t nsx_mora(const NsxNote *r);                         /* the firmware/song/mora.h index that sings r's consonant class and vowel (0: none) */
uint8_t nsx_selected_index(const Nsx *n);                    /* inverse of nsx_select (for a display) */
#endif
