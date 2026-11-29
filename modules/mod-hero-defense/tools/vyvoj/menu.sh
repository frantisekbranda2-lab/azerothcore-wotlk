#!/bin/bash
# Snimek menu (glue) klienta: prihlasovaci obrazovka, vyber a tvorba hrdiny.
#   menu.sh <jmeno> <cas snimku> [lua] [promenna=hodnota ...]
# Bez WOW_USER/WOW_PASS zustane klient na prihlaseni; s nimi (a bez WOW_CHAR) na vyberu hrdiny.
# <lua> je kus kodu spusteny v menu 2 s pred snimkem (napr. 'SetGlueScreen("charcreate")').
# Snimek: snimky/menu_<jmeno>.png, log: snimky/menu_<jmeno>.log. Chyby Lua vypise.
#   menu.sh login 12
#   menu.sh vyber 16 "" WOW_USER=hdtest WOW_PASS=hdtest
#   menu.sh tvorba 18 'SetGlueScreen("charcreate")' WOW_USER=hdtest WOW_PASS=hdtest
name=$1; at=$2; lua=${3:-local a = 1}; shift 2; [ $# -gt 0 ] && shift
W=/e/Git_projects/HeroDefenseWotlk
cd $W/benilla-wotlk || exit 1
L=$W/snimky/menu_$name.log; rm -f "$W/snimky/menu_$name.png"
# WOW_LIVE_SHOT_AT: beh, ktery foti, dostane okno v plne velikosti (jinak 640x360).
vars=(WOW_INSTALL='E:\Git_projects\World.of.Warcraft.3.3.5a' WOW_HOST=localhost:3724 WOW_UNATTENDED=1 WOW_NOSOUND=1)
vars+=(WOW_ALLOW_ACCOUNT=1 HD_ASSETS="E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/assets")
vars+=(WOW_PROBE_GLUE_LUA="$lua" WOW_PROBE_GLUE_LUA_AT=$((at - 2)) WOW_PROBE_GLUE_SHOT_AFTER=2)
vars+=(WOW_PROBE_GLUE_SHOT="E:/Git_projects/HeroDefenseWotlk/snimky/menu_$name.png" WOW_PROBE_EXIT_AT=$((at + 3)))
vars+=(WOW_LIVE_SHOT_AT=99999 WOW_PROBE_PARK=${HD_PARK:-hidden})
env "${vars[@]}" "$@" cargo run -q -p benilla > "$L" 2>&1
echo "klient rc=$?"
sed -E 's/\x1b\[[0-9;]*m//g' "$L" | grep -aiE "hero defense|lua error|runtime error|ui_script|probe-glue|panicked|attempt to|nil value" \
  | grep -av "GlueXML/\|new VM\|emote tokens\|GlobalStrings\|\.lua ran" | cut -c29-260 | sort | uniq -c | sort -rn | head -${HD_CLIENT_LINES:-25}
