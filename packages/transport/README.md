# `packages/transport`

Abstrakte Transport-Kanäle (Phase A in **Blood**, ab Meilenstein **M3**).

## Zuständigkeit
- **USB-Transport:** Abstraktion für USB/TCP-Forwarding, AOA (Android Auto), iAP2 (CarPlay) und CarLife-USB.
- **Wireless-Transport:** Bluetooth/BLE Discovery & Handover auf Wi-Fi Direct / 5-GHz-AP (TCP/UDP) für Video, Audio und Eingabe-Rückkanal.
- Klare Fehler- und Fallback-Signalisierung bei fehlendem WLAN-Handover.

*(Hinweis: Keine Secrets, WLAN-Passphrasen oder ungesicherten Schlüssel im Quellcode ablegen.)*
