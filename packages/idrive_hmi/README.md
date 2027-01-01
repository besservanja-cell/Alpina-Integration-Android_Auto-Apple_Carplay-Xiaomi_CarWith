# `packages/idrive_hmi`

BMW iDrive 4 Bedien- und Prioritätslogik (Phase A in **Blood**, ab Meilenstein **M1**).

## Zuständigkeit
- Übersetzung der Hardware-Eingaben des 2013er Alpina B3 / Original-NBT (Drehen, Drücken, 4-Wege-Kippen, `BACK` kurz/lang, `MENU`, optionale Tasten `MEDIA`, `TEL`, `NAV` und Lenkradtasten).
- **Unveränderbare Sicherheitsinvariante:** `PDC` / Rückwärtsgang und `MENU` übersteuern jede aktive Projektion sofort.
- Fokus-/Cursor-Übersetzung für Protokolle, die primär auf Touchscreens ausgelegt sind (z. B. Xiaomi CarWith / CarLife).
