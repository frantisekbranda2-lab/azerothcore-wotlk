#!/usr/bin/env bash
# Hero Defense: soubory terenu pro mapu instance 900 (hd_29_mapa_instance.sql). Server je hleda
# podle cisla mapy; mapa 900 je vyrez Kalimdoru kolem hradu, takze staci zkopirovat dlazdice mapy 1.
#   mapa_instance.sh <slozka dat serveru>      (ta s podslozkami maps, vmaps, mmaps)
# Kopiruje dlazdice s obema indexy 36 az 46 (oblast hry HD_REGION_* s rezervou) a hlavicky
# 001.vmtree a 001.mmap. Bezi opakovane: existujici soubory prepise. Po novem vytezeni map pustit znovu.
set -u
D="${1:?Pouziti: mapa_instance.sh <slozka dat serveru>}"
MIN=36; MAX=46
n=0
kopie() { cp -f "$1" "$2" && n=$((n + 1)); }
for f in "$D"/maps/001????.map; do
    [ -e "$f" ] || continue
    b="$(basename "$f")"; a="${b:3:2}"; c="${b:5:2}"
    [ "$((10#$a))" -ge $MIN ] && [ "$((10#$a))" -le $MAX ] && [ "$((10#$c))" -ge $MIN ] && [ "$((10#$c))" -le $MAX ] \
        && kopie "$f" "$D/maps/900${b:3}"
done
for f in "$D"/vmaps/001_??_??.vmtile; do
    [ -e "$f" ] || continue
    b="$(basename "$f")"; a="${b:4:2}"; c="${b:7:2}"
    [ "$((10#$a))" -ge $MIN ] && [ "$((10#$a))" -le $MAX ] && [ "$((10#$c))" -ge $MIN ] && [ "$((10#$c))" -le $MAX ] \
        && kopie "$f" "$D/vmaps/900${b:3}"
done
for f in "$D"/mmaps/001????.mmtile; do
    [ -e "$f" ] || continue
    b="$(basename "$f")"; a="${b:3:2}"; c="${b:5:2}"
    [ "$((10#$a))" -ge $MIN ] && [ "$((10#$a))" -le $MAX ] && [ "$((10#$c))" -ge $MIN ] && [ "$((10#$c))" -le $MAX ] \
        && kopie "$f" "$D/mmaps/900${b:3}"
done
[ -e "$D/vmaps/001.vmtree" ] && kopie "$D/vmaps/001.vmtree" "$D/vmaps/900.vmtree"
[ -e "$D/mmaps/001.mmap" ] && kopie "$D/mmaps/001.mmap" "$D/mmaps/900.mmap"
echo "mapa 900: zkopirovano $n souboru ($(du -ch "$D"/maps/900* "$D"/vmaps/900* "$D"/mmaps/900* 2> /dev/null | tail -n 1 | cut -f1))"
