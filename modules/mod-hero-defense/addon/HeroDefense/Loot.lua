-- Hero Defense: korist pred vylootovanim (okno lootu a hodu Need / Greed / Pass).
--
-- Modifikatory itemu (uroven a bonusy) server hodi uz pri vzniku koristi (HdItems::PreRoll: mrtvola,
-- truhla, boss) a posle je: LR;nazev itemu;id,id... (id enchantu: 39000 + uroven, 40000 + typ x 1000
-- + hodnota, texty v ItemAffixes.lua). Popisek v okne lootu a hodu je pripoji, kus je dostane stejne.
-- Drive je kus dostal az v batohu, takze popisek pri hodu ukazoval jen zaklad itemu.
-- Cerny trh: popisek kusu v okne obchodu stejne (MR;radek;id,id..., koupeny kus je dostane stejne).
-- Nova nabidka Cerneho trhu za goldy (changelog 120): server posle pred seznamem MF;cena v goldech, okno
-- obchodu pak ma tlacitko "Nova nabidka (cena)". Klik posle "MF", server strhne goldy a posle novy seznam.
--
-- Okna hodu (GroupLootFrame1 az 4) stoji nad panelem jednotek a tlacitkem "Nove kouzlo", ne pres ne.

local affixes = {}      -- nazev itemu -> { id, ... }
-- Cerny trh (obchodnik v arene, changelog 77): modifikatory kusu v nabidce podle radku okna obchodu.
-- Server (HdGame::MarketList) je posle pred seznamem: MR;0 smaze, MR;radek;id,id...
local market = {}       -- radek okna obchodu (od 1) -> { id, ... }

local function AddIds(tip, ids)
    if not ids then
        return
    end
    for i = 1, table.getn(ids) do
        local id = ids[i]
        if id >= HD_ENCHANT_AFFIX then
            local kind = math.floor((id - HD_ENCHANT_AFFIX) / 1000)
            local value = id - HD_ENCHANT_AFFIX - kind * 1000
            local text = HD_AFFIX_TEXTS[kind]
            if text then
                tip:AddLine((string.gsub(text, "%%d", tostring(value))), 0, 1, 0)
            end
        elseif id >= HD_ENCHANT_TIER then
            tip:AddLine("Uroven predmetu " .. (id - HD_ENCHANT_TIER), 0, 0.44, 0.87)
        end
    end
    tip:Show()
end

local function AddAffixes(tip, name)
    AddIds(tip, name and affixes[name])
end

local origRoll = GameTooltip.SetLootRollItem
if origRoll then
    GameTooltip.SetLootRollItem = function(self, id)
        origRoll(self, id)
        local _, name = GetLootRollItemInfo(id)
        AddAffixes(self, name)
    end
end

local origLoot = GameTooltip.SetLootItem
if origLoot then
    GameTooltip.SetLootItem = function(self, slot)
        origLoot(self, slot)
        local _, name = GetLootSlotInfo(slot)
        AddAffixes(self, name)
    end
end

local origMerchant = GameTooltip.SetMerchantItem
if origMerchant then
    GameTooltip.SetMerchantItem = function(self, index)
        origMerchant(self, index)
        AddIds(self, index and market[index])
    end
end

-- Nova nabidka Cerneho trhu: tlacitko v hlavicce okna obchodu, jen u obchodnika hracovy areny (MF ze
-- serveru tesne pred seznamem; jiny obchodnik ho neposle a tlacitko zmizi).
local MARKET_FRESH = 3      -- s: jak stara zprava MF jeste patri k oknu, ktere se prave otevira
local marketAt, marketPrice = nil, 0
local refresh
local function UpdateRefresh(opening)
    if not MerchantFrame then
        return
    end
    if not refresh then
        refresh = CreateFrame("Button", "HeroDefenseMarketRefresh", MerchantFrame, "UIPanelButtonTemplate")
        HeroDefense_StyleButton(refresh, 150)
        refresh:SetPoint("TOPRIGHT", MerchantFrame, "TOPRIGHT", -44, -42)
        refresh:SetScript("OnClick", function()
            -- Po kliknuti chvili nejde stisknout znovu: dvojklik by zaplatil dvakrat.
            this:Disable()
            this.enableAt = GetTime() + 0.7
            SendAddonMessage("HD", "MF", "PARTY")
        end)
        refresh:SetScript("OnUpdate", function()
            if this.enableAt and GetTime() >= this.enableAt then
                this.enableAt = nil
                this:Enable()
            end
        end)
        refresh:SetScript("OnEnter", function()
            GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
            GameTooltip:AddLine("Nova nabidka", 1, 0.82, 0)
            GameTooltip:AddLine("Obchodnik za " .. marketPrice .. "g vymeni vsechny kusy za nove.", 1, 1, 1, 1)
            GameTooltip:AddLine("Cena se nemeni, jde to opakovat.", 0.6, 0.6, 0.6, 1)
            GameTooltip:Show()
        end)
        refresh:SetScript("OnLeave", function() GameTooltip:Hide() end)
        refresh:Hide()
    end
    local fresh = marketAt and GetTime() - marketAt <= MARKET_FRESH
    if opening and not fresh then
        marketAt = nil
    end
    if marketAt then
        local color = (GetMoney() or 0) >= marketPrice * 10000 and "|cffffd100" or "|cffff2020"
        refresh:SetText("Nova nabidka (" .. color .. marketPrice .. "g|r)")
        refresh:Show()
    else
        refresh:Hide()
    end
end

-- Okna hodu nad panelem jednotek (nebo "Nove kouzlo", lista akci), na stred. Dalsi okna hodu se
-- skladaji nad prvni (FrameXML).
local function PlaceRollFrames()
    local first = getglobal("GroupLootFrame1")
    if not first then
        return
    end
    local anchor
    for _, name in pairs({ "HeroDefenseTowerPanel", "HeroDefenseNewSpell", "HeroDefenseActionPanel" }) do
        local f = getglobal(name)
        if not anchor and f and f:IsShown() then
            anchor = f
        end
    end
    first:ClearAllPoints()
    if anchor then
        first:SetPoint("BOTTOM", anchor, "TOP", 0, 12)
    else
        first:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 360)
    end
end

local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:RegisterEvent("START_LOOT_ROLL")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:RegisterEvent("MERCHANT_SHOW")
events:RegisterEvent("MERCHANT_CLOSED")
events:RegisterEvent("PLAYER_MONEY")
events:SetScript("OnEvent", function()
    if event == "MERCHANT_SHOW" then
        UpdateRefresh(true)
        return
    elseif event == "MERCHANT_CLOSED" then
        marketAt = nil
        UpdateRefresh()
        return
    elseif event == "PLAYER_MONEY" then
        if marketAt then UpdateRefresh() end
        return
    end
    if event == "CHAT_MSG_ADDON" then
        if arg1 == "HD" and arg2 and string.sub(arg2, 1, 3) == "MF;" then
            marketAt = GetTime()
            marketPrice = tonumber(string.sub(arg2, 4)) or 0
            UpdateRefresh()
            return
        end
        if arg1 == "HD" and arg2 and string.sub(arg2, 1, 3) == "MR;" then
            local _, _, row, mlist = string.find(arg2, "^MR;(%d+);?([%d,]*)$")
            row = tonumber(row)
            if row == 0 then
                market = {}
            elseif row then
                local ids = {}
                for id in string.gmatch(mlist or "", "(%d+)") do
                    table.insert(ids, tonumber(id))
                end
                market[row] = ids
            end
            return
        end
        if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "LR;" then
            return
        end
        local _, _, name, list = string.find(arg2, "^LR;(.-);([%d,]+)$")
        if not name then
            return
        end
        local ids = {}
        for id in string.gmatch(list, "(%d+)") do
            table.insert(ids, tonumber(id))
        end
        affixes[name] = ids
    else
        PlaceRollFrames()
    end
end)
