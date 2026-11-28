#!/bin/bash
# Zkusebni beh klienta proti mistnimu WotLK serveru: prihlasi Hdtester, volitelne posle GM prikaz
# a Lua, udela snimek a skonci.
#   probe.sh <jmeno> [promenna=hodnota ...]
# Napr.: probe.sh hrad WOW_PROBE_CHAT=".go xyz -6166 -3700 -57 1" WOW_LIVE_SHOT_AT=28 WOW_PROBE_EXIT_AT=36
name=$1; shift
W=/e/Git_projects/HeroDefenseWotlk
cd $W/benilla-wotlk || exit 1
# Server musi poslouchat.
for i in $(seq 1 40); do
  (exec 3<>/dev/tcp/127.0.0.1/8085) 2>/dev/null && break
  sleep 2
done
export WOW_INSTALL='E:\Git_projects\World.of.Warcraft.3.3.5a' WOW_HOST=localhost:3724 WOW_USER=hdtest WOW_PASS=hdtest \
       WOW_CHAR=Hdtester WOW_UNATTENDED=1 WOW_NOSOUND=1 WOW_ALLOW_ACCOUNT=1
L=$W/snimky/$name.log; rm -f "$W/snimky/$name.png"
env WOW_LIVE_SHOT="E:/Git_projects/HeroDefenseWotlk/snimky/$name.png" "$@" cargo run -q -p benilla > "$L" 2>&1
echo "klient rc=$?"
sed -E 's/\x1b\[[0-9;]*m//g' "$L" | grep -aiE "in world as|server says|live-shot: writing|panicked|probe-chat|probe-lua|lua error|runtime error" | sed -E 's/^[0-9T:.Z-]+ +INFO +//' | cut -c1-210 | head -${LINES_MAX:-14}
echo "== server: Errors.log $(wc -l < $W/server/logs/Errors.log) radku"
sed -n '10,$p' $W/server/logs/Errors.log | cut -c1-220 | sort | uniq -c | sort -rn | head -12
[ -f $W/server/logs/HeroDefense.log ] && { echo "== HeroDefense.log"; tail -6 $W/server/logs/HeroDefense.log | cut -c1-200; }
grep -a "HeroDefense" $W/server/logs/Server.log | tail -6 | cut -c1-220
