# Belegauszüge und direkt nutzbare Fundstellen
Diese kurzen Auszüge stammen aus den früheren Werkzeugergebnissen. Sie sind keine vollständigen Seitenarchive. Schreibweise und Kontext siehe Originalquelle.

## S01 – Ausgangsprojekt
https://github.com/JayJay3071/nbt-android-auto
Dokumentierter Auszug: „Only for the original NBT (iDrive 4).“
Dokumentierter Auszug: „Not for CIC (iDrive 3), NBT Evo (iDrive 5 and 6), EntryNav or later iDrive generations.“
Dokumentierter Auszug: „The map name has to contain NEXT“; im Codiertool „HU_NBT“.
Weitere ausgewertete Angaben: QNX 6.5 x86, Windows-Installer und plattformübergreifendes Python-Paket, ENET-Verbindung, USB-Datenkabel. Die Verwendung des vorhandenen Installers ist von eigener Programmierung zu unterscheiden. Projekt warnt vor experimentellen Änderungen an der Headunit.
Zu prüfen bei Fortsetzung: aktuelle Releases, unterstützter Firmwarestand, offene Fehler des exakt ausgewählten Releases. Aus historischen Angaben keine aktuelle Freigabe ableiten.

## S02 – valinet-Fork
https://github.com/valinet/nbt-aacp
Dokumentierter Auszug: „CarPlay and Android Auto on the original BMW NBT head unit (iDrive 4).“
Dokumentierter Auszug: „An unofficial hobby project, free, with all of its code here.“
Weitere ausgewertete Angaben: iDrive-Controller, Touchpad bei entsprechender Ausstattung, Audio/Mikrofon und Integration von Cluster/HUD. Das Repository beschreibt Wireless-Funktionen mit USB-WLAN-Stick beziehungsweise interner WLAN-Hardware, jedoch keine pauschale Hardwaregarantie für jedes NBT.
Fundstellen innerhalb der Seite: Requirements, Credits, Wireless-Dokumentation und Kompatibilitätsangaben.

## S03 – veröffentlichter Erfahrungsbericht
https://www.bimmerguide.de/bmw-nbt-idrive-4-apple-carplay-und-android-auto-ohne-mmi-box-nachruesten/
Ausgewerteter Fall: BMW F11 530d xDrive, Erstzulassung 2017, Original-NBT, NBT_O16255A, Projektversion 2026.12.14, CarPlay über USB, Vollbild und Werksbedienung.
Zusätzlich genannte Softwarestände mit positiven Android-Auto-Meldungen: O16255A, K15072A und L15184A. Das ist eine Berichtstabelle, keine universelle Freigabeliste. Negative und gemischte Fälle werden ebenfalls genannt.
Bedeutung: konkreter Erfahrungsfall für die Integrationsart. Nicht als Test mit Alpina B3 oder Xiaomi China-ROM darstellen.

## S04 – BMCoding, Original-NBT
https://bmcoding.io/guides/android-auto-bmw-nbt
Dokumentierter Auszug: „Wireless uses the head unit's own Wi-Fi, no module needed.“
Dokumentierter Auszug: „Not every NBT has one: it is missing on many units, even with the same part number and year.“ Gemeint ist der für das Angebot erforderliche WLAN-Antennenanschluss.
Weitere ausgewertete Angaben: Windows/macOS-Laptop, ENET, BMCoding Agent, Softwareprüfung vor Kauf, Android-Telefon mit Android Auto. Ohne passende interne Ausstattung wird ein externer USB-WLAN-Adapter genannt.
Bedeutung: konkrete kommerzielle Behauptung, keine unabhängige Prüfung und keine Bestätigung von Xiaomi CarWith.

## S05 – konkretes TikTok-Video
https://www.tiktok.com/@aurimaslee/video/7722415132482997526
Indexierter Auszug: „NEW in NBT CarPlay v1.1.1: wireless CarPlay + Android Auto on the original BMW NBT No extra box.“
Der weitere indexierte Text erwähnt kdrcoding.
Beleggrenze: Beitragstext vorhanden; keine ausgewertete Bild-für-Bild-Verifikation des Videos. Nicht behaupten, unsichtbare Zusatzhardware sicher ausgeschlossen zu haben.

## S06 und S07 – Instagram
https://www.instagram.com/p/DgvbK_AI5VQ/
Titel: „BMW NBT Software Upgrade – Apple CarPlay & Android Auto“; Account im Ergebnis: ayie73.
https://www.instagram.com/reel/DhN6VIbM7cL/
Indexierter Auszug: „NATIVE APPLE CARPLAY & ANDROID AUTO NOW AVAILABLE FOR BMW NBT iDrive 4!“ und „100% Software-Based“.
Beleggrenze: Ankündigung und Selbstaussage, kein vollständiger Hardware-/Telefonnachweis.

## S08 – Telefon-Datenblatt
https://tradingshenzhen.com/de/xiaomi-18-series/xiaomi-18-pro-max-12gb-512gb
Indexiertes Datenfeld: „Android Auto – No“.
Bedeutung: modellspezifische Händlerangabe. Nicht auf jedes künftige HyperOS-Update ausdehnen.

## S09 – widersprechender modellspezifischer Hinweis
https://xdaforums.com/t/wireless-android-auto-on-xiaomi-18-pro-max-china-tested-on-hyperos-4-0-36-in-a-2025-ford-explorer-ev.4812969/post-90866760
Indexierter Titel: „Wireless Android Auto on Xiaomi 18 Pro Max China – tested on HyperOS 4.0.36 in a 2025 Ford Explorer EV“.
Offen: tatsächliche Änderungen am Telefon, genaue Bedingungen, Reproduzierbarkeit und Verbindung zu BMW-NBT. Aus diesem Titel keine Installationsschritte erfinden.

## S11 und S12 – KI-Hinweise
https://f80.bimmerpost.com/forums/showthread/2145309/nbt-idrive-4-non-evo-options-for-carplay
Indexierter Text enthält „ai specifically Claude code“ und verweist auf JayJay3071.
https://www.tiktok.com/discover/wireless-carplay-android-module
Indexierter Text enthält „Full credit to congobg on GitHub, Claude just walked me through installing it.“
Beleggrenze: S12 ist eine Sammelseite und kein eindeutig identifiziertes Originalvideo. Congobg nicht ohne Prüfung ein konkretes Repository zuordnen. KI-Entwicklung und KI-Hilfe beim Installieren sind unterschiedliche Aussagen.

## Direkte Projekt-Navigation ohne erfundene Downloadadressen
- Ausgangsprojekt: https://github.com/JayJay3071/nbt-android-auto
- Weiterentwicklung: https://github.com/valinet/nbt-aacp
- Weiterer Installer: https://github.com/kdrcoding/bmw-headunit-carplay
Auf der tatsächlichen Repository-Seite das jeweils aktuelle Release öffnen. Keine ausgedachten Versionsnummern oder direkten EXE-/ZIP-Adressen verwenden. Der reine Link zu einem Repository ist keine Empfehlung, eine unbekannte Binärdatei ungeprüft auszuführen.
