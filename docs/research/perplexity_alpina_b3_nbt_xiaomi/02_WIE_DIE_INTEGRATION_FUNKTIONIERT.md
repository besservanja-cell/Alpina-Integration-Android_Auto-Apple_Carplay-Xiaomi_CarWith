# Wie die Integration technisch einzuordnen ist

## Keine MMI-Box, sondern ein Programm auf der Headunit
Das Community-Projekt beschreibt zusätzliche Software direkt auf dem originalen NBT. Die Headunit empfängt die Smartphone-Projektion, stellt das Bild auf dem vorhandenen Display dar und bindet Fahrzeugbedienelemente und Audio ein. Das ist der wesentliche Unterschied zu einer MMI-Box, die als separates Gerät in den Bild-/Audioweg eingeschleift wird. [S01][S02]

Die Smartphone-Oberfläche bleibt Android Auto beziehungsweise CarPlay. „Nahtlos integriert“ bedeutet hier vor allem: vorhandenes Display, vorhandener Controller, vorhandene Audioausgabe und Rückkehr in das BMW-Menü. Es bedeutet nicht, dass Google Maps zu einer normalen BMW-Navigationssoftware geworden ist.

## Ist deine Vermutung mit OBD und Laptop richtig?
Im Grundprinzip ja: Die Projekte nennen einen Computer und eine ENET-Netzwerkverbindung über die OBD-Buchse als Installationsweg. Dabei werden zusätzliche Dateien auf die Headunit übertragen. Es handelt sich nicht um einen gewöhnlichen Download über das Handy ins serienmässige BMW-Menü und nicht nur um das Setzen eines einzelnen Codierwertes. [S01][S02]

Für Systemänderungen ist ein ausreichend berechtigter und autorisierter Zugang zur Headunit erforderlich. Zugangsbeschaffung, Umgehung von Schutzmechanismen, Kennwörter oder Freischalt-Patches sind nicht Bestandteil dieses Berichts. Eine fachkundige Werkstatt sollte den rechtmässigen Zugang und die Wiederherstellbarkeit des Systems vor einer Installation klären.

## Original-NBT und NBT Evo nicht verwechseln
Das JayJay3071-Projekt richtet sich ausdrücklich an Original-NBT / iDrive 4 und schliesst NBT Evo, CIC und EntryNav aus. In der Dokumentation gelten HU_NBT und eine Kartenbezeichnung mit NEXT als wichtige Identifikationsmerkmale. [S01]

NBT Evo mit ID4 kann optisch ebenfalls älter aussehen. Ein Werbeangebot „ID4 auf ID6 flashen“ ist deshalb nicht automatisch für ursprüngliches NBT geeignet. Das zitierte Evo-Angebot bezieht sich ausdrücklich auf NBT Evo. [S13]

Für deinen Alpina gilt: Baujahr und Modell allein ersetzen die Identifizierung der tatsächlich eingebauten Headunit nicht. Frühere Umbauten sind damit ebenfalls nicht ausgeschlossen.

## Kabelgebunden versus komplett kabellos
Kabelgebunden: Smartphone per Datenkabel an den USB-Anschluss des NBT; die Community-Projekte beschreiben dafür Betrieb ohne separate MMI-Box. [S01][S02]

Kabellos: Die Aussagen unterscheiden sich. Das Ausgangsprojekt beschreibt zusätzliche Funkhardware. Der valinet-Fork nennt einen USB-WLAN-Stick beziehungsweise je nach Ausstattung die interne WLAN-Hardware. BMCoding beschreibt ausdrücklich Nutzung des NBT-eigenen WLANs, weist aber darauf hin, dass nicht jedes NBT den nötigen Antennenanschluss besitzt. [S01][S02][S04]

Fazit: „Ohne MMI-Box“ ist belegt beschrieben. „Bei jedem NBT vollständig kabellos ohne jedes Zusatzteil“ ist daraus nicht ableitbar.
