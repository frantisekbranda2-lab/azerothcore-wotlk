#!/usr/bin/env bash
# Hero Defense na Linuxu: certifikat Let's Encrypt k domene, aby prohlizec pred strankou nevaroval,
# a presun stranky na port 443 (adresa pak nema cislo portu). Pousti se jako root:
#   bash certifikat.sh <domena>
# Predpoklad: zaznam A domeny vede na tento pocitac. Port 80 je otevreny jen po dobu vydani a obnovy
# (overeni Let's Encrypt), obnovu dela sam certbot (certbot.timer). Pustit znovu neskodi: platny
# certifikat se necha byt. Ucet u Let's Encrypt je bez e-mailu, takze upozorneni na konec platnosti
# nechodi; kdo je chce, nahradi --register-unsafely-without-email za --email <adresa>.
set -eu
HD="${HD_KOREN:-/srv/hd}"
NAST="$HD/nastaveni"
DOMENA="${1:-}"
[ "$(id -u)" = 0 ] || { echo "Pust jako root."; exit 1; }
[ -n "$DOMENA" ] || { echo "Pouziti: bash certifikat.sh <domena>"; exit 1; }
[ -f "$NAST" ] || { echo "Chybi $NAST, nejdriv instalace.sh."; exit 1; }

nastaveni() { sed -n "s/^$1=\"\(.*\)\"\$/\1/p" "$NAST" | tail -n 1; }
nastav() {
    if grep -q "^$1=" "$NAST"; then
        sed -i "s|^$1=.*|$1=\"$2\"|" "$NAST"
    else
        echo "$1=\"$2\"" >> "$NAST"
    fi
}

command -v certbot > /dev/null || DEBIAN_FRONTEND=noninteractive apt-get -y -q install certbot > /dev/null

# Po kazde obnove: kopie certifikatu pro server stranky (bezi jako hd) a jeho restart.
install -d -m 755 /etc/letsencrypt/renewal-hooks/deploy
cat > /etc/letsencrypt/renewal-hooks/deploy/hd-web.sh << HOOK
#!/usr/bin/env bash
# Hero Defense: novy certifikat zkopiruje serveru stranky a pusti ho znovu (odpoji hrace v prohlizeci).
set -e
CIL="$HD/web_stav/cert"
install -d -m 700 -o hd -g hd "\$CIL"
install -m 644 -o hd -g hd "\$RENEWED_LINEAGE/fullchain.pem" "\$CIL/fullchain.pem"
install -m 600 -o hd -g hd "\$RENEWED_LINEAGE/privkey.pem" "\$CIL/privkey.pem"
systemctl is-active -q hd-web && systemctl restart hd-web || true
HOOK
chmod 755 /etc/letsencrypt/renewal-hooks/deploy/hd-web.sh

certbot certonly --standalone -d "$DOMENA" --non-interactive --agree-tos --keep-until-expiring \
    --register-unsafely-without-email \
    --pre-hook "ufw allow 80/tcp" --post-hook "ufw delete allow 80/tcp"

# Stranka na port 443: povolene adresy ve firewallu prepsat ze stareho portu.
STARY="$(nastaveni HDW_WEB_PORT)"
if [ "${STARY:-8443}" != 443 ]; then
    for adresa in $(nastaveni HDW_WEB_ALLOW); do
        ufw delete allow from "$adresa" to any port "${STARY:-8443}" proto tcp > /dev/null 2>&1 || true
        ufw allow from "$adresa" to any port 443 proto tcp comment 'HD stranka' > /dev/null
    done
fi
nastav HDW_WEB_PORT 443
nastav HDW_WEB_CERT "$HD/web_stav/cert/fullchain.pem"
nastav HDW_WEB_KEY "$HD/web_stav/cert/privkey.pem"

# Prvni vydani kopii samo neudela (certbot ji pousti az pri obnove), proto ted.
RENEWED_LINEAGE="/etc/letsencrypt/live/$DOMENA" bash /etc/letsencrypt/renewal-hooks/deploy/hd-web.sh
openssl x509 -in "$HD/web_stav/cert/fullchain.pem" -noout -subject -enddate
echo "Stranka: https://$DOMENA/ (jen z adres pridanych pres hd povolit)"
