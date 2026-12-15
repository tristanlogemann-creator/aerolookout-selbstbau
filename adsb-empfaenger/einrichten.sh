#!/usr/bin/env bash
# Richtet auf einem Raspberry Pi den ADS-B-Empfaenger fuer AeroLookout ein:
# Treiber (falls noetig), readsb, die Weboberflaeche tar1090 und den Standort.
#
#   sudo bash einrichten.sh BREITE LAENGE        Beispiel: sudo bash einrichten.sh 52.3105 9.9640
#
# Das Skript laesst sich gefahrlos noch einmal starten. readsb und tar1090 kommen von wiedehopf
# (https://github.com/wiedehopf/adsb-scripts), dieses Skript ruft nur deren Installer auf.
set -euo pipefail

INSTALLER="https://github.com/wiedehopf/adsb-scripts/raw/master/readsb-install.sh"
RTLSDR="https://github.com/osmocom/rtl-sdr"

schritt() { printf '\n== %s\n' "$*"; }
fehler() { printf '\nFEHLER: %s\n' "$*" >&2; exit 1; }

zahl_im_bereich() { # Wert, Grenze
  [[ "$1" =~ ^-?[0-9]{1,3}(\.[0-9]+)?$ ]] && awk -v v="$1" -v g="$2" 'BEGIN { exit !(v >= -g && v <= g) }'
}

[ $# -eq 2 ] || fehler "Bitte Breite und Laenge angeben, zum Beispiel: sudo bash einrichten.sh 52.3105 9.9640"
zahl_im_bereich "$1" 90 || fehler "Breite '$1' ist ungueltig. Schreib sie mit Punkt, zum Beispiel 52.3105"
zahl_im_bereich "$2" 180 || fehler "Laenge '$2' ist ungueltig. Schreib sie mit Punkt, zum Beispiel 9.9640"
[ "$(id -u)" -eq 0 ] || fehler "Bitte mit sudo starten: sudo bash einrichten.sh $1 $2"
command -v apt-get >/dev/null || fehler "Dieses Skript braucht Raspberry Pi OS oder ein anderes Debian-System."
export DEBIAN_FRONTEND=noninteractive

schritt "1/5 Paketliste laden"
apt-get update -qq || fehler "Keine Verbindung zu den Paketservern. Hat der Pi Internet?"
apt-get install -y -qq adduser curl wget ca-certificates usbutils binutils librtlsdr0 librtlsdr-dev >/dev/null

# RTL-SDR Blog V4 und V4L brauchen einen Treiber, der sie kennt (im Treiber steht ihr Name).
schritt "2/5 Treiber pruefen"
gesucht="Blog V4"
if grep -qs "Blog V4L" /sys/bus/usb/devices/*/product; then
  gesucht="Blog V4L"
  echo "RTL-SDR Blog V4L erkannt."
fi
treiber_passt() {
  local lib
  lib=$(ldconfig -p | awk '/librtlsdr\.so/ && !p { p = $NF } END { print p }')
  [ -n "$lib" ] && grep -q "$gesucht" <(strings "$(readlink -f "$lib")")
}
if treiber_passt; then
  echo "Der installierte Treiber passt."
else
  echo "Der installierte Treiber ist zu alt ($gesucht). Ich baue den aktuellen (dauert einige Minuten)."
  apt-get install -y -qq git cmake build-essential pkg-config debhelper libusb-1.0-0-dev >/dev/null
  bau=$(mktemp -d)
  git clone -q --depth 1 "$RTLSDR" "$bau/rtl-sdr"
  (cd "$bau/rtl-sdr" && dpkg-buildpackage -b --no-sign >"$bau/bau.log" 2>&1) || fehler "Treiber-Bau fehlgeschlagen, siehe $bau/bau.log"
  apt-mark unhold librtlsdr0 librtlsdr-dev >/dev/null
  apt-get install -y -qq --allow-downgrades "$bau"/librtlsdr0_*.deb "$bau"/librtlsdr-dev_*.deb >/dev/null
  apt-mark hold librtlsdr0 librtlsdr-dev >/dev/null # sonst ueberschreibt ein Update den Treiber
  rm -rf "$bau"
  treiber_passt || fehler "Der neue Treiber passt nicht zum Stick ($gesucht)."
fi

# Der DVB-T-Treiber des Kernels wuerde den Stick belegen und kann beim V4/V4L Spannung auf die Antenne geben.
mkdir -p /etc/modprobe.d
printf 'blacklist dvb_usb_rtl28xxu\nblacklist rtl2832_sdr\nblacklist rtl2832\n' > /etc/modprobe.d/aerolookout-rtl-sdr.conf

schritt "3/5 readsb und tar1090 installieren (dauert auf einem Pi Zero 2 W einige Minuten)"
inst=$(mktemp)
wget -q -O "$inst" "$INSTALLER" || fehler "Der Installer laesst sich nicht laden. Hat der Pi Internet?"
bash "$inst" || fehler "Die Installation ist fehlgeschlagen. Die letzten Zeilen oben zeigen den Grund."
rm -f "$inst"
[ -x /usr/local/bin/readsb-set-location ] || fehler "readsb wurde nicht vollstaendig installiert."

schritt "4/5 Standort eintragen"
/usr/local/bin/readsb-set-location "$1" "$2" >/dev/null
grep -q -- "--lat $1 " /etc/default/readsb || fehler "Der Standort wurde nicht gespeichert."
echo "Standort: $1 $2"

schritt "5/5 Fertig"
lsusb | grep -qiE '0bda:28(32|38)' || echo "Hinweis: Es steckt kein SDR-Stick. Steck ihn ein, bevor du neu startest. Die Meldung \"readsb service didn't start\" oben kommt daher."
ip=$(hostname -I | awk '{ print $1 }')
cat <<EOF
Starte den Pi jetzt einmal neu:   sudo reboot
Pruefen nach dem Neustart:        bash pruefen.sh
Karte im Browser:                 http://$ip/tar1090
Adresse fuer AeroLookout:         http://$ip/tar1090/data/aircraft.json
EOF
