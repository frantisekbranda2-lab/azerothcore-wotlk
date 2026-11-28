// Preklad zdrojaku Hero Defense z rozhrani vmangos (WoW 1.12) na AzerothCore (3.3.5a).
//
//   node translate.js          prelozi vsechny soubory z ../../prevod do ../../src
//
// Jde jen o mechanicke nahrady (jmena metod, hlavicky, makra). Co nahradit nejde, opravuje se
// rucne v ../../src az po poslednim behu tohoto skriptu: dalsi beh by rucni opravy prepsal.
const fs = require('fs');
const path = require('path');

const SRC = path.join(__dirname, '..', '..', 'prevod');
const DST = path.join(__dirname, '..', '..', 'src');

// [vzor, nahrada]; plati pro vsechny soubory, v tomto poradi.
const RULES = [
    // ---- hlavicky ----
    [/#include "scriptPCH\.h"/g, '#include "hd_compat.h"'],
    [/#include "Database\/DatabaseEnv\.h"\r?\n/g, ''],
    [/#include "Config\/Config\.h"\r?\n/g, ''],
    [/#include "GridMap\.h"\r?\n/g, ''],
    [/#include "SpellModifier\.h"\r?\n/g, ''],

    // ---- skripty NPC ----
    [/\bm_creature\b/g, 'me'],
    [/void EnterEvadeMode\(\) override/g, 'void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override'],
    [/void EnterCombat\(Unit\*\) override/g, 'void JustEngagedWith(Unit*) override'],
    [/void DamageTaken\(Unit\*( \w+)?, uint32& damage\) override/g,
        'void DamageTaken(Unit*$1, uint32& damage, DamageEffectType, SpellSchoolMask) override'],
    [/void SpellHit\(SpellCaster\* (\w+), SpellEntry const\* (\w+)\) override/g,
        'void SpellHit(Unit* $1, SpellInfo const* $2) override'],
    [/void SummonedCreatureJustDied\(Creature\* (\w+)\) override/g,
        'void SummonedCreatureDies(Creature* $1, Unit*) override'],

    // ---- objekty ----
    [/\bGetObjectGuid\(\)/g, 'GetGUID()'],
    [/\bSpellCaster\b/g, 'Unit'],
    [/\bSpellEntry\b/g, 'SpellInfo'],
    [/\bGetSpellEntry\(/g, 'GetSpellInfo('],
    [/->GetClass\(\)/g, '->getClass()'],
    [/->GetRace\(\)/g, '->getRace()'],
    [/->GetPowerType\(\)/g, '->getPowerType()'],
    [/\bMonsterSay\(/g, 'Say('],
    [/\bMonsterYell\(/g, 'Yell('],
    [/WorldTimer::getMSTime\(\)/g, 'getMSTime()'],

    // ---- singletony ----
    [/\bsWorld\./g, 'sWorld->'],
    [/\bsObjectMgr\./g, 'sObjectMgr->'],
    [/\bsSpellMgr\./g, 'sSpellMgr->'],
    [/\bsConfig\.GetStringDefault\(/g, 'sConfigMgr->GetOption<std::string>('],

    // ---- log a chat ----
    [/sLog\.Out\(LOG_BASIC, LOG_LVL_ERROR, /g, 'HdLogErr('],
    [/sLog\.Out\(LOG_BASIC, LOG_LVL_(?:MINIMAL|DETAIL|BASIC), /g, 'HdLogInfo('],
    [/ChatHandler\((\w+)\)\.PSendSysMessage\(/g, 'HdSysMsg($1, '],
    [/ChatHandler\((\w+)\)\.SendSysMessage\(/g, 'HdSysText($1, '],

    // ---- databaze ----
    [/std::unique_ptr<QueryResult>/g, 'QueryResult'],
    [/\bWorldDatabase\.PQuery\(/g, 'HdWorldPQuery('],
    [/\bCharacterDatabase\.PQuery\(/g, 'HdCharPQuery('],
    [/\bCharacterDatabase\.PExecute\(/g, 'HdCharPExecute('],
    [/\bCharacterDatabase\.DirectPExecute\(/g, 'HdCharDirectPExecute('],
    [/\.GetUInt32\(\)/g, '.Get<uint32>()'],
    [/\.GetUInt8\(\)/g, '.Get<uint8>()'],
    [/\.GetUInt16\(\)/g, '.Get<uint16>()'],
    [/\.GetUInt64\(\)/g, '.Get<uint64>()'],
    [/\.GetInt32\(\)/g, '.Get<int32>()'],
    [/\.GetFloat\(\)/g, '.Get<float>()'],
    [/\.GetBool\(\)/g, '.Get<bool>()'],
    [/\.GetCppString\(\)/g, '.Get<std::string>()'],

    // ---- rozhovory ----
    [/(\w+)->ADD_GOSSIP_ITEM\(/g, 'AddGossipItemFor($1, '],
    [/(\w+)->SEND_GOSSIP_MENU\(/g, 'SendGossipMenuFor($1, '],
    [/(\w+)->CLOSE_GOSSIP_MENU\(\)/g, 'CloseGossipMenuFor($1)'],

    // ---- jmena metod, ktera se jen lisi ----
    [/\bGetGUIDLow\(\)/g, 'GetGUID().GetCounter()'],
    [/\bGetHealthPercent\(\)/g, 'GetHealthPct()'],
    [/\bGetItemPrototype\(/g, 'GetItemTemplate('],
    [/\bItemPrototype\b/g, 'ItemTemplate'],
    [/->GetProto\(\)/g, '->GetTemplate()'],
    [/\bGetCreatureInfo\(\)/g, 'GetCreatureTemplate()'],
    [/\bCreatureInfo\b/g, 'CreatureTemplate'],
    [/\bGetDistance2dToCenter\(/g, 'GetExactDist2d('],
    [/\bIsTemporarySummon\(\)/g, 'IsSummon()'],
    [/\bHandleEmote\(/g, 'HandleEmoteCommand('],
    [/\bGetSelectionGuid\(\)/g, 'GetTarget()'],
    [/\bIsTaxiFlying\(\)/g, 'IsInFlight()'],
    [/\bIsNonMeleeSpellCasted\(/g, 'IsNonMeleeSpellCast('],
    [/\bGetObjectBoundingRadius\(\)/g, 'GetObjectSize()'],
    [/\bSetCreatorGuid\(/g, 'SetCreatorGUID('],
    [/\bSetOwnerGuid\(/g, 'SetOwnerGUID('],
    [/\bGetDBTableGUIDLow\(\)/g, 'GetSpawnId()'],
    [/\bSetActiveObjectState\(/g, 'setActive('],
    [/->GetClassMask\(\)/g, '->getClassMask()'],
    [/->GetMasterPlayer\(\)/g, '->GetPlayer()'],
    [/\bMasterPlayer\b/g, 'Player'],
    [/\bgetSource\(\)/g, 'GetSource()'],
    [/\bSendObjectMessageToSet\(/g, 'SendMessageToSet('],
    [/\bsetUnitTarget\(/g, 'SetUnitTarget('],
    [/\bClearCreatureState\(CSTATE_REGEN_HEALTH\)/g, 'SetRegeneratingHealth(false)'],
    [/sWorld->getConfig\(CONFIG_UINT32_MAX_PLAYER_LEVEL\)/g, 'sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)'],
    [/\bMaNGOS::/g, 'Acore::'],
    [/\.GetString\(\)/g, '.Get<std::string>()'],
    [/\bWorldDatabase\.PExecute\(/g, 'HdWorldPExecute('],

    // ---- volani pres pomocne funkce z hd_compat.h (prijemce jako prvni parametr) ----
    [/((?:\w+(?:\(\))?->)*\w+(?:\(\))?)->GetPlayer\((?=[^)])/g, 'HdMapPlayer($1, '],
    [/((?:\w+(?:\(\))?->)*\w+(?:\(\))?)->GetUnit\(/g, 'HdMapUnit($1, '],
    [/(\w+)->SendSpellGo\(/g, 'HdSendSpellGo($1, '],
    [/(\w+)->DealDamage\(/g, 'Unit::DealDamage($1, '],
    [/(\w+)->DoKillUnit\(/g, 'Unit::Kill($1, '],
    [/(\w+)->IsSpellReady\(/g, 'HdSpellReady($1, '],
    [/(\w+)->RemoveSpellCooldown\(/g, 'HdResetCooldown($1, '],
    [/m_player\.RemoveSpellCooldown\(/g, 'HdResetCooldown(&m_player, '],
    [/(\w+)->ShortenSpellCooldown\(/g, 'HdShortenCooldown($1, '],
    [/(\w+)->RemoveAllCooldowns\(\)/g, 'HdResetAllCooldowns($1)'],
    [/(\w+)->LearnSpell\(([^,()]+), false\)/g, '$1->learnSpell($2)'],
    [/(\w+)->RemoveSpell\(([^,()]+), false, false\)/g, 'HdUnlearnSpell($1, $2)'],
    [/(\w+)->HandleStatModifier\(/g, 'HdStatModifier($1, '],
    [/(\w+)->GetModifierValue\(([^,()]+), TOTAL_PCT\)/g, '$1->GetPctModifierValue($2, TOTAL_PCT)'],
    [/(\w+)->HandleBaseModValue\((\w+), FLAT_MOD, /g, '$1->HandleBaseModFlatValue($2, '],
    [/(\w+)->SetCheatGod\(/g, 'HdSetCheatGod($1, '],

    // ---- kouzla: zaznam z DBC ----
    [/\bEFFECT_INDEX_([012])\b/g, 'EFFECT_$1'],
    [/\bMAX_EFFECT_INDEX\b/g, 'MAX_SPELL_EFFECTS'],
    [/\bSpellEffectIndex\b/g, 'SpellEffIndex'],
    [/->Effect\[([^\]]+)\]/g, '->Effects[$1].Effect'],
    [/->Effect(BasePoints|DieSides|Amplitude|ApplyAuraName|TriggerSpell|ChainTarget)\[([^\]]+)\]/g, '->Effects[$2].$1'],
    [/->CalculateSimpleValue\(([^)]+)\)/g, '->Effects[$1].CalcValue()'],
    [/->GetSpellSchoolMask\(\)/g, '->GetSchoolMask()'],
    [/->IsPassiveSpell\(\)/g, '->IsPassive()'],

    // ---- aury: vmangos ma SpellAuraHolder (cela aura) a Aura (jeden efekt),
    //      AzerothCore Aura (cela aura) a AuraEffect (jeden efekt) ----
    [/\bAura\b(?=\s*\*|\s+const\s*\*)/g, 'AuraEffect'],
    [/\bSpellAuraHolder\b/g, 'Aura'],
    [/\bGetSpellAuraHolderMap\(\)/g, 'GetOwnedAuras()'],
    [/\bGetSpellAuraHolder\(/g, 'GetAura('],
    [/->GetAura\(([^,()]+), (EFFECT_[012])\)/g, '->GetAuraEffect($1, $2)'],
    [/->GetAuraByEffectIndex\(/g, '->GetEffect('],
    [/->GetModifier\(\)->m_amount/g, '->GetAmount()'],
    [/->GetAuraMaxTicks\(\)/g, '->GetTotalTicks()'],
    [/->GetAuraTicks\(\)/g, '->GetTickNumber()'],
    [/->GetCasterGuid\(\)/g, '->GetCasterGUID()'],
    [/->GetAuraDuration\(\)/g, '->GetDuration()'],
    [/->GetAuraMaxDuration\(\)/g, '->GetMaxDuration()'],
    [/->SetAuraDuration\(/g, '->SetDuration('],
    [/->SetAuraMaxDuration\(/g, '->SetMaxDuration('],
    [/->UpdateAuraDuration\(\)/g, '->SetNeedClientUpdateForTargets()'],
    [/\bRemoveAurasByCasterSpell\(/g, 'RemoveAurasDueToSpell('],

    // ---- ostatni ----
    [/WorldTimer::getMSTimeDiff\(/g, 'getMSTimeDiff('],
    [/\bRoll\(/g, 'HdRoll('],
    [/CharacterDatabase\.escape_string\(/g, 'CharacterDatabase.EscapeString('],

    // ---- konstanty ----
    [/\bEMOTE_ONESHOT_SPELLCAST\b/g, 'EMOTE_ONESHOT_SPELL_CAST'],
    [/\bEMOTE_ONESHOT_ATTACKTHROWN\b/g, 'EMOTE_ONESHOT_ATTACK_THROWN'],
    [/\bUNIT_FLAG_IMMUNE_TO_PLAYER\b/g, 'UNIT_FLAG_IMMUNE_TO_PC'],
    [/\bUNIT_STATE_CAN_NOT_MOVE\b/g, 'UNIT_STATE_NOT_MOVE'],
    [/\bVICTIMSTATE_NORMAL\b/g, 'VICTIMSTATE_HIT'],
    [/\bMAX_GROUP_SIZE\b/g, 'MAXGROUPSIZE'],

    // ---- pohyb a vyvolani ----
    [/, MOVE_RUN_MODE\)/g, ')'],
    [/(TEMPSUMMON_\w+, [^,()]+), true\)/g, '$1)'],
];

let files = 0, changes = 0;
for (const name of fs.readdirSync(SRC)) {
    if (!/\.(cpp|h)$/.test(name)) continue;
    let text = fs.readFileSync(path.join(SRC, name), 'utf8');
    for (const [from, to] of RULES) {
        text = text.replace(from, (...m) => {
            changes++;
            // $1, $2... v nahrade
            return to.replace(/\$(\d)/g, (_, d) => m[Number(d)] === undefined ? '' : m[Number(d)]);
        });
    }
    fs.writeFileSync(path.join(DST, name), text);
    files++;
}
console.log(`prelozeno ${files} souboru, ${changes} nahrad`);
