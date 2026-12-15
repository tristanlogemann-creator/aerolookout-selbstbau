#!/usr/bin/env bash
# Prueft den ADS-B-Empfaenger Schritt fuer Schritt und sagt bei Problemen, was zu tun ist.
#   bash pruefen.sh
set -uo pipefail

probleme=0
gut() { printf '[ ok ] %s\n' "$*"; }
schlecht() { printf '[FEHLT] %s\n        -> %s\n' "$1" "$2"; probleme=$((probleme + 1)); }
hinweis() { printf '[ ?? ] %s\n' "$*"; }

# 1. Steckt der Stick? (0bda:2832 und 0bda:2838 sind die Kennungen der RTL-SDR-Sticks)
if lsusb 2>/dev/null | grep -qiE '0bda:28(32|38)'; then stick=1; gut "SDR-Stick erkannt"
else stick=0; schlecht "Kein SDR-Stick gefunden" "Stick und OTG-Adapter neu einstecken. Beim Pi Zero die Buchse 'USB' nehmen, nicht 'PWR IN'."; fi

# 2. Reicht der Strom? Das Kommando gibt es nur auf dem Raspberry Pi.
if command -v vcgencmd >/dev/null; then
  wert=$(vcgencmd get_throttled 2>/dev/null | cut -d= -f2)
  if ! [[ "$wert" =~ ^0x[0-9a-fA-F]+$ ]]; then hinweis "Stromversorgung laesst sich nicht abfragen"
  elif (( (wert & 0x10001) == 0 )); then gut "Stromversorgung in Ordnung"
  else schlecht "Unterspannung gemeldet ($wert)" "Staerkeres Netzteil (5 V / 3 A), bessere Powerbank oder kuerzeres Kabel."; fi
fi

# 3. Laeuft der Empfaenger-Dienst?
# Zweimal fragen: Bei einem Fehler startet der Dienst immer wieder neu und ist nur kurz aktiv.
laeuft=0
if systemctl is-active --quiet readsb && sleep 3 && systemctl is-active --quiet readsb; then laeuft=1; fi
if [ "$laeuft" -eq 1 ]; then gut "readsb laeuft"
elif [ "$stick" -eq 0 ]; then hinweis "readsb wartet auf den SDR-Stick"
else schlecht "readsb laeuft nicht" "sudo systemctl restart readsb, Meldungen ansehen mit: journalctl -u readsb -n 20"; fi

# 4. Standort eingetragen?
if grep -qE -- '--lat -?[0-9.]+' /etc/default/readsb 2>/dev/null; then gut "Standort eingetragen"
else schlecht "Kein Standort eingetragen" "sudo readsb-set-location BREITE LAENGE"; fi

# 5. Liefert die Weboberflaeche die Daten, und sind sie frisch?
json=$(wget -q -T 5 -O - http://localhost/tar1090/data/aircraft.json 2>/dev/null)
if [ "$laeuft" -eq 0 ]; then hinweis "Flugdaten gibt es erst, wenn readsb laeuft"
elif [ -z "$json" ]; then
  schlecht "tar1090 antwortet nicht" "sudo apt install -y lighttpd, danach einrichten.sh noch einmal starten."
else
  jetzt=$(grep -oE '"now" ?: ?[0-9]+' <<<"$json" | grep -oE '[0-9]+$')
  alter=$(( $(date +%s) - ${jetzt:-0} ))
  if [ "$alter" -le 15 ]; then gut "Daten sind frisch"
  else schlecht "Daten sind $alter Sekunden alt" "sudo systemctl restart readsb"; fi
  alle=$(grep -oE '"hex" ?:' <<<"$json" | wc -l)
  position=$(grep -oE '"lat" ?:' <<<"$json" | wc -l)
  if [ "$alle" -gt 0 ]; then gut "$alle Flugzeuge empfangen, davon $position mit Position"
  else hinweis "Noch kein Flugzeug. Ein paar Minuten warten, Antenne fest anschrauben und hoeher stellen."; fi
fi

ip=$(hostname -I | awk '{ print $1 }')
echo
if [ "$probleme" -eq 0 ]; then echo "Alles bereit. Adresse fuer AeroLookout (Pro > Eigener Empfaenger):"
else echo "$probleme Problem(e) gefunden. Danach gilt fuer AeroLookout diese Adresse:"; fi
echo "  http://$ip/tar1090/data/aircraft.json"
[ "$probleme" -eq 0 ]
