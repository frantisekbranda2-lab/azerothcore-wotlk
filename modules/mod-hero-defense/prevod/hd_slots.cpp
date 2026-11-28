/*
 * Hero Defense - mista utocniku kolem cile (popis v hd_slots.h).
 */

#include "scriptPCH.h"
#include "MoveSpline.h"
#include "hd_enemy.h"
#include "hd_items.h"
#include "hd_game.h"
#include "hd_hero_spells.h"
#include "hd_spellbook.h"
#include "hd_boss.h"
#include "hd_slots.h"

using namespace HeroDefense;

namespace
{
    struct HdSlotOcc
    {
        uint64 who;
        uint32 seen;        // WorldTimer::getMSTime() posledniho obnoveni
        float angle, radius;
    };
    std::unordered_map<uint64, std::vector<HdSlotOcc>> s_hdSlots;    // cil -> utocnici
    uint32 s_hdSlotsPrune = 0;
}

HdPoint HeroDefense::HdClaimSlot(Unit* pTarget, Unit* pWho, float reach, bool melee)
{
    uint32 const now = WorldTimer::getMSTime();
    float const tx = pTarget->GetPositionX(), ty = pTarget->GetPositionY(), tz = pTarget->GetPositionZ();
    // Obcas pryc cile bez utocniku (padle, zmizele).
    if (WorldTimer::getMSTimeDiff(s_hdSlotsPrune, now) > 5000)
    {
        s_hdSlotsPrune = now;
        for (auto it = s_hdSlots.begin(); it != s_hdSlots.end();)
        {
            auto& occ = it->second;
            occ.erase(std::remove_if(occ.begin(), occ.end(), [now](HdSlotOcc const& o)
                { return WorldTimer::getMSTimeDiff(o.seen, now) > HD_SLOT_FORGET_MS; }), occ.end());
            it = occ.empty() ? s_hdSlots.erase(it) : std::next(it);
        }
    }

    std::vector<HdSlotOcc>& occ = s_hdSlots[pTarget->GetObjectGuid().GetRawValue()];
    uint64 const who = pWho->GetObjectGuid().GetRawValue();
    occ.erase(std::remove_if(occ.begin(), occ.end(), [now, who](HdSlotOcc const& o)
        { return o.who != who && WorldTimer::getMSTimeDiff(o.seen, now) > HD_SLOT_FORGET_MS; }), occ.end());
    for (HdSlotOcc& o : occ)
        if (o.who == who)
        {
            o.seen = now;
            return HdPoint(tx + o.radius * std::cos(o.angle), ty + o.radius * std::sin(o.angle), tz);
        }

    // Kruhy: zblizka dva v dosahu a jeden tesne za nim (cekani), na dalku na hranici dosahu
    // a jeden kousek bliz.
    std::vector<float> rings;
    if (melee)
    {
        float const r1 = std::max(1.2f, reach * 0.45f);
        float const r2 = std::max(r1 + 1.2f, reach - 0.7f);
        rings = { r1, r2, r2 + HD_SLOT_SPACING };
    }
    else
    {
        float const r1 = std::max(2.0f, reach - 0.5f);
        rings = { r1, std::max(1.5f, r1 - HD_SLOT_SPACING) };
    }
    float const approach = std::atan2(pWho->GetPositionY() - ty, pWho->GetPositionX() - tx);

    float bestAngle = approach, bestRadius = rings.front();
    bool found = false;
    for (size_t k = 0; k < rings.size() && !found; ++k)
    {
        float const r = rings[k];
        int const n = std::max(3, int(2.0f * float(M_PI) * r / HD_SLOT_SPACING));
        float const step = 2.0f * float(M_PI) / float(n);
        // Nejblizsi uhel k prichodu, pak stridave na obe strany.
        float const base = std::round(approach / step) * step + (k % 2 ? step * 0.5f : 0.0f);
        for (int i = 0; i < n && !found; ++i)
        {
            int const off = (i + 1) / 2 * (i % 2 ? 1 : -1);
            float const a = base + float(off) * step;
            float const px = r * std::cos(a), py = r * std::sin(a);
            bool free = true;
            for (HdSlotOcc const& o : occ)
            {
                float const dx = px - o.radius * std::cos(o.angle), dy = py - o.radius * std::sin(o.angle);
                if (dx * dx + dy * dy < HD_SLOT_SPACING * HD_SLOT_SPACING * 0.81f)
                {
                    free = false;
                    break;
                }
            }
            if (free)
            {
                bestAngle = a;
                bestRadius = r;
                found = true;
            }
        }
    }
    // Vse plne: misto u prichodu v prvnim kruhu (prekryti, lepsi nez stat opodal).
    occ.push_back({ who, now, bestAngle, bestRadius });
    return HdPoint(tx + bestRadius * std::cos(bestAngle), ty + bestRadius * std::sin(bestAngle), tz);
}
