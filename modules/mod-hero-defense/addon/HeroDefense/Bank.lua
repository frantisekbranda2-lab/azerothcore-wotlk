-- Hero Defense: spolecna banka (backlog 73). Truhla na vybavu spolecna vsem hracum hry: kus, ktery
-- hrdina nepotrebuje, do ni odlozi a spoluhrac si ho vezme, odkudkoli a i kdyz hraje za druhou frakci.
-- Otevira ji tlacitko s truhlou na spodni liste vedle batohu (Layout.lua).
--
-- Vlozit: pravy klik na kus vybavy v batohu, dokud je okno banky otevrene, nebo kus z batohu pretahnout
-- do okna. Vzit: klik na kus v bance. Banka zije s hrou, start i konec hry ji vyprazdni.
--
-- Server (hd_game_bank.cpp) posila:
--   BK;0;pocet               seznam od zacatku
--   BK;A;id;LinkInfo;kdo     kus v bance; LinkInfo = "id predmetu:s0:s2:s3:s4;id,id..." (Links.lua)
--   BK;R;id                  kus z banky zmizel
-- Addon posila BK (cely seznam: pri otevreni okna a jednou po prihlaseni do bezici hry), BD;taska;slot
-- (vlozit) a BW;id (vzit).

local COLS, ROWS = 8, 5     -- mist jako na serveru (HD_BANK_SLOTS)
local SLOT, GAP, PAD = 36, 6, 18
local EMPTY = "Interface\\PaperDoll\\UI-Backpack-EmptySlot"
local UNKNOWN = "Interface\\Icons\\INV_Misc_QuestionMark"

local items = {}        -- kusy v poradi vlozeni: { id, entry, link, from }
local synced = false    -- seznam uz po prihlaseni prisel nebo je vyzadany
local missing = false   -- nektery kus jeste nema data predmetu (ikona se doplni)

local frame = CreateFrame("Frame", "HeroDefenseBankFrame", UIParent)
frame:SetWidth(PAD * 2 + COLS * SLOT + (COLS - 1) * GAP)
frame:SetHeight(PAD + 22 + ROWS * SLOT + (ROWS - 1) * GAP + 58)
frame:SetPoint("RIGHT", UIParent, "RIGHT", -260, 0)     -- Frames.lua ho da vedle batohu
HeroDefense_Skin(frame)
frame:SetFrameStrata("MEDIUM")
frame:EnableMouse(true)
frame:Hide()
table.insert(UISpecialFrames, "HeroDefenseBankFrame")   -- Esc zavre

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
title:SetText("Spolecna banka")
HeroDefense_SkinTitle(frame, title)

local close = CreateFrame("Button", "HeroDefenseBankClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)

local hint = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
hint:SetPoint("BOTTOMLEFT", frame, "BOTTOMLEFT", PAD, 12)
hint:SetPoint("BOTTOMRIGHT", frame, "BOTTOMRIGHT", -PAD, 12)
hint:SetJustifyH("LEFT")
hint:SetTextColor(0.7, 0.7, 0.7)
-- Tri kratke radky: dva dlouhe se do sirky okna nevesly a koncily tremi teckami.
hint:SetText("Vlozit: pravy klik na vybavu v batohu, nebo ji sem pretahni.\nVzit: klik na kus v bance.\nBanka je spolecna vsem hracum hry.")

-- ---- vlozeni --------------------------------------------------------------------------------

-- Kus, ktery hrac naposledy zvedl z batohu na kurzor (pretazeni do okna banky).
local picked = nil
local origPickup = PickupContainerItem
PickupContainerItem = function(bag, slot, a3)
    picked = (not CursorHasItem()) and { bag, slot } or nil
    return origPickup(bag, slot, a3)
end

local function Deposit(bag, slot)
    SendAddonMessage("HD", "BD;" .. bag .. ";" .. slot, "PARTY")
end

-- Kus na kurzoru do banky. Zamceny slot batohu = kus z nej je prave na kurzoru.
local function DropCursor()
    if not CursorHasItem() then
        return false
    end
    local from, locked = picked, nil
    if from then
        _, _, locked = GetContainerItemInfo(from[1], from[2])
    end
    ClearCursor()
    picked = nil
    if locked then
        Deposit(from[1], from[2])
    else
        UIErrorsFrame:AddMessage("Do banky jde kus z batohu. Nasazeny nejdriv sundej.", 1, 0.3, 0.3)
    end
    return true
end

-- Pravy klik na vybavu v batohu pri otevrene bance ji vlozi (jinak ji WoW nasadi). Ostatni predmety
-- (knizky kouzel) se pouziji jako vzdy; u obchodnika pravy klik prodava.
local origUse = UseContainerItem
UseContainerItem = function(bag, slot, a3)
    if frame:IsShown() and not (MerchantFrame and MerchantFrame:IsShown()) then
        local link = GetContainerItemLink(bag, slot)
        local _, _, _, _, _, _, _, _, loc = GetItemInfo(link or 0)
        if loc and loc ~= "" then
            Deposit(bag, slot)
            return
        end
    end
    return origUse(bag, slot, a3)
end

frame:SetScript("OnMouseUp", function() DropCursor() end)
frame:SetScript("OnReceiveDrag", function() DropCursor() end)

-- ---- sloty ----------------------------------------------------------------------------------

local slots = {}

local function ShowTip(b)
    local item = items[b.index]
    if not item then
        return
    end
    GameTooltip:SetOwner(b, "ANCHOR_RIGHT")
    GameTooltip:SetHyperlink(item.link)     -- chybejici modifikatory doplni Links.lua
    GameTooltip:AddLine(" ")
    GameTooltip:AddLine("Vlozil: " .. item.from, 0.7, 0.7, 0.7)
    GameTooltip:AddLine("Klik: vzit do batohu", 1, 0.82, 0)
    GameTooltip:Show()
    if HeroDefense_ShowCompare then
        HeroDefense_ShowCompare(item.link)
    end
end

for i = 1, COLS * ROWS do
    local b = CreateFrame("Button", "HeroDefenseBankSlot" .. i, frame)
    b.index = i
    b:SetWidth(SLOT)
    b:SetHeight(SLOT)
    local col, row = math.fmod(i - 1, COLS), math.floor((i - 1) / COLS)
    b:SetPoint("TOPLEFT", frame, "TOPLEFT", PAD + col * (SLOT + GAP), -(PAD + 16 + row * (SLOT + GAP)))
    b.icon = b:CreateTexture(nil, "ARTWORK")
    b.icon:SetAllPoints(b)
    b.border = b:CreateTexture(nil, "OVERLAY")
    b.border:SetTexture("Interface\\Buttons\\UI-Quickslot2")
    b.border:SetWidth(SLOT * 1.7)
    b.border:SetHeight(SLOT * 1.7)
    b.border:SetPoint("CENTER", b, "CENTER", 0, 0)
    b:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
    b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    b:SetScript("OnClick", function()
        if DropCursor() then
            return
        end
        local item = items[this.index]
        if item then
            SendAddonMessage("HD", "BW;" .. item.id, "PARTY")
        end
    end)
    b:SetScript("OnReceiveDrag", function() DropCursor() end)
    b:SetScript("OnEnter", function() ShowTip(this) end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
    slots[i] = b
end

local function Refresh()
    missing = false
    for i = 1, COLS * ROWS do
        local b, item = slots[i], items[i]
        if item then
            local _, _, quality, _, _, _, _, _, _, texture = GetItemInfo(item.entry)
            if not texture then
                missing = true      -- data predmetu si klient od serveru vyzadal, prijdou za chvili
            end
            b.icon:SetTexture(texture or UNKNOWN)
            b.icon:SetVertexColor(1, 1, 1)
            local color = quality and ITEM_QUALITY_COLORS and ITEM_QUALITY_COLORS[quality]
            if color then
                b.border:SetVertexColor(color.r, color.g, color.b)
            else
                b.border:SetVertexColor(1, 1, 1)
            end
        else
            b.icon:SetTexture(EMPTY)
            b.icon:SetVertexColor(0.5, 0.5, 0.5)
            b.border:SetVertexColor(0.6, 0.6, 0.6)
        end
    end
    local n = table.getn(items)
    if HeroDefenseBankButton and HeroDefenseBankButton.count then
        HeroDefenseBankButton.count:SetText(n > 0 and n or "")
    end
    -- Popisek slotu pod mysi podle noveho obsahu (kus si nekdo vzal, pribyl jiny).
    local focus = GetMouseFocus and GetMouseFocus()
    if focus and focus.index and slots[focus.index] == focus and frame:IsShown() then
        GameTooltip:Hide()
        ShowTip(focus)
    end
end

-- Ikony kusu, jejichz data predmetu jeste nedorazila.
local wait = 0
frame:SetScript("OnUpdate", function()
    if not missing then
        return
    end
    wait = wait + arg1
    if wait >= 0.5 then
        wait = 0
        Refresh()
    end
end)

frame:SetScript("OnShow", function()
    SendAddonMessage("HD", "BK", "PARTY")
    Refresh()
end)

function HeroDefense_ToggleBank()
    if frame:IsShown() then
        frame:Hide()
        return
    end
    -- Batoh k tomu: z nej se vklada a do nej se bere. Otevrit ho driv nez banku: ta se stavi vedle
    -- batohu (Frames.lua) a s batohem otevrenym az po ni zustala daleko od nej.
    if OpenBackpack and not (ContainerFrame1 and ContainerFrame1:IsShown()) then
        OpenBackpack()
    end
    frame:Show()
end

-- ---- zpravy ze serveru ----------------------------------------------------------------------

local function Remove(id)
    for i = 1, table.getn(items) do
        if items[i].id == id then
            table.remove(items, i)
            return
        end
    end
end

local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:SetScript("OnEvent", function()
    if event == "PLAYER_ENTERING_WORLD" then
        synced = false
        return
    end
    if arg1 ~= "HD" or not arg2 then
        return
    end
    -- Po prihlaseni do bezici hry (stav S;R, predposledni pole = jsem ve hre) jednou cely seznam, at
    -- sedi pocet na tlacitku i bez otevreni okna.
    if not synced and string.sub(arg2, 1, 4) == "S;R;" then
        local _, _, joined = string.find(arg2, ";(%d+);%d+$")
        if joined == "1" then
            synced = true
            SendAddonMessage("HD", "BK", "PARTY")
        end
        return
    end
    if string.sub(arg2, 1, 3) ~= "BK;" then
        return
    end
    local _, _, kind, rest = string.find(arg2, "^BK;(%w);(.*)$")
    if kind == "0" then
        items = {}
        synced = true
    elseif kind == "R" then
        Remove(tonumber(rest))
    elseif kind == "A" then
        local _, _, id, info, from = string.find(rest, "^(%d+);(.-;[%d,]*);(.*)$")
        local key = info and HeroDefense_LinkInfo(info)
        if not key then
            return
        end
        id = tonumber(id)
        Remove(id)      -- cely seznam po otevreni okna posila kusy znovu
        local _, _, entry = string.find(key, "^(%d+)")
        table.insert(items, { id = id, entry = tonumber(entry), link = "item:" .. key .. ":0:0:0:0", from = from })
    end
    Refresh()
end)
