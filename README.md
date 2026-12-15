# AeroLookout Selbstbau

Zwei kleine Geräte für den Modellflugplatz, mit fertigem Code und Schritt-für-Schritt-Anleitung:

| | [ADS-B-Empfänger](adsb-empfaenger/) | [Remote-ID-Sender](rid-beacon/) |
|---|---|---|
| Wozu | hört Flugzeuge mit ADS-B direkt am Platz, auch ohne Internet | macht dein Modell in Remote-ID-Apps sichtbar |
| Bauteile | Raspberry Pi, USB-Funkstick, Antenne | ESP32-C3-Board, kleines GPS-Modul |
| Kosten (grob, Dezember 2026) | 90–200 € | 25–50 € |
| Löten | nein (nur bei selbst gebauter Antenne) | ja, wenige Drähte |
| Zeit | ein Nachmittag | ein Nachmittag |

Die Anleitungen gehören zum Buch „Sicher im Luftraum – Der praktische Leitfaden für Modellflieger und
Drohnenpiloten“ (Kapitel 9 und 10) und zur App [AeroLookout](https://www.aerolookout.com). Beide Geräte
funktionieren auch mit anderen Programmen.

## Wichtig, bevor du anfängst

- Der Remote-ID-Sender ist **kein zertifiziertes Remote-ID-Modul**. Er hat keine EU-Konformitätserklärung und
  **erfüllt keine gesetzliche Remote-ID-Pflicht**. Er ist ein Bastelprojekt.
- Keines der Geräte ist ein Kollisionswarnsystem. Viele Luftfahrzeuge senden kein Signal. Deine Augen und Ohren
  bleiben Pflicht.
- Nachbau auf eigene Verantwortung, siehe [LICENSE](LICENSE).

## Was getestet ist und was nicht

Stand 15.12.2026. Ich schreibe das offen dazu, damit du weißt, worauf du dich verlassen kannst.

| Was | Wie getestet | Noch nicht getestet |
|---|---|---|
| Firmware Remote-ID-Sender | baut ohne Fehler für alle drei Boards; läuft auf dem PC mit simuliertem GPS, alle Nachrichten mit der offiziellen Open-Drone-ID-Bibliothek geprüft ([Test](rid-beacon/test)) | Reichweite und Dauerbetrieb auf echter Hardware |
| `einrichten.sh`, `pruefen.sh` | kompletter Durchlauf auf Debian 12 und 13 (PC), Flugdaten mit simulierten ADS-B-Signalen | Raspberry Pi mit echtem Funkstick |

Hast du etwas nachgebaut, oder klappt etwas nicht? Schreib unter *Issues* oder an **kontakt@aerolookout.com**: Board,
Stick, was passiert ist. Das hilft allen.

## Dateien laden

Oben auf **Code → Download ZIP** klicken und entpacken, oder:

```
git clone https://github.com/tristanlogemann-creator/aerolookout-selbstbau.git
```
