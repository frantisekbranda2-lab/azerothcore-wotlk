-- Porovnani predmetu: pri najeti na predmet v batohu, lootu, obchodu nebo pri hodu o loot se vedle
-- tooltipu ukaze, co ma hrdina v tom slotu nasazene (ShoppingTooltip1/2, u prstenu, trinketu a zbrani
-- do jedne ruky az dva kusy). Rozhrani WoW 3.3.5a samo porovnava jen se stisknutym Shiftem.

local SLOTS = {
    INVTYPE_HEAD = { 1 }, INVTYPE_NECK = { 2 }, INVTYPE_SHOULDER = { 3 }, INVTYPE_BODY = { 4 },
    INVTYPE_CHEST = { 5 }, INVTYPE_ROBE = { 5 }, INVTYPE_WAIST = { 6 }, INVTYPE_LEGS = { 7 },
    INVTYPE_FEET = { 8 }, INVTYPE_WRIST = { 9 }, INVTYPE_HAND = { 10 }, INVTYPE_FINGER = { 11, 12 },
    INVTYPE_TRINKET = { 13, 14 }, INVTYPE_CLOAK = { 15 }, INVTYPE_WEAPON = { 16, 17 },
    INVTYPE_SHIELD = { 17 }, INVTYPE_2HWEAPON = { 16 }, INVTYPE_WEAPONMAINHAND = { 16 },
    INVTYPE_WEAPONOFFHAND = { 17 }, INVTYPE_HOLDABLE = { 17 }, INVTYPE_RANGED = { 18 },
    INVTYPE_RANGEDRIGHT = { 18 }, INVTYPE_THROWN = { 18 }, INVTYPE_RELIC = { 18 }, INVTYPE_TABARD = { 19 },
}

local function HideCompare()
    if ShoppingTooltip1 then ShoppingTooltip1:Hide() end
    if ShoppingTooltip2 then ShoppingTooltip2:Hide() end
end

local function ShowCompare(link)
    HideCompare()
    if not link or not ShoppingTooltip1 or not ShoppingTooltip2 then return end
    local _, _, item = string.find(link, "(item:%d+:%d+:%d+:%d+)")
    if not item then return end
    -- Slot predmetu (INVTYPE_...) je v 3.3.5a devata hodnota GetItemInfo. V 1.12 byla osma; tam je
    -- ted velikost stacku, podle ni se slot nenasel a porovnani se neukazalo nikdy (backlog 77).
    local _, _, _, _, _, _, _, _, loc = GetItemInfo(item)
    local slots = loc and SLOTS[loc]
    if not slots then return end

    -- Vpravo od tooltipu, u praveho okraje obrazovky vlevo.
    local left = false
    local right = GameTooltip:GetRight()
    if right and UIParent:GetRight() and right + 260 > UIParent:GetRight() then
        left = true
    end
    local tips = { ShoppingTooltip1, ShoppingTooltip2 }
    local n, anchor = 0, GameTooltip
    for _, slot in pairs(slots) do
        if n < 2 and GetInventoryItemLink("player", slot) then
            n = n + 1
            local t = tips[n]
            t:SetOwner(GameTooltip, "ANCHOR_NONE")
            t:ClearAllPoints()
            if left then
                t:SetPoint("TOPRIGHT", anchor, "TOPLEFT", 0, n == 1 and -10 or 0)
            else
                t:SetPoint("TOPLEFT", anchor, "TOPRIGHT", 0, n == 1 and -10 or 0)
            end
            if t:SetInventoryItem("player", slot) then
                t:AddLine("Nasazeno", 0.5, 0.5, 0.5)
                t:Show()
                anchor = t
            else
                t:Hide()
                n = n - 1
            end
        end
    end
end

-- Pro popisky, ktere si okna addonu stavi sama z odkazu (spolecna banka, Bank.lua).
HeroDefense_ShowCompare = ShowCompare

-- Obal metody tooltipu: puvodni volani, pak porovnani s odkazem z linkFn(argumenty).
local function Hook(name, linkFn)
    local orig = GameTooltip[name]
    if not orig then return end
    GameTooltip[name] = function(self, a1, a2, a3)
        local r1, r2, r3 = orig(self, a1, a2, a3)
        local ok, link = pcall(linkFn, a1, a2, a3)
        if ok then ShowCompare(link) else HideCompare() end
        return r1, r2, r3
    end
end

local f = CreateFrame("Frame")
f:RegisterEvent("PLAYER_ENTERING_WORLD")
f:SetScript("OnEvent", function()
    if f.done then return end
    f.done = true
    Hook("SetBagItem", function(bag, slot) return GetContainerItemLink(bag, slot) end)
    Hook("SetLootItem", function(slot) return GetLootSlotLink(slot) end)
    Hook("SetMerchantItem", function(i) return GetMerchantItemLink(i) end)
    if GetLootRollItemLink then
        Hook("SetLootRollItem", function(id) return GetLootRollItemLink(id) end)
    end
    -- Predmet nasazeny (okno postavy) a ostatni tooltipy porovnani schovaji.
    Hook("SetInventoryItem", function() return nil end)
    local onHide = GameTooltip:GetScript("OnHide")
    -- Puvodni obsluha dostava v 3.3.5a tooltip jako self (GameTooltip_OnHide(self)); bez nej spadla pri
    -- kazdem schovani tooltipu a klient se na chybe pokazde zasekl.
    GameTooltip:SetScript("OnHide", function(self, ...)
        if onHide then onHide(self, ...) end
        HideCompare()
    end)
end)
