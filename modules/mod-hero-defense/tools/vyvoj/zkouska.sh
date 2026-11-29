#!/bin/bash
# Zkouska hry bez addonu: prihlasi zkusebni postavu u hradu, posle prikazy addonu Hero Defense
# (napr. "join", "start", vyvojarske "DEV;wave"; radek zacinajici teckou je GM prikaz do chatu,
# radek "lua:<kod>" spusti kod v klientovi, v kodu jen jednoduche uvozovky)
# a vypise, co se stalo v logach serveru.
#   zkouska.sh <jmeno> <vterin> "<cas>:<prikaz>" ["<cas>:<prikaz>" ...]
# Napr.: zkouska.sh vlna 75 "2:DEV;arenas;1" "4:DEV;wave"
#
# Okno klienta je skryte (WOW_PROBE_PARK=hidden; HD_PARK=off nebo corner ho ukaze). HD_SHOT_AT=<vterina> udela snimek do
# snimky/zkouska_<jmeno>.png; HD_SHOT_COUNT a HD_SHOT_EVERY
# udelaji serii. HD_CHAR = jmeno postavy (vychozi Hdvalecnik), HD_ENV = dalsi promenne klienta.
name=$1; secs=$2; shift 2
W=/e/Git_projects/HeroDefenseWotlk
cd $W/benilla-wotlk || exit 1
for i in $(seq 1 40); do (exec 3<>/dev/tcp/127.0.0.1/8085) 2>/dev/null && break; sleep 2; done
cmds=""
for c in "$@"; do cmds="$cmds{${c%%:*}, \"${c#*:}\"}, "; done
LUA="local me = UnitName(\"player\"); local f = CreateFrame(\"Frame\"); local t, step = 0, 0; local cmds = { $cmds }; f:SetScript(\"OnUpdate\", function(self, e) t = t + e; local c = cmds[step + 1]; if c and t > c[1] then step = step + 1; if string.sub(c[2], 1, 1) == \".\" then SendChatMessage(c[2], \"SAY\") elseif string.sub(c[2], 1, 4) == \"lua:\" then local run = loadstring(string.sub(c[2], 5)); if run then run() end else SendAddonMessage(\"HD\", c[2], \"WHISPER\", me) end end end)"
shot=(WOW_PROBE_PARK=${HD_PARK:-hidden})
# Modely hry (hrad, veze) ze slozky modulu; bez toho je klient hleda vedle sveho exe a hrad chybi.
shot+=(HD_ASSETS="E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/assets")
if [ -n "$HD_SHOT_AT" ]; then
  rm -f $W/snimky/zkouska_$name*.png
  shot+=(WOW_LIVE_SHOT="E:/Git_projects/HeroDefenseWotlk/snimky/zkouska_$name.png" WOW_LIVE_SHOT_AT=$HD_SHOT_AT)
  [ -n "$HD_SHOT_COUNT" ] && shot+=(WOW_LIVE_SHOT_COUNT=$HD_SHOT_COUNT WOW_LIVE_SHOT_EVERY=${HD_SHOT_EVERY:-5})
fi
errs_before=$(wc -l < $W/server/logs/Errors.log 2>/dev/null || echo 0)
L=$W/snimky/zkouska_$name.log
env WOW_INSTALL='E:\Git_projects\World.of.Warcraft.3.3.5a' WOW_HOST=localhost:3724 WOW_USER=hdtest WOW_PASS=hdtest \
  WOW_CHAR=${HD_CHAR:-Hdvalecnik} WOW_UNATTENDED=1 WOW_NOSOUND=1 WOW_ALLOW_ACCOUNT=1 "${shot[@]}" $HD_ENV \
  WOW_PROBE_LUA="$LUA" WOW_PROBE_LUA_AT=8 WOW_PROBE_EXIT_AT=$secs cargo run -q -p benilla > "$L" 2>&1
echo "klient rc=$?"
sed -E 's/\x1b\[[0-9;]*m//g' "$L" | grep -aiE "in world as|server says|lua error|runtime error|No windows|probe-exit|panicked|disconnect|live-shot: writing" | cut -c29-200 | sort | uniq -c | sort -rn | head -${HD_CLIENT_LINES:-12}
echo "== server bezi: $(tasklist //fi "imagename eq worldserver.exe" 2>/dev/null | grep -c worldserver)"
echo "== Server.log (Hero Defense)"; grep -a "HeroDefense\|HD zatez" $W/server/logs/Server.log | tail -${HD_LOG_LINES:-14} | cut -c1-210
echo "== Errors.log: nove radky"; sed -n "$((errs_before + 1)),\$p" $W/server/logs/Errors.log | sed -E 's/[0-9]{4,}/N/g' | sort | uniq -c | sort -rn | head -12 | cut -c1-230
[ -f $W/server/logs/HeroDefense.log ] && { echo "== HeroDefense.log"; tail -${HD_LOG_LINES:-14} $W/server/logs/HeroDefense.log | cut -c1-210; }
