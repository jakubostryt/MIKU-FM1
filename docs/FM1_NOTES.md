# FM-1 firmware: poznámky (docs/FM1_NOTES.md)

Sepsáno 14. 12. 2026 po projektu „NSX-39 chování na M-VAVE FM-1". Obsahuje jen to, co platí pro jakýkoli další firmware pro FM-1, a krátké shrnutí tohoto projektu. Co jsme ověřili, je označeno **[ověřeno]**. Co jsem jen předpokládal nebo nezkusil, je označeno **[neověřeno]**.

## 1. Hardware a ovládání FM-1

- Zařízení: M-VAVE FM-1. Čip JieLi AC791N (rodina AC79). **[ověřeno]** podle repozitáře a SDK.
- 27 kláves, enkodéry ALGORITHM, SELECT, PRESETS a čtyři knoby KNOB1–4. ALGORITHM, SELECT a PRESETS **nemají tlačítko**, jsou to jen enkodéry. **[ověřeno]** v kódu (`fm1_enc_take`).
- Tlačítka podle kódu: ARP, EDIT, ENV, FX, GLO, HOME, OCT_DOWN, OCT_UP, PLAY, REC, SAVE, SEL, SEQ.
- Tlačítko SEL je na skutečném zařízení popsané SEL, v emulátoru SCL (uživatel to pozoroval). Knob SELECT je něco jiného než tlačítko SEL. V konverzaci je dobré je důsledně odlišovat.
- V emulátoru nejde držet tlačítko a zároveň otáčet knobem. Gesta typu „drž tlačítko + otáčej" proto v emulátoru nelze vyzkoušet. Na zařízení jdou. **[ověřeno]** pro emulátor.

## 2. Software, na kterém to stojí

| Vrstva | Co to je | Licence |
|---|---|---|
| Dinghy (zvenson) | Open-source platforma/firmware pro FM-1 | GPL-3.0 |
| Miku-FM (MichaelAPerry/MIKU-FM1) | Zpívající firmware nad Dinghy | GPL-3.0 |
| Náš fork | `github.com/jakubostryt/MIKU-FM1` (commit `dd02f12` = NSX-39 vrstva) | GPL-3.0 |
| Emulátor | https://joakimeriksson.github.io/fm1-emu/ (tlačítko „Open .fwsc…", parametr `?fw=local`) | |

Ostatní licence v Miku-FM: MSFA DX7 (Apache-2.0), CHIMERA a Shan-Sherif (MIT), CMUdict (BSD-2). Viz `LICENSING.md` v repozitáři.

Formáty: `.fwsc` je balíček pro emulátor a zařízení (není to zip, `file` ho vidí jako „data"), `miku-fm-app.bin` je aplikační binárka. **[ověřeno]**

## 3. Architektura Miku-FM/Dinghy

- `native/dinghy.c` (asi 1700 řádků) je hlavní aplikace. Je to **unity build**: `.c` soubory se do něj vkládají přes `#include`. Statické funkce a makra z různých souborů proto nesmí mít kolidující jména (u nás předpona `nsx_`/`NSX_`).
- `firmware/app/engine.c/.h`: motor. Hlavní smyčka posílá příkazy do kruhové fronty `en_post(&en, EN_ON/EN_OFF/…, track, note, mora)`. Přerušení (ISR) renderuje zvuk.
- Mora (slabika) je číslo v tabulce `firmware/song/mora.c`. Hodnoty 248 a víc jsou „živé" anglické sloty (`EN_LIVE0`).
- Hlas: `firmware/audio/fvoice` je formantový syntezátor (`fv_note_on_mora`, `fv_render`). Tabulky jsou v `fvoice_tables.h`.
- `vmora(kt, note)` v `native/phrase_ui.inc` je jediné místo, které rozhoduje, jakou slabiku zazpívá klávesa nebo MIDI nota na hlasové stopě. Stopy: VOCAL, CHORDS, BASS, DRUMS.
- Stránky: STAGE, DANCE, SONG, PATTERN, MIXER, GEN, LYRICS, PHRASE, VISUALS, LIBRARY, BANK. Tlačítko HOME je přepíná dokola.
- Jazyk hlasu přepíná krátký stisk SEL: JAPANESE → ANIMAL → SCAT → VOWELS. ANIMAL střídá slabiky samo při držení klávesy. To je funkce Miku-FM, ne chyba.
- Dlouhý stisk (400 ms) tlačítek FX/SEL/ENV/LFO přepíná banky knobů. Logika `lp_*` v `dinghy.c`. Držení SAVE otevírá menu slotů.
- SysEx: `app_sysex(p, n)` dostává rámec bez F0 a F7. Nejdřív se zkouší 0x7D (mkx), pak DX7. Přeposílání obstarává `tools/patch_dinghy_sysex.py`.
- Buffer pro SysEx je 4104 bajtů.
- Konvence modifikátorů: držet SEL a otáčet PRESETS nastaví rychlost ANIMAL (kód nastavuje `lp_on[1]=2`, aby se „spotřeboval" tap).

## 4. Sestavení (build)

- Firmware se skládá skriptem `native/build.sh`. Stahuje Dinghy na pevný commit `f77bf03283bbb2c05294b01cdad68a30b410f93d`, aplikuje `tools/patch_dinghy_*.py` a kopíruje vybrané adresáře `firmware/`. Nové zdrojové adresáře je tedy potřeba přidat i do `build.sh`.
- Potřebné proměnné: `JIELI_TOOLCHAIN` a `AC79_SDK`.
- **Spolehlivá cesta: GitHub Actions**, workflow „Build and attest firmware" (`release.yml`, spouští se ručně, `workflow_dispatch`). Trvá asi 2,5 minuty. Výstup je artefakt s `miku-fm.fwsc`, `miku-fm-app.bin`, licencemi a `SHA256SUMS`. **[ověřeno]**
- **Lokálně se firmware nesestavil.** Toolchain se stáhne (`get_toolchain.sh` z Dinghy → `https://pkgman.jieliapp.com/s/linux-toolchain`), ale SDK je na Gitee (`AC79NN_SDK_V1.2.1_2023-12-13`, commit `d179b448…`) a git clone tam vrací **HTTP 401**. Obejít jde jen přes účet na Gitee. **[ověřeno]**
- **Lokální testy**: v WSL stačí `cmake` a `ctest` (66 testů, všechny prošly). Potřebné balíky: `python3-pil`, `python3-numpy`. Důležité: **`ctest` testy nepřekládá**, po každé změně nejdřív `cmake --build build-native`. **[ověřeno]**

## 5. Pracovní postup, který se osvědčil

1. Zdrojový kód v WSL (Ubuntu), klon forku.
2. Změny jako patch (`git diff`), který se aplikuje `git apply`. Před předáním ověřit `git apply --check` na čisté kopii.
3. `cmake --build build-native` a `ctest --test-dir build-native`.
4. Commit a `git push origin main`. Přihlášení k GitHubu z WSL: `git config --global credential.helper '/mnt/c/Program\ Files/Git/mingw64/bin/git-credential-manager.exe'` (mezeru v cestě je nutné escapovat, jinak to selže). Při prvním pushi se otevře prohlížeč.
5. Spustit workflow v Actions, stáhnout artefakt, ověřit `sha256sum -c SHA256SUMS`, otevřít `.fwsc` v emulátoru.
6. Nahrání do skutečného FM-1: **[neověřeno]**, zatím jsme to nezkoušeli.

## 6. Lekce a pasti

- **Nevkládej výpis souborů do terminálu.** Bash je pak vykonává jako příkazy. (Stalo se nám to, vzniklo hodně prázdných souborů.)
- Nové zdrojové soubory musí být v `native/build.sh`, jinak je workflow nesbalí.
- Test `native_midi_in` si vytahuje kus `dinghy.c` a kompiluje ho se stubem. Změna podpisu funkce v tomto úseku (u nás `vmora`) znamená upravit i `tests/test_native_midi_in.py`.
- Stresový test `mora_voice` losuje mory podle `MORA_N`. Rozšíření tabulky mění náhodnou posloupnost.
- **Známý problém upstreamu:** u hlasu dochází k saturaci (clipu) při přeskoku legatem na „u" na tónu 96 při velocity 117. Reprodukuje se i po 38 původních morách. Hlas jsme neladili. **[ověřeno]**
- Při ladění se vyplatí rozhodnout, co je chyba nové úpravy a co je vlastnost původního firmwaru. Porovnávat s původním `.fwsc` v emulátoru.
- WSL se na Windows instaluje s restarty. Pomohla aktualizace Windows a `wsl --install --no-distribution`.

## 7. Licence a jména

- Kód je GPL-3.0. Odvozené firmware musí být zveřejněno pod GPL-3.0 se zachovanými autorskými poznámkami.
- Ve README vždy vysoko uvést Miku-FM (Michael Perry) a Dinghy (zvenson).
- Postavy Crypton (Hatsune Miku apod.) spadají pod Piapro Character License. Fanart je povolen nekomerčně, s uvedením zdroje. Není to GPL a nedá se přelicencovat. Licenci je potřeba přečíst z originálního textu, nejsem právník.
- Nepoužívat ochranné známky Yamaha a Gakken (NSX-39, Pocket Miku, Vocaloid, eVocaloid) v názvu nebo propagaci. Popisná zmínka v README je v pořádku.
- Odrazeno od názvů FMX-39 a FM-39 (FM-X je Yamaha, „FM-1" patří M-VAVE, „-39" připomíná NSX-39). Pracovní nápad byl „NotRealMiku".

## 8. NSX-39 a proč náš zvuk není stejný

- Pocket Miku používá čip Yamaha NSX-1 s generátorem eVocaloid, tedy vestavěnou verzí technologie Vocaloid, s hlasovou knihovnou odvozenou z japonského hlasu Miku. Zdroje: ITmedia/MONOist (2013), manuál Pocket Miku.
- Naše syntéza (formantová) zní robotičtěji. Strop kvality je daný technologií, ne kódem základny. Dvě možné cesty: (A) ladit formantový hlas, (B) postavit vlastní hlas ze vzorků s vlastními nebo svobodně licencovanými nahrávkami. B je velký projekt a vyžaduje průzkum paměti a výkonu čipu. **[neověřeno]**
- Zvuk, hlasovou knihovnu ani čip nelze z NSX-39 kopírovat.

## 9. Stav projektu NSX-39 v našem forku

Hotovo (commit `dd02f12`, 66/66 testů, build v Actions proběhl):

- Jádro `firmware/nsx39/` (tabulka 128 znaků, tři režimy, předvolby, SysEx slotů).
- Klávesy a USB MIDI na stránkách STAGE/DANCE/LIBRARY: do-re-mi podle výšky tónu funguje v emulátoru. **[ověřeno]**
- Lyric SysEx `F0 43 79 09 11 0A slot znaky F7` se ukládá do slotů. **[neověřeno v emulátoru]**
- Tabulka mor má 100 položek (původně 73).

Otevřené:

- Přepínání režimů gestem „držet SEL a otáčet ALGORITHM" nejde v emulátoru provést. Navržená náhrada: otáčet knobem SELECT v jazyce JAPANESE (0 do-re-mi, 1–5 samohlásky, 6–20 texty, potom původní slabiky). **Neimplementováno.**
- Samohláskové a textové režimy nejsou v emulátoru vyzkoušené.
- Výchozí hodnoty `cnoise` pro sibilanty nejsou v samotném firmwaru (jen v ukázce `tools/nsx39_demo.c`).
- README, neutrální název a vlastní 8bitová grafika.
- Zjištění: Miku-FM už má textový režim ve formě stránky PHRASE (banka 64 frází) a LYRICS. Naše vrstva je tedy hlavně kompatibilita s ovládáním NSX-39, ne zcela nová funkce.

## 10. Odkazy

- Fork: https://github.com/jakubostryt/MIKU-FM1
- Miku-FM: https://github.com/MichaelAPerry/MIKU-FM1
- Emulátor: https://joakimeriksson.github.io/fm1-emu/
- Piapro Character License: https://piapro.jp/license/pcl (před zveřejněním přečíst celé)
