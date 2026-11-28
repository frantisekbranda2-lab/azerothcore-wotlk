#!/bin/bash
# Zkouska kouzla hrdiny: pripoji zkusebni postavu do hry, pusti vlnu, nekolikrat sesle kouzlo na
# nejblizsiho nepritele a vypise, kolik zasahu a poskozeni klient videl v bojovem logu.
#   zkouska_kouzlo.sh [cislo kouzla] [postava]      vychozi 845 (Cleave, startovni kouzlo Melee)
# "P;0" dvakrat: vyber rasy stavby (prvni karta) a startovniho kouzla (prvni karta), bez nej hrdina kouzlo nema.
# Casy prikazu bezi od spusteni skriptu v klientovi (asi 8 s po startu), proto beh trva 64 s.
# Vysledek je radek "HDTEST ..." (klient ho hlasi jako chybu Lua, at je videt ve vypisu).
spell=${1:-845}
export HD_CHAR=${2:-Hdvalecnik}
D=$(dirname "$0")
setup="lua:HDT = { n = 0, dmg = 0, last = '-', spell = '-' }; local f = CreateFrame('Frame'); f:RegisterEvent('COMBAT_LOG_EVENT_UNFILTERED'); f:RegisterEvent('UI_ERROR_MESSAGE'); f:SetScript('OnEvent', function(self, ev, ...) if ev == 'UI_ERROR_MESSAGE' then HDT.last = tostring(select(1, ...)) return end local ts, sub, sg, sn, sf, dg, dn, df, a1, a2, a3, a4 = ...; if sn == UnitName('player') and (sub == 'SPELL_DAMAGE' or sub == 'SPELL_PERIODIC_DAMAGE' or sub == 'SWING_DAMAGE') then HDT.n = HDT.n + 1; if sub == 'SWING_DAMAGE' then HDT.dmg = HDT.dmg + (a1 or 0) else HDT.dmg = HDT.dmg + (a4 or 0); HDT.spell = tostring(a2) end end end)"
cast="lua:TargetNearestEnemy(); CastSpellByID($spell)"
report="lua:error('HDTEST kouzlo $spell: zasahu ' .. HDT.n .. ', poskozeni ' .. HDT.dmg .. ', v logu ' .. HDT.spell .. ', posledni hlaska: ' .. HDT.last .. ', cil ' .. tostring(UnitName('target')) .. ', sila ' .. UnitPower('player') .. ', zna kouzlo ' .. tostring(IsSpellKnown($spell)))"
HD_CLIENT_LINES=6 HD_LOG_LINES=8 HD_ENV="HD_ASSETS=E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/assets" \
  bash "$D/zkouska.sh" kouzlo 64 "2:join" "4:start" "6:$setup" "8:P;0" "10:P;0" "14:DEV;wave" "20:.modify rage 1000" \
  "24:$cast" "27:$cast" "30:$cast" "33:$cast" "36:$cast" "39:$cast" "45:$report" 2>&1 | cut -c1-330
