# Zielklärung für den ersten Meilenstein

Festgelegt sind Blood, Originaldisplay und iDrive-Bedienung ohne zusätzliche MMI-Box. Die folgenden Fragen sind offen.

## Was soll zuerst funktionieren?

- Welches Telefon und welches Protokoll haben Vorrang? Android Auto, Apple CarPlay und Xiaomi CarWith jeweils getrennt bewerten.
- Ist USB für den ersten Erfolg ausreichend oder ist eine drahtlose Verbindung erforderlich?
- Welche Bedienhandlung muss am Ende gelingen, und was soll dabei auf dem Display zu sehen oder über die Lautsprecher zu hören sein?

## Welche Nachweise fehlen?

| Bereich | Zu dokumentieren | Stand |
| --- | --- | --- |
| Fahrzeug | Headunit und Softwarestand aus Versionsanzeige oder lesendem Werkstattbefund. Hinweise sind etwa NEXT und HU_NBT. | Offen |
| Xiaomi | Vollständiger HyperOS-Build, ROM und etwaige Änderungen. Welches Protokoll hat mit welchem Empfänger über USB oder WLAN funktioniert? | Offen |
| Drahtloser Betrieb | Falls erforderlich, WLAN-Ausstattung des konkreten NBT prüfen. | Offen |
| Adapter | Hersteller, Modell und gegebenenfalls belegte ENET-Unterstützung für das gewählte Werkzeug. | Offen |
| Blood | Compilerquelle und Version klären. Falls Blood direkt auf dem NBT laufen soll, Unterstützung für QNX 6.5 auf x86 einschließlich Laufzeit und Linker prüfen. | Offen |

Eine installierte App allein belegt keine funktionierende Projektion. Ein Test mit einem anderen Empfänger belegt nur diese Kombination. Für CarWith ist ein eigener Empfängernachweis nötig.

## Vorlage für die gemeinsame Entscheidung

- **Erstes Ziel und bewusst zurückgestellte Funktionen** …
- **Testaufbau** Gerät, Softwarestände, Empfänger, Protokoll und Verbindung …
- **Aktion und erwartetes Ergebnis** Wenn …, dann …
- **Beobachtung und Beleg** Datum, tatsächliches Ergebnis, anonymisierte Quelle …
- **Offene Fragen vor der Architekturentscheidung** …

Grundlage ist der [Entscheidungsbaum der Recherche](research/perplexity_alpina_b3_nbt_xiaomi/12_ENTSCHEIDUNGSBAUM_UND_NAECHSTE_PRUEFUNGEN.md). Keine VIN oder persönlichen Gerätekennungen eintragen.
