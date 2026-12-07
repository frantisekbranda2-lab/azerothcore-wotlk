#!/usr/bin/env bash
# Spusti server stranky pro kamarady (klient Hero Defense v prohlizeci) na hostingu. Pousti ho
# sluzba hd-web; obdoba "Spustit web pro kamarady.bat". Nastaveni je v /srv/hd/nastaveni.
#  - Prihlaseni hernim uctem a HTTPS jsou vzdy zapnute.
#  - Klienty pousti jen z adres v HDW_WEB_ALLOW: server vydava data hry a nesmi byt verejny.
set -u
HD="${HD_KOREN:-/srv/hd}"
MODUL="$HD/azerothcore/modules/mod-hero-defense"
[ -f "$HD/nastaveni" ] && . "$HD/nastaveni"

ARGS=(--bind "0.0.0.0:${HDW_WEB_PORT:-8443}" --auth --tls --state "$HD/web_stav"
    --www "$HD/web/dist-hraci" --data "$HD/hra/Data" --upstream 127.0.0.1
    --hd-assets "$MODUL/assets" --hd-glue "$MODUL/glue" --addons "$MODUL/addon")
if [ -n "${HDW_WEB_CERT:-}" ]; then
    # Certifikat, kteremu prohlizece veri (napr. Let's Encrypt k domene).
    ARGS+=(--tls-cert "$HDW_WEB_CERT" --tls-key "$HDW_WEB_KEY")
else
    # Vlastni certifikat: do nej patri verejne adresy tohoto pocitace a pripadna dalsi jmena.
    for jmeno in $(ip -4 -o addr show scope global | awk '{print $4}' | cut -d/ -f1) ${HDW_WEB_JMENA:-}; do
        ARGS+=(--tls-name "$jmeno")
    done
fi
for adresa in ${HDW_WEB_ALLOW:-}; do
    ARGS+=(--allow "$adresa")
done
exec "$HD/benilla-wotlk-web/target/release/benilla-web-host" "${ARGS[@]}"
