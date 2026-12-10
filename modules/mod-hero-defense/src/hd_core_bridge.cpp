/*
 * Hero Defense - most mezi hacky hry (hd_core_hooks.h) a udalostmi AzerothCore.
 *
 * Ve vmangos volalo hacky primo upravene jadro. AzerothCore ma pro vetsinu z nich skriptove
 * udalosti, takze jadro neni potreba menit:
 *
 *   hacek                    udalost AzerothCore
 *   AddonCommand, Chat       PlayerScript::OnPlayerBeforeSendChatMessage (+ OnPlayerCanUseChat: prikaz
 *                            addonu se dal nikomu neposila)
 *   SpellCast, SpellCastAt   PlayerScript::OnPlayerSpellCast
 *   TeleportAllowed          PlayerScript::OnPlayerBeforeTeleport
 *   PlayerFaction            PlayerScript::OnPlayerUpdateFaction
 *   Repop                    PlayerScript::OnPlayerCanRepopAtGraveyard
 *   ItemUse                  PlayerScript::OnPlayerCanCastItemUseSpell
 *   DamageTaken              UnitScript::ModifySpellDamageTaken, ModifyMeleeDamage, ModifyPeriodicDamageAurasTick
 *   PeriodicTick             UnitScript::ModifyPeriodicDamageAurasTick
 *   SureHit (rany zbrani)    UnitScript::OnBeforeRollMeleeOutcomeAgainst (kouzla a glancing: jadro)
 *   BlockRepop               ServerScript::CanPacketReceive (CMSG_REPOP_REQUEST)
 *   NoAutoAttack             ServerScript::CanPacketReceive (CMSG_ATTACKSWING)
 *   VendorAllowed, VendorList  ServerScript::CanPacketReceive (CMSG_LIST_INVENTORY)
 *   VendorAllowed, VendorBuy   ServerScript::CanPacketReceive (CMSG_BUY_ITEM, CMSG_BUY_ITEM_IN_SLOT)
 *   CharEnum                 ServerScript::OnPacketSent (SMSG_CHAR_ENUM)
 *
 * Hacky, pro ktere AzerothCore udalost nema, vola primo jadro naseho forku (HeroDefenseHooks.h,
 * mista v Unit.cpp, Object.cpp a SpellAuraEffects.cpp):
 *   HeroSpellCrit, HeroCritBonusPct (sance a sila kritickeho zasahu hrdiny), SpellCoeff (koeficient
 *   sily kouzel), SureHit (utok na nepritele hry nemine), SpellDamage a SpellHitDamage (poskozeni
 *   kouzla po vypoctu a pred pohlcenim), MeleeHit (rana zbrani).
 *
 * Dalsi pravidla hry bez hacku: nastaveni serveru (HdWorldBridge::OnAfterConfigLoad) a tvorba
 * postavy jen pro 5 class hry (HdAccountBridge).
 */

#include "hd_compat.h"
#include "hd_defs.h"
#include "hd_feedback.h"
#include "hd_lobby.h"
#include "hd_status.h"
#include "hd_wiki.h"
#include "WorldSessionMgr.h"

// hd_spells.cpp
uint32 HdSpellOverridesChanged();
uint32 HdSpellOverridesExpected();

namespace
{
    // Prikaz addonu Hero Defense: radek chatu v jazyce LANG_ADDON, ktery zacina "HD<TAB>".
    bool IsHdAddonCommand(uint32 lang, std::string const& msg)
    {
        return lang == LANG_ADDON && msg.compare(0, 3, "HD\t") == 0;
    }

    class HdPlayerBridge : public PlayerScript
    {
    public:
        HdPlayerBridge() : PlayerScript("hd_player_bridge") {}

        void OnPlayerBeforeSendChatMessage(Player* pPlayer, uint32& /*type*/, uint32& lang, std::string& msg) override
        {
            if (!pPlayer)
                return;
            if (lang == LANG_ADDON)
            {
                if (HeroDefense_AddonCommand && IsHdAddonCommand(lang, msg))
                    HeroDefense_AddonCommand(pPlayer, msg.substr(3));
                return;
            }
            if (HeroDefense_Chat)
                HeroDefense_Chat(pPlayer, msg);
        }

        // Prikaz addonu je jen pro server: do skupiny, gildy ani septem se dal neposila.
        bool OnPlayerCanUseChat(Player*, uint32, uint32 lang, std::string& msg) override { return !IsHdAddonCommand(lang, msg); }
        bool OnPlayerCanUseChat(Player*, uint32, uint32 lang, std::string& msg, Player*) override { return !IsHdAddonCommand(lang, msg); }
        bool OnPlayerCanUseChat(Player*, uint32, uint32 lang, std::string& msg, Group*) override { return !IsHdAddonCommand(lang, msg); }
        bool OnPlayerCanUseChat(Player*, uint32, uint32 lang, std::string& msg, Guild*) override { return !IsHdAddonCommand(lang, msg); }
        bool OnPlayerCanUseChat(Player*, uint32, uint32 lang, std::string& msg, Channel*) override { return !IsHdAddonCommand(lang, msg); }

        void OnPlayerSpellCast(Player* pPlayer, Spell* pSpell, bool /*skipCheck*/) override
        {
            if (!pPlayer || !pSpell || pSpell->IsTriggered())
                return;
            SpellInfo const* pInfo = pSpell->GetSpellInfo();
            Unit* pTarget = pSpell->m_targets.GetUnitTarget();
            if (HeroDefense_SpellCast)
                HeroDefense_SpellCast(pPlayer, pInfo, pTarget);
            if (HeroDefense_SpellCastAt)
            {
                bool const hasDest = pSpell->m_targets.HasDst();
                WorldLocation const* pDest = hasDest ? pSpell->m_targets.GetDstPos() : nullptr;
                HeroDefense_SpellCastAt(pPlayer, pInfo, pTarget, pDest != nullptr,
                    pDest ? pDest->GetPositionX() : 0.0f, pDest ? pDest->GetPositionY() : 0.0f,
                    pDest ? pDest->GetPositionZ() : 0.0f);
            }
        }

        void OnPlayerLogin(Player* pPlayer) override
        {
            HdLobby::OnPlayerLogin(pPlayer);
        }

        bool OnPlayerBeforeTeleport(Player* pPlayer, uint32 mapId, float x, float y, float z, float /*o*/,
                                    uint32 /*options*/, Unit* /*target*/) override
        {
            return !HeroDefense_TeleportAllowed || HeroDefense_TeleportAllowed(pPlayer, mapId, x, y, z);
        }

        void OnPlayerUpdateFaction(Player* pPlayer) override
        {
            if (HeroDefense_PlayerFaction)
                if (uint32 const faction = HeroDefense_PlayerFaction(pPlayer))
                    pPlayer->SetFaction(faction);
        }

        bool OnPlayerCanRepopAtGraveyard(Player* pPlayer) override
        {
            // true = normalni presun na hrbitov; hra vraci true, kdyz oziveni resi sama.
            return !(HeroDefense_Repop && pPlayer && !pPlayer->IsAlive() && HeroDefense_Repop(pPlayer));
        }

        // Hra nemoc z oziveni (Resurrection Sickness, 15007) nedava, ani po oziveni u Spirit Healera.
        void OnPlayerResurrect(Player* /*pPlayer*/, float /*restorePercent*/, bool& applySickness) override
        {
            applySickness = false;
        }

        bool OnPlayerCanCastItemUseSpell(Player* pPlayer, Item* pItem, SpellCastTargets const& /*targets*/,
                                         uint8 /*castCount*/, uint32 /*glyphIndex*/) override
        {
            // false = kouzlo itemu se nesesle; hra vraci true, kdyz pouziti itemu vyridila (knizka kouzel).
            return !(HeroDefense_ItemUse && pPlayer && pItem && HeroDefense_ItemUse(pPlayer, pItem));
        }
    };

    class HdUnitBridge : public UnitScript
    {
    public:
        HdUnitBridge() : UnitScript("hd_unit_bridge") {}

        void ModifySpellDamageTaken(Unit* pTarget, Unit* pAttacker, int32& damage, SpellInfo const* pSpell) override
        {
            if (HeroDefense_DamageTaken && pTarget && damage > 0)
                damage = int32(float(damage) * HeroDefense_DamageTaken(pTarget, pAttacker,
                    pSpell ? uint32(pSpell->GetSchoolMask()) : uint32(SPELL_SCHOOL_MASK_NORMAL)));
        }

        void ModifyMeleeDamage(Unit* pTarget, Unit* pAttacker, uint32& damage) override
        {
            if (HeroDefense_DamageTaken && pTarget && damage)
                damage = uint32(float(damage) * HeroDefense_DamageTaken(pTarget, pAttacker, uint32(SPELL_SCHOOL_MASK_NORMAL)));
        }

        void ModifyPeriodicDamageAurasTick(Unit* pTarget, Unit* pAttacker, uint32& damage, SpellInfo const* pSpell) override
        {
            if (HeroDefense_DamageTaken && pTarget && damage)
                damage = uint32(float(damage) * HeroDefense_DamageTaken(pTarget, pAttacker,
                    pSpell ? uint32(pSpell->GetSchoolMask()) : uint32(SPELL_SCHOOL_MASK_NORMAL)));
            if (HeroDefense_PeriodicTick && pTarget && pSpell && damage)
                HeroDefense_PeriodicTick(pAttacker, pTarget, pSpell, damage);
        }

        // Rana zbrani do nepritele hry nemine a nepritel ji neodrazi ani nevykryje (SureHit). Kouzla
        // tuhle udalost nemaji, pro ne se pta primo jadro (HeroDefenseSureHit, docs/PREVOD.md).
        void OnBeforeRollMeleeOutcomeAgainst(Unit const* pAttacker, Unit const* pVictim, WeaponAttackType /*attType*/,
            int32& /*attackerMaxSkillValueForLevel*/, int32& /*victimMaxSkillValueForLevel*/, int32& /*attackerWeaponSkill*/,
            int32& /*victimDefenseSkill*/, int32& /*critChance*/, int32& missChance, int32& dodgeChance, int32& parryChance,
            int32& blockChance) override
        {
            if (HeroDefense_SureHit && pAttacker && pVictim && HeroDefense_SureHit(pAttacker, pVictim))
            {
                missChance = 0;
                dodgeChance = 0;
                parryChance = 0;
                blockChance = 0;
            }
        }
    };

    class HdServerBridge : public ServerScript
    {
    public:
        HdServerBridge() : ServerScript("hd_server_bridge") {}

        bool CanPacketReceive(WorldSession* pSession, WorldPacket const& packet) override
        {
            // Lobby (hd_lobby.h): prikaz z menu si bere modul cely, pred vstupem do sveta svaze
            // postavu s instanci jejiho lobby.
            if (pSession && packet.GetOpcode() == CMSG_DBLOOKUP)
            {
                std::string text;
                if (packet.size() <= 256)
                {
                    WorldPacket copy(packet);
                    copy >> text;
                }
                // Encyklopedie (hd_wiki.h) a feedback (hd_feedback.h) maji vlastni odpoved, vse
                // ostatni je lobby.
                if (text.compare(0, 2, "W;") == 0)
                    HdWiki::HandleMenu(pSession, text);
                else if (text.compare(0, 3, "FB;") == 0)
                    HdFeedback::HandleMenu(pSession, text);
                else
                    HdLobby::HandleMenu(pSession, text);
                return false;
            }
            if (pSession && packet.GetOpcode() == CMSG_PLAYER_LOGIN && packet.size() >= 8 && !pSession->GetPlayer()
                && !pSession->PlayerLoading())
            {
                WorldPacket copy(packet);
                uint64 guid = 0;
                copy >> guid;
                HdLobby::BeforeEnterWorld(pSession, guid);
                return true;
            }

            Player* pPlayer = pSession ? pSession->GetPlayer() : nullptr;
            if (!pPlayer || !pPlayer->IsInWorld())
                return true;

            switch (packet.GetOpcode())
            {
                case CMSG_REPOP_REQUEST:
                    // Hrdina v bezici hre zustane lezet, ozije na konci kola.
                    if (HeroDefense_BlockRepop && !pPlayer->IsAlive() && !pPlayer->HasPlayerFlag(PLAYER_FLAGS_GHOST)
                        && HeroDefense_BlockRepop(pPlayer))
                        return false;
                    break;
                case CMSG_SPIRIT_HEALER_ACTIVATE:
                    // Oziveni u Spirit Healera (potvrzeni jeho rozhovoru): ne pro hrdinu v bezici hre,
                    // ten ozije na konci kola (rozhovor mu ho ani nenabidne, GossipHello_hd_spirit_healer).
                    if (HeroDefense_BlockRepop && !pPlayer->IsAlive() && HeroDefense_BlockRepop(pPlayer))
                        return false;
                    break;
                case CMSG_ATTACKSWING:
                    // Hrdina normalnim utokem zbrani neutoci: klientovi se utok zase vypne.
                    if (HeroDefense_NoAutoAttack && HeroDefense_NoAutoAttack(pPlayer))
                    {
                        WorldPacket copy(packet);
                        ObjectGuid guid;
                        copy >> guid;
                        pPlayer->SendAttackSwingCancelAttack();
                        if (Unit* pEnemy = ObjectAccessor::GetUnit(*pPlayer, guid))
                            pPlayer->SendMeleeAttackStop(pEnemy);
                        return false;
                    }
                    break;
                case CMSG_LIST_INVENTORY:
                {
                    if (!HeroDefense_VendorAllowed && !HeroDefense_VendorList)
                        break;
                    WorldPacket copy(packet);
                    ObjectGuid guid;
                    copy >> guid;
                    Creature* pVendor = pPlayer->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_VENDOR);
                    if (!pVendor)
                        break;
                    if (HeroDefense_VendorAllowed && !HeroDefense_VendorAllowed(pPlayer, pVendor))
                        return false;
                    if (HeroDefense_VendorList && HeroDefense_VendorList(pPlayer, pVendor))
                        return false;   // nabidku poslala hra
                    break;
                }
                case CMSG_BUY_ITEM:
                case CMSG_BUY_ITEM_IN_SLOT:
                {
                    if (!HeroDefense_VendorAllowed && !HeroDefense_VendorBuy)
                        break;
                    WorldPacket copy(packet);
                    ObjectGuid guid;
                    uint32 item = 0;
                    copy >> guid >> item;
                    Creature* pVendor = pPlayer->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_VENDOR);
                    if (!pVendor)
                        break;
                    if (HeroDefense_VendorAllowed && !HeroDefense_VendorAllowed(pPlayer, pVendor))
                        return false;
                    // Misto v batohu vybere server (NULL_BAG), jako u nakupu pravym tlacitkem.
                    if (HeroDefense_VendorBuy && HeroDefense_VendorBuy(pPlayer, pVendor, item, NULL_BAG, NULL_SLOT))
                        return false;   // nakup vyridila hra
                    break;
                }
                default:
                    break;
            }
            return true;
        }

        void OnPacketSent(WorldSession* pSession, WorldPacket const& packet) override
        {
            // Hned za seznamem postav data pro menu klienta (statistiky hrdinu, zebricek).
            // Radky se odesilaji az po navratu z teto udalosti (m_sending brani zacykleni:
            // i ony prochazeji pres OnPacketSent).
            if (packet.GetOpcode() != SMSG_CHAR_ENUM || !HeroDefense_CharEnum || !pSession || m_sending)
                return;
            m_pending.push_back(pSession->GetAccountId());
        }

        // Odlozene radky menu: vola se z WorldScript nize jednou za tik.
        void Flush()
        {
            if (m_pending.empty())
                return;
            std::vector<uint32> accounts;
            accounts.swap(m_pending);
            m_sending = true;
            for (uint32 accountId : accounts)
                if (WorldSession* pSession = sWorldSessionMgr->FindSession(accountId))
                    if (HeroDefense_CharEnum)
                        HeroDefense_CharEnum(pSession);
            m_sending = false;
        }

    private:
        std::vector<uint32> m_pending;
        bool m_sending = false;
    };

    HdServerBridge* g_serverBridge = nullptr;

    // Tvorba postavy: jen 5 class hry, Melee (Warrior), Ranged (Hunter), Spell (Mage), DoT (Warlock)
    // a Shaman. Menu jine nenabizi; tohle je pojistka proti klientovi, ktery posle jinou.
    class HdAccountBridge : public AccountScript
    {
    public:
        HdAccountBridge() : AccountScript("hd_account_bridge") {}

        bool CanAccountCreateCharacter(uint32 /*accountId*/, uint8 /*charRace*/, uint8 charClass) override
        {
            return charClass == CLASS_WARRIOR || charClass == CLASS_HUNTER || charClass == CLASS_MAGE
                || charClass == CLASS_WARLOCK || charClass == CLASS_SHAMAN;
        }
    };

    class HdWorldBridge : public WorldScript
    {
    public:
        HdWorldBridge() : WorldScript("hd_world_bridge") {}

        // Warden je vypnuty bez ohledu na worldserver.conf (vychozi stav AzerothCore je zapnuto).
        // Kontroluje pamet a prostredi Lua puvodniho klienta; nas klient benilla-wotlk je jiny
        // program. Kontroly Lua 790 az 796 navic volaji metodu okna chatu GetMessageInfo, kterou
        // klient nema, a hrac mel par vterin po vstupu do sveta chybu Lua.
        void OnAfterConfigLoad(bool /*reload*/) override
        {
            sWorld->setBoolConfig(CONFIG_WARDEN_ENABLED, false);
            // Rage dava jen hra za utoky nepratel na hrdinu (HdHeroRage, hd_damage.cpp), ne vzorec
            // WoW za zpusobene a prijate poskozeni: ten by pri poskozeni hrdinu Hero Defense plnil rage
            // jedinou ranou. Mimo boj rage neubyva, hrdina si ji nese do dalsi vlny.
            sWorld->setRate(RATE_POWER_RAGE_INCOME, 0.0f);
            sWorld->setRate(RATE_POWER_RAGE_LOSS, 0.0f);
            // Uvodni film rasy (prulet startovni oblasti WoW) nova postava nevidi: zacina u hradu
            // a film by ji na pul minuty vzal ovladani i rozhrani.
            sWorld->setIntConfig(CONFIG_SKIP_CINEMATICS, 2);
            // Hrdinove Aliance a Hordy hraji spolu, bez ohledu na worldserver.conf (vychozi stav
            // AzerothCore frakce oddeluje): say, yell, septani i chat skupiny jdou v jazyce, kteremu
            // rozumi kazdy, a kanaly jsou spolecne. Jinak klient rec druhe frakce zkomoli a septani
            // server odmitne.
            sWorld->setBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_CHAT, true);
            sWorld->setBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_CHANNEL, true);
            sWorld->setBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP, true);
            // Kazda hra je nova instance (changelog 45): omezeni WoW na 5 novych instanci za hodinu
            // by hrace po pate hre nepustilo do dalsi.
            sWorld->setIntConfig(CONFIG_MAX_INSTANCES_PER_HOUR, 1000000);
            // Sepot (chat z okna Hraci) musi dojit i hraci s pravy spravce hry: jadro jim ho ve
            // vychozim stavu (GM.WhisperingTo = 2, posledni ulozeny stav) nedorucuje a odesilateli
            // napise, ze takovy hrac nehraje. 1 = pri kazdem prihlaseni sepot prijima.
            sWorld->setIntConfig(CONFIG_GM_WHISPERING_TO, 1);
        }

        // Spolecny svet u hradu neni (changelog 45): mapa hradu je instance, kterou jadro nahraje
        // s prvnim hracem lobby.
        void OnStartup() override
        {
            // Kontrola uprav kouzel (hd_spells.cpp): mene nez cekany pocet = nektery nosic v Spell.dbc
            // serveru chybi (jina verze dat) a jeho kouzlo stavby nebo aura nebude fungovat.
            uint32 const changed = HdSpellOverridesChanged();
            uint32 const expected = HdSpellOverridesExpected();
            if (changed == expected)
                HdLogInfo("HeroDefense: upraveno %u kouzel (stavba jednotek, vizualni aury, kouzla hrdinu).", changed);
            else
                HdLogErr("HeroDefense: upraveno jen %u z %u kouzel, nektery nosic v Spell.dbc chybi.", changed, expected);
        }

        void OnUpdate(uint32 diff) override
        {
            if (g_serverBridge)
                g_serverBridge->Flush();
            HdLobby::Update(diff);
            HdStatus::Update(diff);
        }
    };
}

void AddSC_hd_core_bridge()
{
    new HdPlayerBridge();
    new HdUnitBridge();
    g_serverBridge = new HdServerBridge();
    new HdAccountBridge();
    new HdWorldBridge();
}
