#!/usr/bin/env bash
# Hero Defense na Linuxu: nainstaluje prikaz hd, sluzby a vychozi nastaveni. Pousti se jako root
# po prvnim prekladu a po kazde aktualizaci (dela to "hd aktualizovat"); nic hotoveho neprepise:
# nastaveni stranky a konfigurace serveru vzniknou jen tehdy, kdyz jeste nejsou.
# Predpoklada /srv/hd (zdrojaky, build a server podle CTI_ME.md) a heslo databaze v /srv/hd/.db_heslo.
set -eu
HD="${HD_KOREN:-/srv/hd}"
ZDE="$(cd "$(dirname "$0")" && pwd)"
MODUL="$HD/azerothcore/modules/mod-hero-defense"
[ "$(id -u)" = 0 ] || { echo "Pust jako root."; exit 1; }

install -d -o hd -g hd "$HD/bin" "$HD/log" "$HD/web_stav" "$HD/server/logs" "$HD/server/data"
install -d -m 700 "$HD/zalohy"
install -m 755 "$ZDE/hd" /usr/local/bin/hd
install -m 755 -o hd -g hd "$ZDE/web_start.sh" "$HD/bin/web_start.sh"
for sluzba in hd-auth hd-world hd-web; do
    install -m 644 "$ZDE/$sluzba.service" "/etc/systemd/system/$sluzba.service"
done
systemctl daemon-reload
systemctl enable -q hd-auth hd-world hd-web

# Nastaveni stranky.
[ -f "$HD/nastaveni" ] || install -m 644 -o hd -g hd "$ZDE/nastaveni.vzor" "$HD/nastaveni"

# Konfigurace serveru z .dist: databaze s heslem, slozky dat a vypisu, jen tento pocitac
# (hraci v prohlizeci jdou pres server stranky; pro klienty na Windows BindIP 0.0.0.0 a firewall).
ETC="$HD/server/etc"
if [ -f "$ETC/worldserver.conf.dist" ] && [ -s "$HD/.db_heslo" ]; then
    HESLO="$(cat "$HD/.db_heslo")"
    for jmeno in authserver worldserver dbimport; do
        [ -f "$ETC/$jmeno.conf.dist" ] && [ ! -f "$ETC/$jmeno.conf" ] || continue
        sed -e "s|;acore;acore;|;acore;$HESLO;|" \
            -e "s|^DataDir *=.*|DataDir = \"$HD/server/data\"|" \
            -e "s|^LogsDir *=.*|LogsDir = \"$HD/server/logs\"|" \
            -e "s|^BindIP *=.*|BindIP = \"127.0.0.1\"|" \
            "$ETC/$jmeno.conf.dist" > "$ETC/$jmeno.conf"
        chown hd:hd "$ETC/$jmeno.conf"
        chmod 600 "$ETC/$jmeno.conf"
        echo "zalozeno $ETC/$jmeno.conf"
    done
fi

# Zvuky addonu nejsou v gitu (nahravaji se zvlast do /srv/hd/zvuky_addonu).
if [ -d "$HD/zvuky_addonu" ]; then
    install -d -o hd -g hd "$MODUL/addon/HeroDefense/Sounds"
    cp -n "$HD/zvuky_addonu/"*.wav "$MODUL/addon/HeroDefense/Sounds/" 2> /dev/null || true
    chown hd:hd "$MODUL/addon/HeroDefense/Sounds/"*.wav 2> /dev/null || true
fi

# Denni zaloha uctu a postav.
cat > /etc/cron.d/hd-zaloha << 'CRON'
# Hero Defense: denni zaloha uctu a postav (hd zaloha).
15 5 * * * root /usr/local/bin/hd zaloha > /dev/null 2>&1
CRON
echo "instalace hotova"
