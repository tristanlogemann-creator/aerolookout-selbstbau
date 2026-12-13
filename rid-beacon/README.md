# Remote-ID-Sender für Modell und Drohne

Ein ESP32-Board mit GPS sendet per Bluetooth die Position deines Modells im offenen Remote-ID-Format
(ASTM F3411 / EN 4709-002). AeroLookout und andere Remote-ID-Apps zeigen es dann auf der Karte.

> **Rechtlicher Hinweis:** Dieser Sender ist **kein zertifiziertes Remote-ID-Modul** und hat keine
> EU-Konformitätserklärung. **Er erfüllt keine gesetzliche Remote-ID-Pflicht.** Wo dir Remote ID vorgeschrieben ist,
> brauchst du ein dafür zugelassenes Gerät. Sende nur deine eigene Betreibernummer und keine falschen Daten. Erhöhe
> die Sendeleistung nicht und verändere die Antenne nicht.

## Bestellliste

| Menge | Teil | Suchbegriff | ca. Preis |
|---|---|---|---|
| 1 | Board **ESP32-C3 SuperMini** (alternativ Seeed XIAO ESP32C3) | „ESP32-C3 SuperMini“ | 3–8 € |
| 1 | GPS-Modul mit UART, 3,3–5 V, z. B. BN-180 oder BN-220 | „BN-220 GPS Modul“ | 18–28 € |
| 1 | Servokabel mit Stecker, 10–15 cm | „Servokabel JR Uni“ | 1–3 € |
| 1 | dünne Litze, 4 Farben, je 10 cm (oft beim GPS dabei) | „Silikonlitze 28 AWG“ | 0–5 € |
| 1 | Schrumpfschlauch, etwa 25 mm breit | „Schrumpfschlauch transparent“ | 1–3 € |
| 1 | USB-C-**Datenkabel** (nicht nur Ladekabel) | | vorhanden? |

Werkzeug: Lötkolben mit feiner Spitze, Lötzinn, Seitenschneider, Multimeter. Preise: grobe Richtwerte, Dezember 2026.
Produktnamen sind Beispiele. Der fertige Sender wiegt etwa 8–12 g.

## Verdrahten

![Verdrahtung mit dem ESP32-C3 SuperMini](verdrahtung.svg)

| GPS-Modul | ESP32-C3 SuperMini | XIAO ESP32C3 | Servokabel |
|---|---|---|---|
| VCC | 5V | 5V | rot (+5 V) |
| GND | GND | GND | braun/schwarz |
| TX | GPIO 4 | D7 | – |
| RX | GPIO 5 | D6 | – |
| | | | gelb/orange: **nicht anschließen**, isolieren |

1. Prüfe im Datenblatt, ob dein GPS 5 V verträgt. Wenn nicht: VCC an **3V3**.
2. Miss mit dem Multimeter, was an deinem Servo-Steckplatz anliegt. Viele Empfänger geben im HV-Betrieb **6 bis 8,4 V**
   aus. Das **zerstört** Board und GPS. Dann brauchst du einen 5-V-Regler dazwischen.
3. Litzen verzinnen, anlöten, auf Lötbrücken prüfen.
4. Mit dem Multimeter prüfen, dass zwischen 5V und GND **kein Kurzschluss** ist.

> **Nie USB und Servokabel gleichzeitig anschließen.** Beide speisen denselben 5-V-Anschluss. Zum Programmieren das
> Servokabel abziehen.

## Firmware aufspielen

1. [Visual Studio Code](https://code.visualstudio.com) installieren, darin die Erweiterung **PlatformIO IDE**. Einmal neu starten.
2. Dieses Repository laden (**Code → Download ZIP**) und entpacken, unter Windows in einen **kurzen Pfad** wie
   `C:\rid`. Bei sehr langen Pfaden bricht der Compiler mit „No such file or directory“ ab.
3. In VS Code *Datei → Ordner öffnen* und den Ordner **`rid-beacon`** wählen. Der erste Start lädt die Werkzeuge, das dauert.
4. `src/config.h` anpassen:

| Einstellung | Was hineingehört |
|---|---|
| `OPERATOR_ID` | die 16 **öffentlichen** Zeichen deiner e-ID, **ohne** Bindestrich und ohne die drei geheimen Zeichen. Leer lassen, wenn du keine hast. Ist der Text zu lang, bricht der Build mit einem Hinweis ab |
| `UA_TYPE` | `RID_UA_AEROPLANE` (Fläche), `RID_UA_GLIDER` (Segler), `RID_UA_MULTIROTOR` (Kopter) |
| `SELF_ID` | kurzer Text, höchstens 23 Zeichen, ohne Umlaute |
| `UAS_ID` | leer lassen: Der Sender bildet eine Kennung aus der Chipnummer, z. B. `ALK102F4A05613C` |
| `GPS_BAUD` | `0` lassen: Der Sender findet die Geschwindigkeit selbst |

5. Board per USB-C anschließen. Unten in der blauen Leiste die Umgebung wählen: `c3_supermini`, `xiao_c3` oder `esp32dev`.
6. **Upload** (Pfeil) klicken. Klappt das nicht: **BOOT** gedrückt halten, kurz **RESET** drücken, BOOT loslassen, noch einmal.
7. **Serial Monitor** (Stecker) öffnen. So sieht es aus:

```
AeroLookout Beacon – Drohnen-ID: ALK102F4A05613C
GPS-Schnittstelle: 9600 Baud
GPS: kein Fix, 1290 Zeichen, 0 Satelliten, HDOP 100.0, Hoehe ueber Start 0.0 m
Startpunkt gesetzt: 52.310500 9.964000 60.0 m
GPS: Fix, 4732 Zeichen, 9 Satelliten, HDOP 1.1, Hoehe ueber Start 0.0 m
```

Bleibt die Zahl vor „Zeichen“ bei 0, kommt vom GPS nichts an: TX und RX vertauscht oder kein Strom.

## Erster Test am Boden

1. Draußen mit freier Sicht zum Himmel einschalten. Die blaue LED blinkt **schnell**, solange das GPS sucht, und blitzt alle
   zwei Sekunden, sobald der Startpunkt gesetzt ist (mindestens 6 Satelliten). Beim ersten Mal dauert das einige Minuten.
   Der XIAO hat keine LED dafür.
2. In AeroLookout den Remote-ID-Empfang einschalten. Dein Sender erscheint als Drohne.
3. Den Sender tragen: Ab 3 m Höhe über dem Startpunkt oder 2 m/s gilt er als „in der Luft“.
4. Reichweite testen, erst auf dem Tisch, dann eingebaut.

## Einbau

- Alles mit Schrumpfschlauch isolieren. GPS mit der Antennenseite nach oben, weit weg von Motor, Regler und Kohlefaser.
- Erst am Startplatz einschalten und warten, bis die LED langsam blitzt. Der erste gute Fix ist der Startpunkt.
- Prüfe Schwerpunkt und Reichweite deiner Fernsteuerung nach dem Einbau: Der Sender funkt ebenfalls auf 2,4 GHz.

## Was gesendet wird

| Nachricht | Inhalt | wie oft |
|---|---|---|
| Location | Position, Höhe über Ellipsoid (WGS84), Höhe über Start, Kurs, Geschwindigkeit, Steigrate, Boden/Luft | etwa 2× pro Sekunde |
| Basic ID | Kennung, Luftfahrzeugtyp | alle 2 s |
| System | Startpunkt als Pilotenposition, EU-Kategorie, Uhrzeit | alle 2 s |
| Operator ID | deine e-ID, wenn eingetragen | alle 2 s |
| Self ID | dein Text | alle 2 s |

## Fehlersuche

| Problem | Lösung |
|---|---|
| LED blinkt dauernd schnell | ins Freie gehen und warten; im Serial Monitor „Zeichen“ prüfen; TX/RX tauschen |
| App zeigt die Kennung „ohne GPS-Position“ | Bluetooth geht, das GPS hat noch keinen Fix |
| App zeigt nichts | Bluetooth und Standort am Handy an? Berechtigung „Geräte in der Nähe“ erteilt? |
| Upload schlägt fehl | Datenkabel nehmen, BOOT-Trick (siehe oben) |
| Build: „No such file or directory“ | Ordner in einen kurzen Pfad verschieben |
| Höhe springt | GPS weiter weg von Motor und Regler; länger warten vor dem Start |

## Test ohne Hardware

`bash test/run.sh` (Linux, WSL, Mac) lässt die echte Firmware mit simuliertem GPS laufen und prüft jede Nachricht mit
der offiziellen Bibliothek [opendroneid-core-c](https://github.com/opendroneid/opendroneid-core-c).
