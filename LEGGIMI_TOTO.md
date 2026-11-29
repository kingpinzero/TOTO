# TOTO — Prism Arts Rally Collection

Ricompilazione statica di **Rally de Africa** (SLPS-01601, 1998) e
**Rally de Europe** (SLPS-02679, 2000). Uso personale: nessun file Sony o dei
giochi è incluso, i dischi li fornisci tu (`TOTO\dumps\`). BIOS: OpenBIOS (MIT).

## Eseguibili (in `build-release\`)
- `TOTO.exe` — launcher della collezione: scegli il gioco, poi si aprono le
  sue impostazioni (grafica, mod, controlli).
- `TOTO-Africa.exe` / `TOTO-Europe.exe` — i due giochi. Impostazioni, tasti
  e memory card sono condivisi; ogni gioco monta solo il proprio disco.

## Compilare (Windows)
1. Metti i tuoi dump in `dumps\`: `Rally de Africa (Japan).cue/.bin` e
   `Rally de Europe (Japan).cue/.bin`.
2. Estrai la toolchain retcomm in `retcomm-toolchain\` (accanto a
   `build_windows.bat`) oppure imposta la variabile `TOTO_TOOLCHAIN`.
3. `build_windows.bat`: la prima volta genera il codice dai tuoi dischi e
   compila entrambi i giochi e il launcher (richiede parecchi minuti).
4. `play.bat` (avvia `TOTO.exe`).

Copertine facoltative: vedi `launcher_toto\artwork\README.txt`.

## Mod TOTO (launcher di ogni gioco → Mods)
- **Display → Widescreen**: 16:9/16:10/21:9 nativo (geometria vera ai lati).
- **Detail → Draw Distance**: Stock / Extended / Maximum.

## Framework
PSXRecomp `534b24f` + recomp-ui `47e5fd2`, licenza PolyForm Noncommercial 1.0.0.
