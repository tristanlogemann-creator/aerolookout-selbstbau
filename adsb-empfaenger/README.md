# ADS-B-Empfänger für den Platz

Ein Raspberry Pi mit USB-Funkstick hört ADS-B auf 1090 MHz und zeigt die Flugzeuge im Browser und in AeroLookout.
Er braucht dafür nach der Einrichtung **kein Internet**.

## Bestellliste

| Menge | Teil | Suchbegriff | ca. Preis |
|---|---|---|---|
| 1 | Rechner: Raspberry Pi Zero 2 W, 3B+ oder 4 (1 GB reicht) | „Raspberry Pi Zero 2 W“ | 20–75 € |
| 1 | Funkstick mit 1090-MHz-Filter **oder** RTL-SDR Blog V4/V4L | „ADS-B SDR Stick 1090 MHz Filter SMA“ | 30–60 € |
| 1 | Antenne 1090 MHz mit SMA-Stecker (oder selbst bauen, siehe unten) | „ADS-B Antenne 1090 MHz SMA“ | 15–30 € |
| 1 | microSD-Karte, 16 GB oder mehr, Markenware | „microSD 32 GB A1“ | 8–15 € |
| 1 | Netzteil 5 V / 3 A, passend zum Pi (Zero 2 W und 3B+: Micro-USB, Pi 4: USB-C) | „Raspberry Pi Netzteil“ | 8–15 € |
| 1 | nur Pi Zero: OTG-Adapter Micro-USB auf USB-A | „Micro USB OTG Adapter“ | 3–6 € |
| 1 | Gehäuse, optional | „Raspberry Pi Zero 2 W Gehäuse“ | 5–10 € |
| 1 | Powerbank 20.000 mAh, optional für den Flugtag | | 20–30 € |

Preise: grobe Richtwerte, Dezember 2026. Raspberry Pis sind 2026 wegen der Speicherpreise zeitweise deutlich teurer
und schlecht lieferbar; ein gebrauchter Pi 3 oder 4 tut es genauso. Produktnamen sind Beispiele, keine Empfehlung.

**Antenne selbst bauen** (statt kaufen): 1 SMA-Einbaubuchse (**female**) mit vier Befestigungslöchern,
40 cm Kupferdraht 1–2 mm und ein **SMA-Kabel Stecker auf Stecker** (male auf male, 50 Ω, 0,5–1 m, **nicht RP-SMA**),
zusammen etwa 10–15 €. Fünf Stücke zu je 69 mm: eins senkrecht an den Mittelkontakt, vier an die Befestigungslöcher, um 45° nach
unten gebogen. Der Messingflansch braucht viel Wärme: Lötkolben mit etwa 60 W und breiter Spitze.

> **Feste Montage auf Dach oder Mast:** Antenne und Mast müssen fachgerecht geerdet werden. Lass das eine
> Elektrofachkraft machen. Mobil aufgebaute Antennen bei Gewitter rechtzeitig abbauen.

![Maße der Groundplane-Antenne](groundplane.svg)

## Einrichten

### 1. Speicherkarte beschreiben

1. [Raspberry Pi Imager](https://www.raspberrypi.com/software/) am PC installieren und starten.
2. **Gerät**: dein Pi-Modell wählen.
3. **Betriebssystem**: *Raspberry Pi OS (other)* → **Raspberry Pi OS Lite (64-bit)**.
4. **Speicher**: deine microSD-Karte. Alles darauf wird gelöscht.
5. **Anpassung** (Customisation):
   - Hostname: `adsb`
   - Lokalisierung: Deutschland, Zeitzone Europe/Berlin, Tastatur de
   - Benutzer: eigener Name, zum Beispiel `pilot`, und ein eigenes, sicheres Passwort
   - WLAN: Name (SSID) und Passwort des Netzes, in dem später auch dein Handy ist. Der Pi Zero 2 W und viele
     Hotspots brauchen dafür das **2,4-GHz-Band**.
   - Fernzugriff: **SSH aktivieren**, Anmeldung mit Passwort
6. **Schreiben**, warten, Karte auswerfen.

Die Bezeichnungen können je nach Version des Imagers etwas abweichen.

### 2. Zusammenstecken

1. Karte in den Pi.
2. Antenne fest an den Stick schrauben, **bevor** du ihn benutzt.
3. Stick in den Pi. Beim Pi Zero in die Buchse **USB** (mit OTG-Adapter), nicht in **PWR IN**.
4. Netzteil anschließen. Der erste Start dauert einige Minuten.

### 3. Verbinden

Am PC im selben WLAN die PowerShell (Windows) oder das Terminal (Mac, Linux) öffnen:

```
ssh pilot@adsb.local
```

Beim ersten Mal die Frage mit `yes` beantworten, dann das Passwort eingeben. Beim Tippen siehst du nichts, das ist normal.

### 4. Software installieren

Breite und Länge deines Platzes mit **Punkt** eintragen, zum Beispiel aus der Karte von AeroLookout:

```
wget https://github.com/tristanlogemann-creator/aerolookout-selbstbau/raw/main/adsb-empfaenger/einrichten.sh
wget https://github.com/tristanlogemann-creator/aerolookout-selbstbau/raw/main/adsb-empfaenger/pruefen.sh
sudo bash einrichten.sh 52.3105 9.9640
sudo reboot
```

[`einrichten.sh`](einrichten.sh) läuft mit Administratorrechten. Schau es dir vorher ruhig an: Es prüft den Treiber
(wichtig für RTL-SDR Blog V4 und V4L), ruft den Installer von [wiedehopf/adsb-scripts](https://github.com/wiedehopf/adsb-scripts)
für **readsb** und **tar1090** auf und trägt deinen Standort ein. Du kannst es jederzeit noch einmal starten.

### 5. Prüfen

Nach dem Neustart wieder verbinden:

```
bash pruefen.sh
```

So sieht es aus, wenn alles passt:

```
[ ok ] SDR-Stick erkannt
[ ok ] Stromversorgung in Ordnung
[ ok ] readsb laeuft
[ ok ] Standort eingetragen
[ ok ] Daten sind frisch
[ ok ] 5 Flugzeuge empfangen, davon 5 mit Position
```

Bei `[FEHLT]` steht darunter, was zu tun ist. Die Karte siehst du im Browser unter `http://adsb.local/tar1090`.

### 6. In AeroLookout eintragen

**Pro → Eigener Empfänger**, dann die Adresse, die `pruefen.sh` am Ende ausgibt, zum Beispiel
`http://192.168.43.50/tar1090/data/aircraft.json`. Auf **Testen** tippen. Probier zuerst
`http://adsb.local/tar1090/data/aircraft.json`: Diese Adresse bleibt gleich, auch wenn sich die Nummer ändert. Nicht jedes
Handy findet sie.

## Am Platz

- **Handy-Hotspot:** Trag im Imager den Hotspot als WLAN ein. Beim iPhone *Kompatibilität maximieren* einschalten (2,4 GHz).
  Ein weiteres WLAN fügst du später hinzu, auch wenn es gerade nicht in Reichweite ist:

  ```
  sudo nmcli connection add type wifi con-name hotspot ssid "NAME" \
    wifi-sec.key-mgmt wpa-psk wifi-sec.psk "PASSWORT"
  ```
- **IP-Adresse am Hotspot:** Manche Handys zeigen sie unter „Verbundene Geräte“, iPhones nicht. Nach einem Neustart des
  Handys kann sie sich ändern. Geht `adsb.local` nicht, hilft eine Netzwerk-Scanner-App. Am zuverlässigsten ist ein
  kleiner Reise-Router, der dem Pi immer dieselbe Adresse gibt.
- **Ausschalten:** erst `sudo poweroff`, dann den Strom trennen. Sonst kann die Speicherkarte Schaden nehmen.
- **Verstärkung:** `readsb` stellt sie selbst ein. Von Hand: `sudo readsb-gain 43.9`, zurück mit `sudo readsb-gain auto`.
- Mach den Pi **nicht** aus dem Internet erreichbar.

## Fehlersuche

| Problem | Lösung |
|---|---|
| `adsb.local` nicht gefunden | gleiches WLAN? Ein paar Minuten warten. IP-Adresse aus dem Router oder Hotspot nehmen |
| Kein SDR-Stick gefunden | richtige USB-Buchse, OTG-Adapter (nicht nur Ladekabel), anderer Stick-Steckplatz |
| Stick erkannt, aber nie Flugzeuge | `sudo bash einrichten.sh BREITE LAENGE` **mit eingestecktem Stick** noch einmal starten: Es erkennt den V4L und baut den passenden Treiber |
| rote LED neben der Antennenbuchse (V4/V4L) leuchtet | Auf der Antenne liegt Spannung. `einrichten.sh` noch einmal starten und den Pi neu starten; es sperrt den Kernel-Treiber, der sie einschaltet |
| wenige Flugzeuge | Antenne höher und freier, kurzes Kabel, weg von Metall |
| Unterspannung | Netzteil 5 V / 3 A, kurzes dickes Kabel |

## Entfernen

```
sudo systemctl disable --now readsb
sudo bash /usr/local/share/tar1090/uninstall.sh
```
