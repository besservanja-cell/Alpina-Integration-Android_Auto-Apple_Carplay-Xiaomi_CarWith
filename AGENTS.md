# AGENTS.md

Gemeinsame Arbeitsgrundlage für die sequenzielle Zusammenarbeit an diesem Repository zwischen **Antigravity** und **OpenAI Codex** (sowie menschlichen Entwicklern).

## 1. Projektüberblick

- **Repository:** `Alpina-Integration-Android_Auto-Apple_Carplay-Xiaomi_CarWith`
- **Ziel-Fahrzeug / Plattform:** Alpina B3 (Baujahr 2013) mit **Original BMW NBT / iDrive 4** (QNX 6.5 auf x86), Werksdisplay und iDrive-Drehcontroller – ohne zusätzliche MMI-Box.
- **Ziel-Integrationen:** **Android Auto**, **Apple CarPlay** und **Xiaomi CarWith** (insbesondere mit Blick auf ein **Xiaomi 18 Pro Max mit China-ROM**).
- **Programmiersprache:** Für die Programmierung und Entwicklung soll die neue, speziell für KIs entwickelte Programmiersprache **Blood** verwendet werden. *(Die konkrete Architektur und das Endergebnis werden gemeinsam mit dem Nutzer noch im Detail besprochen.)*

## 2. Vorhandene Recherche & Wissensbasis

Im Verzeichnis `docs/research/perplexity_alpina_b3_nbt_xiaomi/` liegt eine vollständige Perplexity-Recherche (17 Dateien, Stand 31.12.2026):
- Einstieg: `docs/research/perplexity_alpina_b3_nbt_xiaomi/00_START_HIER.md` und `07_KI_UEBERGABE_START_HIER.md`
- Relevante Referenzprojekte: `JayJay3071/nbt-android-auto`, `valinet/nbt-aacp` (QNX 6.5 / x86 auf Original-NBT)
- Kernproblem Xiaomi China-ROM: Android Auto auf der Headunit ≠ Xiaomi CarWith; Kompatibilität der Telefonseite muss separat geklärt/gelöst werden (`04_XIAOMI_CHINA_ROM_DER_ENTSCHEIDENDE_PUNKT.md`).

> **Regel für alle KIs:** Bereits belegte Fakten aus der Recherche nicht unnötig neu zusammentragen und keine unbestätigten Kompatibilitätsversprechen machen.

## 3. Projektstruktur

Die Verzeichnisse `src/`, `config/`, `scripts/` und `tests/` sind Vorschläge. Die Modulaufteilung bleibt bis zur gemeinsamen Architekturentscheidung offen. Bis dahin keinen Produktivcode schreiben.

```text
.
├── AGENTS.md          # Gemeinsame Regeln & Konventionen für Antigravity & OpenAI Codex
├── README.md          # Projektbeschreibung, Stand & Einstieg
├── .gitignore         # Ignorierte Dateien (Secrets, lokale Builds, OS-Dateien)
├── docs/
│   ├── HANDOFF.md     # Sequenzielles Übergabe-Log zwischen Antigravity und Codex
│   ├── ZIELKLAERUNG.md # Offene Fragen und Vorlage für den ersten Funktionstest
│   └── research/      # Unveränderte Recherche-Pakete (z. B. Perplexity)
├── src/               # Quellcode (Programmiersprache: Blood)
│   ├── android_auto/
│   ├── apple_carplay/
│   ├── xiaomi_carwith/
│   └── core/          # Gemeinsame NBT/QNX-Integration & Protokoll-Layer
├── config/            # Beispielkonfigurationen (keine Secrets!)
├── scripts/           # Build-, Test- und Hilfsskripte
└── tests/             # Unit- und Integrationstests
```

## 4. Konventionen

- **Sprache:**
  - Dokumentation (`README.md`, `docs/`, `AGENTS.md`, `HANDOFF.md`): Deutsch.
  - Code-Kommentare, Bezeichner und Commit-Messages: bevorzugt Englisch (einheitlich halten).
- **Commits:** Kurz, präzise, im Format *Conventional Commits* (`feat:`, `fix:`, `docs:`, `refactor:`, `test:`, `chore:`).
- **Sicherheit & Secrets:**
  - Niemals API-Keys, Tokens, Zertifikate, private Schlüssel oder fahrzeugspezifische Zugangsdaten/VINs committen.
  - Keine Umgehung von Schutzmechanismen, keine unautorisierten Patches oder automatischen Eingriffe am Fahrzeug ohne ausdrückliche Freigabe.
- **Änderungsumfang:**
  - Änderungen klein, fokussiert und nachvollziehbar halten.
  - Bestehende Dokumentation und Recherche-Dateien unter `docs/research/` nicht verändern (nur ergänzen).

## 5. Zusammenarbeit auf `main` (Antigravity & OpenAI Codex)

Da Antigravity und OpenAI Codex **nicht gleichzeitig**, sondern **sequenziell** genutzt werden, arbeiten beide direkt auf dem Branch **`main`**:

1. **Vor Beginn einer Session:** Mit `git status -sb` den Branch `main` und den Arbeitsstand prüfen. Fremde Änderungen erhalten. Dann `git pull --rebase origin main` ausführen und `docs/HANDOFF.md` lesen.
2. **Während der Arbeit:** Direkt auf `main` entwickeln, keine Force-Pushes (`git push --force` ist tabu).
3. **Am Ende einer Session:**
   - Übergabe vor dem Commit aktualisieren. Mit `git diff --cached --check` den Commit prüfen, dann committen und mit `git push origin main` veröffentlichen.
   - In `docs/HANDOFF.md` kurz festhalten: *Wer hat gearbeitet (Antigravity/Codex)? Was wurde geändert? Was ist der nächste offene Punkt?*
