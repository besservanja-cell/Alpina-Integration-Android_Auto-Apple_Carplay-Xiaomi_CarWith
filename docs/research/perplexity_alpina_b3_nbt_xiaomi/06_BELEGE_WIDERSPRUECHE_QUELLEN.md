# Beleglage, Widersprüche und Quellen

## Belegstufen
A: Primärbeschreibung des Entwicklers oder Anbieters; belegt dessen dokumentierte Funktion beziehungsweise Angebot, nicht automatisch unabhängige Reproduzierbarkeit.
B: konkreter veröffentlichter Erfahrungsbericht.
C: Social-Media-Beitrag oder indexierter Suchauszug; geeignet als Fundstelle, begrenzt als Funktionsnachweis.
D: technische Schlussfolgerung aus getrennt belegten Voraussetzungen.

## Ergebnis-Matrix
| Aussage | Einordnung |
|---|---|
| Original-NBT kann per Community-Software Smartphone-Projektion auf dem Originaldisplay darstellen | Primär dokumentiert, A [S01][S02] |
| Rädchen und Werkslautsprecher können erhalten bleiben | Primär dokumentiert und ein publizierter Erfahrungsfall, A/B [S01][S03] |
| Dies wurde an deinem Alpina B3 getestet | Nicht durch die ausgewerteten Belege nachgewiesen |
| Android Auto läuft auf jedem Xiaomi-China-ROM | Nicht belegt; modellspezifische Gegenangaben [S08][S10] |
| CarWith läuft nativ mit derselben NBT-Software | Keine entsprechende dokumentierte Funktion in den ausgewerteten Projektbeschreibungen |
| Kabellos geht immer ohne jedes Zusatzteil | Nicht belegt; abhängig von WLAN-Ausstattung und Projekt [S01][S02][S04] |
| KI hat die Lösung nachweislich vollständig entwickelt | Nicht belegt; einzelne Hinweise sind schwächer [S11][S12] |

## Wichtige Widersprüche
### Wireless
Ein Anbieter beschreibt ursprüngliches NBT als nur kabelgebunden, während BMCoding und neuere Projektbeschreibungen Wireless-Varianten nennen. Unterschiedliche Softwarestände, Produkte und vorhandene WLAN-Hardware können diese Aussagen erklären. Die Recherche entscheidet daraus nicht pauschal für jedes NBT. [S02][S04][S14]

### Codierung
Das Ausgangsprojekt nennt zwei erforderliche Codierfunktionen; andere aktuelle Projektbeschreibungen warnen vor der Aktivierung einer davon auf bestimmten Fahrzeugen. Deshalb enthält dieses Paket keine zusammenkopierte Codieranleitung. Verbindlich ist nur die Dokumentation des konkret ausgewählten Releases und die Kompatibilitätsprüfung am Fahrzeug. [S01][S15]

### Xiaomi
Händler und Nutzerberichte nennen fehlende Android-Auto-Unterstützung; ein XDA-Titel behauptet einen Erfolg mit bestimmtem Build und anderem Fahrzeug. Das ist ein offener, buildabhängiger Prüfpunkt und kein Beweis für deine Kombination. [S08][S09][S10]

## Quellenkatalog
S01 – JayJay3071, Originalprojekt, Primärquelle:
https://github.com/JayJay3071/nbt-android-auto

S02 – valinet, nbt-aacp, Primärquelle:
https://github.com/valinet/nbt-aacp

S03 – BimmerGuide, Anleitung mit übermitteltem F11-Erfahrungsbericht:
https://www.bimmerguide.de/bmw-nbt-idrive-4-apple-carplay-und-android-auto-ohne-mmi-box-nachruesten/

S04 – BMCoding, ursprüngliches NBT und Wireless-Voraussetzungen, kommerzielle Primärquelle:
https://bmcoding.io/guides/android-auto-bmw-nbt

S05 – TikTok @aurimaslee, konkreter indexierter Videobeitrag:
https://www.tiktok.com/@aurimaslee/video/7722415132482997526

S06 – Instagram ayie73, konkreter Beitrag:
https://www.instagram.com/p/DgvbK_AI5VQ/

S07 – Instagram, NBT-iDrive-4-Reel, indexierter Beitragstext:
https://www.instagram.com/reel/DhN6VIbM7cL/

S08 – TradingShenzhen, Xiaomi 18 Pro Max China-Import, Android-Auto-Datenfeld:
https://tradingshenzhen.com/de/xiaomi-18-series/xiaomi-18-pro-max-12gb-512gb

S09 – XDA, modellspezifischer Suchtreffer zu HyperOS 4.0.36; Titelbehauptung, keine bestätigte Schrittfolge:
https://xdaforums.com/t/wireless-android-auto-on-xiaomi-18-pro-max-china-tested-on-hyperos-4-0-36-in-a-2025-ford-explorer-ev.4812969/post-90866760

S10 – Reddit, modellspezifische Nutzerfrage und Antworten:
https://www.reddit.com/r/XiaomiGlobal/comments/1y5hu7k/android_auto_works_in_chinese_version_of_18_pro/

S11 – Bimmerpost, Thread mit indexierter Erwähnung von Claude Code; Hinweis, kein sicherer Urheberschaftsnachweis:
https://f80.bimmerpost.com/forums/showthread/2145309/nbt-idrive-4-non-evo-options-for-carplay

S12 – TikTok-Sammelseite mit indexiertem Hinweis „Claude just walked me through installing it“; kein eindeutig zugeordnetes Originalvideo:
https://www.tiktok.com/discover/wireless-carplay-android-module

S13 – Bimmerpost, kommerzielle NBT-Evo-Ankündigung; nicht mit ursprünglichem NBT gleichsetzen:
https://f80.bimmerpost.com/forums/showthread/2261202/bmw-nbt-evo-native-wireless-android-auto-activation-no-mmi-box-required

S14 – BimmerDrive, kommerzielle Übersicht mit abweichender Wireless-Aussage:
https://bimmerdrive.com/blogs/bmw-carplay/bmw-android-auto-nbt-cic

S15 – kdrcoding, abweichender Installer und Warnhinweise, Primärquelle:
https://github.com/kdrcoding/bmw-headunit-carplay

## Schlussfolgerung
Die von dir beschriebene Integrationsart existiert als öffentlich dokumentiertes Softwareprojekt für ursprüngliches NBT. Dein Wunsch ist damit auf Fahrzeugseite grundsätzlich plausibel. Nicht abschliessend gelöst ist die konkrete Protokollkompatibilität deines China-ROM-Xiaomi. Genau diese Bestätigung muss vor einer kostenpflichtigen Installation stehen. Ein neues Display oder eine MMI-Box auf Verdacht zu kaufen ist aus diesen Belegen nicht begründbar.
