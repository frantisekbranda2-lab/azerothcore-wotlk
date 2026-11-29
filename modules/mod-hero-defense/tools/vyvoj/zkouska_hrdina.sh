#!/bin/bash
# Zkouska hrdiny: pripoji zkusebni postavu do hry, pusti vlnu, opakovane sesila kouzlo z prvniho
# tlacitka listy (startovni kouzlo hrdiny) na nejblizsiho nepritele a vypise, co klient videl:
# zasahy, poskozeni, kriticke zasahy, minuti a resisty, kolikrat kouzlo zacalo sesilani (kouzlo
# s dobou sesilani; okamzite zadne nema) a posledni chybovou hlasku (napr. chybejici munice).
#   zkouska_hrdina.sh [postava] [pocet seslani]      vychozi Hdvalecnik, 12 seslani po 2 s
# Postavy na zkusebnim uctu hdtest: Hdvalecnik (Melee), Hdlovec (Ranged).
# Vysledek je radek "HDTEST ..." (klient ho hlasi jako chybu Lua, at je videt ve vypisu).
export HD_CHAR=${1:-Hdvalecnik}
casts=${2:-12}
D=$(dirname "$0")
setup="lua:HDT = { n = 0, dmg = 0, crit = 0, miss = 0, res = 0, start = 0, ok = 0, last = '-', spell = '-', id = 0 }; local f = CreateFrame('Frame'); f:RegisterEvent('COMBAT_LOG_EVENT_UNFILTERED'); f:RegisterEvent('UI_ERROR_MESSAGE'); f:RegisterEvent('UNIT_SPELLCAST_START'); f:RegisterEvent('UNIT_SPELLCAST_SUCCEEDED'); f:SetScript('OnEvent', function(self, ev, ...) if ev == 'UI_ERROR_MESSAGE' then HDT.last = tostring(select(1, ...)) return end if ev == 'UNIT_SPELLCAST_START' then if select(1, ...) == 'player' then HDT.start = HDT.start + 1 end return end if ev == 'UNIT_SPELLCAST_SUCCEEDED' then if select(1, ...) == 'player' then HDT.ok = HDT.ok + 1 end return end local ts, sub, sg, sn, sf, dg, dn, df, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10 = ...; if sn ~= UnitName('player') then return end if sub == 'SPELL_DAMAGE' or sub == 'SPELL_PERIODIC_DAMAGE' or sub == 'RANGE_DAMAGE' then HDT.n = HDT.n + 1; HDT.dmg = HDT.dmg + (a4 or 0); HDT.spell = tostring(a2); if a10 then HDT.crit = HDT.crit + 1 end if a7 and a7 > 0 then HDT.res = HDT.res + 1 end elseif sub == 'SPELL_MISSED' or sub == 'RANGE_MISSED' then HDT.miss = HDT.miss + 1; HDT.last = 'minuti ' .. tostring(a4) end end)"
cast="lua:TargetNearestEnemy(); local t, slot, st, id = GetActionInfo(1); HDT.id = id or 0; if id then CastSpellByID(id) end"
report="lua:error('HDTEST ' .. UnitName('player') .. ' kouzlo ' .. HDT.id .. ' (' .. HDT.spell .. '): seslano ' .. HDT.ok .. ', se sesilanim ' .. HDT.start .. ', zasahu ' .. HDT.n .. ', kritickych ' .. HDT.crit .. ', minuti ' .. HDT.miss .. ', s resistem ' .. HDT.res .. ', poskozeni ' .. HDT.dmg .. ', posledni hlaska: ' .. HDT.last .. ', sila ' .. UnitPower('player'))"
cmds=("2:join" "4:start" "6:$setup" "8:P;0" "10:P;0" "14:DEV;wave" "20:.modify rage 1000" "21:.modify mana 5000" "22:.modify hp 30000")
t=26
for i in $(seq 1 $casts); do cmds+=("$t:$cast"); t=$((t + 2)); done
cmds+=("$((t + 2)):$report")
HD_CLIENT_LINES=6 HD_LOG_LINES=6 bash "$D/zkouska.sh" hrdina $((t + 22)) "${cmds[@]}" 2>&1 | cut -c1-420
