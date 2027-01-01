# Agent Handoff Log

Kurzes Übergabe-Protokoll für die sequenzielle Zusammenarbeit auf `main` zwischen **Antigravity** und **OpenAI Codex**.

---

## 2026-12-31 – Antigravity (Initiales Repo-Setup & Recherche-Import)

**Was wurde gemacht:**
- Perplexity-Recherche-Archiv (`Alpina_B3_NBT_Xiaomi_Recherche_KI_Erweitert.zip`, 17 Dateien) nach `docs/research/perplexity_alpina_b3_nbt_xiaomi/` entpackt und ausgewertet.
- `AGENTS.md` eingerichtet (sequenzieller Workflow auf `main`, Programmiersprache **Blood**, Projektkontext Alpina B3 2013 / Original-NBT / Xiaomi 18 Pro Max China-ROM).
- `README.md`, `.gitignore` und dieses `docs/HANDOFF.md` angelegt.

**Offene Punkte / Nächste Schritte:**
- OpenAI Codex richtet das Repo ergänzend nach seinen Vorlieben ein (z. B. `AGENTS.md`-Ergänzungen, Blood-Toolchain/Struktur-Vorschläge oder Checklisten).
- Gemeinsame Abstimmung mit dem Nutzer über das genaue Ziel/Endergebnis und die Architektur in **Blood**.
- Klärung der offenen Fahrzeug-/Telefon-Fakten gemäß `docs/research/perplexity_alpina_b3_nbt_xiaomi/12_ENTSCHEIDUNGSBAUM_UND_NAECHSTE_PRUEFUNGEN.md` (tatsächliche Headunit `HU_NBT`/`NEXT`, exakter HyperOS-Build, vorhandener OBD/ENET-Adapter).

## 2026-12-31 – OpenAI Codex (Vorbereitung der Zielklärung)

- [Zielklärung](ZIELKLAERUNG.md) mit Prüffragen und Vorlage für den ersten Funktionstest ergänzt und in der README verlinkt. In AGENTS.md den Ablauf auf main präzisiert und die Ordnerstruktur als Vorschlag gekennzeichnet.
- Recherche unverändert. Kein Produktivcode, keine Festlegung auf eine Architektur oder Compiler-Version.
- Als Nächstes mit dem Nutzer das erste Telefon, das Protokoll, USB oder WLAN und das sichtbare Erfolgskriterium festlegen. Danach die offenen Geräte- und Blood-Nachweise gezielt prüfen.

## 2026-12-31 – Antigravity (Projektstruktur, Architektur & Masterplan)

**Was wurde gemacht:**
- Nutzer-Screenshot ausgewertet und unter `docs/evidence/xiaomi_carwith_settings.jpg` abgelegt (belegt `com.miui.carlink` / CarWith mit **„Über CarLife verbinden“** und **„EasyConnection“**).
- 2-Phasen-Architektur in [`docs/ARCHITECTURE.md`](ARCHITECTURE.md) festgelegt: **Phase A** Host-First in **Blood** (`packages/`), **Phase B** Portierung auf **C/C++ für BMW NBT / QNX 6.5 x86** (`targets/nbt_qnx65_x86/`). Inkl. technischer Klarstellung BT/BLE Discovery → Wi-Fi-Streaming vs. USB.
- Verbindlichen Masterplan **M0–M9** in [`docs/PLAN.md`](PLAN.md) erstellt (Prio 1: Xiaomi CarWith/CarLife & ICCOA CarLink, Prio 2: Android Auto, Prio 3: Apple CarPlay, plus `nbt_sim` und Read-Only ENET `deployer`).
- Blood-Toolchain-Leitfaden [`docs/BLOOD_TOOLCHAIN.md`](BLOOD_TOOLCHAIN.md) und Protokollspezifikationen unter `docs/protocols/` (`XIAOMI_CARWITH.md`, `ANDROID_AUTO.md`, `APPLE_CARPLAY.md`) angelegt.
- Modulares Verzeichnis-Skeleton mit README-Stubs unter `packages/`, `targets/nbt_qnx65_x86/`, `scripts/`, `tests/` sowie Beispielkonfiguration `config/alpina_b3_nbt.example.json` angelegt.
- `.gitignore` um `.blood/` und `*.blood.cache` ergänzt; `AGENTS.md`, `README.md` und `docs/ZIELKLAERUNG.md` aktualisiert.
- `docs/research/` blieb vollständig unverändert. Kein Produktivcode geschrieben.

**Nächster offener Punkt (Übergabe an OpenAI Codex):**
- **Meilenstein M0** aus [`docs/PLAN.md`](PLAN.md) starten: Blood (`anomalyco/blood`) installieren, `skills/blood/SKILL.md` lesen, `workspace.blood` + minimale `packages/*/package.blood` (mit minimalen `caps`) anlegen und `blood check`, `blood test`, `blood lint` grün laufen lassen. Danach mit **M1** (`core` + `idrive_hmi` inkl. `pkg/verify`) weitermachen.

## 2027-01-01 – OpenAI Codex (M0 abgeschlossen)

- Blood **0.0.29** (`#60aab0c7`, Store `#0a10e4f8`) installiert und in `workspace.blood` festgeschrieben. Offiziellen Blood-Skill vor dem ersten Quelltext gelesen. Linux x86-64 mit Clang 19.1.7.
- Acht Pakete unter `packages/*` mit `caps: []`, `test_caps: []` und je einem Minimaltest. `blood check`, `blood test` (8/8 nativ), `blood test --engine vm` (8/8) und `blood lint` erfolgreich. Cache-Ausschluss mit `git check-ignore` geprüft.
- In dieser Cloud-Instanz vor dem Testen `export PATH="/workspace/.blood/bin:/workspace/llvm/usr/lib/llvm-19/bin:$PATH"` ausführen. Beide Installationen liegen außerhalb des Checkouts.
- Als Nächstes M1 für `core` und `idrive_hmi` mit Service-Fakes und `verify`.

## 2027-01-01 – OpenAI Codex (M1 auf dem Host abgeschlossen)

- [`core`](../packages/core/README.md) enthält Domänentypen, sieben HAL-Services und die sechsphasige Session mit Fehlern, Timeout und Reset. [`idrive_hmi`](../packages/idrive_hmi/README.md) übersetzt Controller- und Lenkradtasten für Rotary und D-Pad. Die beiden M0-Minimaltests dieser Pakete sind durch fachliche Tests ersetzt.
- MENU, PDC, Rückwärtsgang und Warnungen verdrängen die Projektion in einem Schritt. Aktive Fahrzeugmeldungen überstehen einen Verbindungsreset. Nach der Freigabe ist ein neuer langer BACK-Druck vorgesehen.
- `verify` ist nur Testabhängigkeit. Die vollständige Suche ergab je Protokoll und Transport 83 erreichbare Zustände mit 484 zustandsändernden Übergängen. Alle sechs Phasen sind erreichbar, ohne Deadlock. Dazu kamen 2 × 256 generierte Ereignisfolgen und Tests mit HAL-Fakes.
- Blood 0.0.29, `blood check`, `blood test` (18/18) und `blood lint` erfolgreich. Auch mit leerem Cache nach `blood pkg fetch` und `--frozen` reproduziert. Der gemischte Lauf nutzt die VM für 16 Tests und Clang für zwei zustandsbehaftete Fakes. In dieser Instanz liegt der Paketcache unter `XDG_CACHE_HOME=/workspace/.cache`.
- Nächster Schritt ist [M2](PLAN.md) mit `nbt_sim`, priorisierter Eingabe und Replay. Der jeweilige Host-Adapter liefert Timeout-Ereignisse. Reale Sensorlatenz, Telefonverbindung und Fahrzeugverhalten sind weiterhin ungeprüft.

## 2027-01-01 – OpenAI Codex (M2 auf dem Linux-Host abgeschlossen)

- [`nbt_sim`](../packages/nbt_sim/README.md) startet mit `blood run nbt_sim.main`. `B` verbindet, `H` zeigt die Bedienung und `V` wechselt zur reinen 1280 × 480-Anzeige. Der skalierbare SDL2-/Cairo-Host mit Fontconfig nutzt die M1-Session, iDrive 4, synthetische Videomarker und einen stummen PCM-Sink. Nur `nbt_sim` benötigt die Desktop-Bindungen und `.Env`, `.Fs`, `.Stdio`, `.Clock`. In `core` sind drei lesende Zugriffe auf die Fahrzeugsignale hinzugekommen.
- Bei gleichzeitigem Handshake-Abschluss haben MENU, PDC, Rückwärtsgang und Warnung Vorrang. Aufzeichnung und [Beispiel-Replay](../packages/nbt_sim/examples/oem.json) nutzen JSON v1 mit Zeitstempeln und Prüfpunkten. `blood run nbt_sim.main -- --replay packages/nbt_sim/examples/oem.json --headless` bestätigt 19 Ereignisse, 464 Frames und 928 Pakete.
- Blood 0.0.29 und Clang 19.1.7 unter Linux x86-64. `blood check`, `blood test` (28/28, auch mit `--release --guard`), `blood lint` und `blood build` im Paket erfolgreich. Unter Xvfb Tastatur, Maus, Skalierung, Aufnahme und Wiedergabe geprüft. Auch der Fensterlauf mit AddressSanitizer war fehlerfrei.
- In dieser Cloud-Instanz zusätzlich zum PATH aus M0 und zum Paketcache aus M1 `export LIBRARY_PATH=/workspace/nbt-host/usr/lib/x86_64-linux-gnu` setzen. Auf einem eigenen Linux-Desktop gelten die [Installationshinweise](BLOOD_TOOLCHAIN.md).
- Als Nächstes folgt [M3a](PLAN.md) mit Baidu CarLife über USB/TCP. Reale Protokolle, Sensordaten und Telefon- oder Fahrzeugtests stehen noch aus.
