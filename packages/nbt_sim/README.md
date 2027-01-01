# `packages/nbt_sim`

Desktop-/Host-Simulator für das originale BMW-NBT-System (Phase A in **Blood**, Meilenstein **M2**).

## Zuständigkeit
- Fenster-/Render-Simulation im Original-NBT-Widescreen-Format (**1280×480**, skalierbar).
- Virtueller iDrive-4-Controller über Tastatur/Maus (Drehen, Drücken, Kippen, `BACK` lang, `MENU`, `PDC`/Rückwärtsgang-Simulation).
- Live-Status-Overlay (FSM-Zustand, aktives Protokoll, Transportart, FPS/Paket-Zähler).
- Audio-Sink (Dummy/Desktop) und deterministisches Replay-Log-Format für automatisierte Regressionstests.
