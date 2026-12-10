-- Hero Defense: okno postavy (klavesa C, tlacitko Postava) misto okna postavy WoW.
-- Hrdina nosi helmu, hrudnik, nohy, boty, prsten, trinket a zbran (Ranged luk nebo pusku, ostatni
-- zbran do prave ruky), Melee navic stit a Shaman druhou sekeru (HERO_DEFENSE_ITEMS.md). Ostatni sloty ve hre nejsou: server
-- je nedovoli nasadit (Player::FindEquipSlot) a loot je nedava (HdItems::Pick).
-- Model postavy je puvodni CharacterModelFrame, presunuty do tohoto okna.

local WIDTH, HEIGHT = 400, 626
local SLOT = 40

-- Nase nazvy class podle zakladu ve WoW.
local CLASS_NAMES = { WARRIOR = "Melee", HUNTER = "Ranged", MAGE = "Spell", WARLOCK = "DoT", SHAMAN = "Shaman" }

local function IsRanged()
    local _, token = UnitClass("player")
    return token == "HUNTER"
end

local function IsMelee()
    local _, token = UnitClass("player")
    return token == "WARRIOR"
end

-- Shaman (changelog 123): do vedlejsi ruky druha sekera do jedne ruky (Enhancement).
local function IsShaman()
    local _, token = UnitClass("player")
    return token == "SHAMAN"
end

-- Sloty: { slot WoW, popisek, sloupec (0 vlevo, 1 vpravo), radek }
local function SlotList()
    local list = {
        { "HeadSlot", "Helma", 0, 0 },
        { "ChestSlot", "Hrudnik", 0, 1 },
        { "LegsSlot", "Nohy", 0, 2 },
        { "FeetSlot", "Boty", 0, 3 },
        { "Finger0Slot", "Prsten", 1, 0 },
        { "Trinket0Slot", "Trinket", 1, 1 },
        { IsRanged() and "RangedSlot" or "MainHandSlot", IsRanged() and "Luk / puska" or "Zbran", 1, 2 },
    }
    if IsMelee() then
        table.insert(list, { "SecondaryHandSlot", "Stit", 1, 3 })
    elseif IsShaman() then
        table.insert(list, { "SecondaryHandSlot", "Druha sekera", 1, 3 })
    end
    return list
end

local frame = CreateFrame("Frame", "HeroDefenseCharacterFrame", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(HEIGHT)
frame:SetPoint("LEFT", UIParent, "LEFT", 40, 40)
HeroDefense_Skin(frame)
frame:SetFrameStrata("HIGH")
frame:EnableMouse(true)
frame:SetMovable(true)
frame:RegisterForDrag("LeftButton")
frame:SetScript("OnDragStart", function() this:StartMoving() end)
frame:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
frame:Hide()
table.insert(UISpecialFrames, "HeroDefenseCharacterFrame")   -- Esc zavre

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
title:SetText("Postava")
HeroDefense_SkinTitle(frame, title)

local subtitle = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
subtitle:SetPoint("TOP", frame, "TOP", 0, -28)

local close = CreateFrame("Button", "HeroDefenseCharacterClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)

-- ---- sloty ----------------------------------------------------------------------------------

local slots = {}

local function UpdateSlot(b)
    local texture = GetInventoryItemTexture("player", b.id)
    if texture then
        b.icon:SetTexture(texture)
        b.icon:SetVertexColor(1, 1, 1)
    else
        b.icon:SetTexture(b.empty)
        b.icon:SetVertexColor(0.6, 0.6, 0.6)
    end
    local quality = GetInventoryItemQuality("player", b.id)
    local color = quality and ITEM_QUALITY_COLORS and ITEM_QUALITY_COLORS[quality]
    if texture and color then
        b.label:SetTextColor(color.r, color.g, color.b)
    else
        b.label:SetTextColor(0.6, 0.6, 0.6)
    end
end

local function CreateSlot(def, index)
    local name = "HeroDefenseCharacterSlot" .. index
    local b = getglobal(name) or CreateFrame("Button", name, frame)
    b:SetWidth(SLOT)
    b:SetHeight(SLOT)
    b.icon = b.icon or b:CreateTexture(nil, "ARTWORK")
    b.icon:SetAllPoints(b)
    b.border = b.border or b:CreateTexture(nil, "OVERLAY")
    b.border:SetTexture("Interface\\Buttons\\UI-Quickslot2")
    b.border:SetWidth(SLOT * 1.7)
    b.border:SetHeight(SLOT * 1.7)
    b.border:SetPoint("CENTER", b, "CENTER", 0, 0)
    b.label = b.label or frame:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
    b.label:SetText(def[2])
    local id, empty = GetInventorySlotInfo(def[1])
    b.id = id
    b.empty = empty
    b.slotName = def[2]

    b:ClearAllPoints()
    b.label:ClearAllPoints()
    local y = -64 - def[4] * (SLOT + 26)
    if def[3] == 0 then
        b:SetPoint("TOPLEFT", frame, "TOPLEFT", 22, y)
        b.label:SetPoint("TOP", b, "BOTTOM", 0, -2)
    else
        b:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -22, y)
        b.label:SetPoint("TOP", b, "BOTTOM", 0, -2)
    end

    b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    b:RegisterForDrag("LeftButton")
    b:SetScript("OnClick", function()
        if arg1 == "RightButton" then
            UseInventoryItem(this.id)
        else
            PickupInventoryItem(this.id)
        end
    end)
    b:SetScript("OnDragStart", function() PickupInventoryItem(this.id) end)
    b:SetScript("OnReceiveDrag", function() PickupInventoryItem(this.id) end)
    b:SetScript("OnEnter", function()
        GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
        if not GameTooltip:SetInventoryItem("player", this.id) then
            GameTooltip:SetText(this.slotName)
            GameTooltip:AddLine("Prazdny slot. Item sem pretahni z batohu.", 1, 1, 1)
        end
        GameTooltip:Show()
    end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
    b:Show()
    UpdateSlot(b)
    return b
end

local function BuildSlots()
    local list = SlotList()
    for i = 1, table.getn(list) do
        slots[i] = CreateSlot(list[i], i)
    end
    -- Slot navic z jine classy (stit, druha sekera) pryc.
    for i = table.getn(list) + 1, table.getn(slots) do
        slots[i]:Hide()
        if slots[i].label then slots[i].label:SetText("") end
        slots[i] = nil
    end
end

-- ---- model ----------------------------------------------------------------------------------

local function AttachModel()
    local model = CharacterModelFrame
    if not model then return end
    model:SetParent(frame)
    model:ClearAllPoints()
    model:SetPoint("TOP", frame, "TOP", 0, -50)
    model:SetWidth(WIDTH - 2 * (22 + SLOT + 16))
    model:SetHeight(270)
    model:SetFrameLevel(frame:GetFrameLevel() + 1)
    model:Show()
    model:SetUnit("player")
    if HeroDefense_SkinArrows then
        HeroDefense_SkinArrows("CharacterModelFrameRotateLeftButton", "CharacterModelFrameRotateRightButton")
    end
end

-- ---- staty ----------------------------------------------------------------------------------

local stats = {}
local STAT_ROWS = 6
-- Melee (warrior) tank: pevne snizeni rany v % (server hd_defs.h HD_WARRIOR_DAMAGE_REDUCTION_PCT).
local WARRIOR_DAMAGE_REDUCTION = 45
for i = 1, STAT_ROWS * 2 do
    local col = (i <= STAT_ROWS) and 0 or 1
    local row = math.fmod(i - 1, STAT_ROWS)
    local x = 26 + col * ((WIDTH - 40) / 2)
    local l = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
    l:SetPoint("TOPLEFT", frame, "TOPLEFT", x, -336 - row * 18)
    local v = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    v:SetPoint("TOPRIGHT", frame, "TOPLEFT", x + (WIDTH - 40) / 2 - 18, -336 - row * 18)
    stats[i] = { label = l, value = v }
end

local line = frame:CreateTexture(nil, "ARTWORK")
line:SetTexture("Interface\\QuestFrame\\UI-HorizontalBreak")
line:SetWidth(WIDTH - 40)
line:SetHeight(24)
line:SetPoint("TOP", frame, "TOP", 0, -314)

-- ---- bonusy z itemu (server: IS;stesti;zivoty;brneni;regenerace;uhyb;blok;sila bloku;sila kouzel;
-- sila utoku;crit;crit dmg;cooldown;kriticka sance celkem;kriticke poskozeni celkem;mana;maximalni rage,
-- HdItems::Update) ------
-- Soucty 13 a 14 (changelog 78) jsou mezi staty hrdiny: zaklad, itemy a Aspect of the Eagle s kartami.
-- Mana a maximalni rage (changelog 120) server posila az za nimi (15 a 16): treti cislo radku je misto
-- hodnoty ve zprave, kdyz neni stejne jako poradi radku.

local ITEM_ROWS = 7
local ITEM_LABELS = {
    { "Stesti", "" }, { "Zivoty", "" }, { "Brneni", "" }, { "Regenerace", " / 5 s" }, { "Uhyb", " %" },
    { "Blok", " %" }, { "Sila bloku", "" }, { "Sila kouzel", "" }, { "Sila utoku", "" },
    { "Kriticka sance", " %" }, { "Kriticke poskozeni", " %" }, { "Kratsi cooldown", " %" },
    { "Mana", "", 15 }, { "Maximalni rage", "", 16 },
}
local itemValues = {}

local itemLine = frame:CreateTexture(nil, "ARTWORK")
itemLine:SetTexture("Interface\\QuestFrame\\UI-HorizontalBreak")
itemLine:SetWidth(WIDTH - 40)
itemLine:SetHeight(24)
itemLine:SetPoint("TOP", frame, "TOP", 0, -442)

local itemTitle = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
itemTitle:SetPoint("TOP", frame, "TOP", 0, -464)
itemTitle:SetText("Bonusy z vybavy")

local itemStats = {}
for i = 1, ITEM_ROWS * 2 do
    local col = (i <= ITEM_ROWS) and 0 or 1
    local row = math.fmod(i - 1, ITEM_ROWS)
    local x = 26 + col * ((WIDTH - 40) / 2)
    local l = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
    l:SetPoint("TOPLEFT", frame, "TOPLEFT", x, -484 - row * 18)
    local v = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    v:SetPoint("TOPRIGHT", frame, "TOPLEFT", x + (WIDTH - 40) / 2 - 18, -484 - row * 18)
    itemStats[i] = { label = l, value = v }
end

-- Jen bonusy, ktere hrdina opravdu ma (drive vsechny radky, bez vybavy same nuly); radky se
-- plni odshora, zbytek je prazdny.
local function UpdateItemStats()
    local n = 0
    for i = 1, table.getn(ITEM_LABELS) do
        -- Cela cisla (zaokrouhlene).
        local value = math.floor((itemValues[ITEM_LABELS[i][3] or i] or 0) + 0.5)
        if value ~= 0 and itemStats[n + 1] then
            n = n + 1
            itemStats[n].label:SetText(ITEM_LABELS[i][1])
            itemStats[n].value:SetText("+" .. value .. ITEM_LABELS[i][2])
        end
    end
    for i = n + 1, table.getn(itemStats) do
        itemStats[i].label:SetText("")
        itemStats[i].value:SetText("")
    end
    if n == 0 then
        itemStats[1].label:SetText("|cff808080Zadne. Vybava je pridava.|r")
    end
end

local function SetStat(i, label, value)
    stats[i].label:SetText(label)
    stats[i].value:SetText(value)
end

local function StatValue(index)
    local _, stat = UnitStat("player", index)
    return math.floor(stat or 0)
end

local function UpdateStats()
    local _, armor = UnitArmor("player")
    local minDmg, maxDmg
    if IsRanged() then
        local _, rmin, rmax = UnitRangedDamage("player")
        minDmg, maxDmg = rmin, rmax
    else
        minDmg, maxDmg = UnitDamage("player")
    end
    local base, pos, neg = UnitAttackPower("player")
    SetStat(1, "Zdravi", UnitHealthMax("player"))
    SetStat(2, UnitPowerType("player") == 1 and "Rage" or "Mana", UnitManaMax("player"))
    -- Brneni a celkove snizeni rany nepritele (server HdDealMelee: armor / (armor + 400 + 85 x level),
    -- Melee navic pevnych HD_WARRIOR_DAMAGE_REDUCTION_PCT % nasobene, strop 75 %), cela cisla.
    local a = math.floor((armor or 0) + 0.5)
    local reduction = a / (a + 400 + 85 * (UnitLevel("player") or 1))
    local _, token = UnitClass("player")
    if token == "WARRIOR" then
        reduction = 1 - (1 - reduction) * (1 - WARRIOR_DAMAGE_REDUCTION / 100)
    end
    reduction = math.min(0.75, reduction)
    SetStat(3, "Brneni", a .. " (-" .. math.floor(reduction * 100 + 0.5) .. " %)")
    SetStat(4, "Poskozeni", math.floor(minDmg or 0) .. " - " .. math.floor(maxDmg or 0))
    SetStat(5, "Utocna sila", math.floor((base or 0) + (pos or 0) + (neg or 0)))
    -- Kriticky zasah vsech schopnosti (server, IS): sance a poskozeni v % zasahu (zaklad 150 %).
    SetStat(6, "Kriticka sance", (itemValues[13] or 5) .. " %")
    SetStat(7, "Sila", StatValue(1))
    SetStat(8, "Obratnost", StatValue(2))
    SetStat(9, "Vydrz", StatValue(3))
    SetStat(10, "Intelekt", StatValue(4))
    SetStat(11, "Duch", StatValue(5))
    SetStat(12, "Kriticke poskozeni", (itemValues[14] or 150) .. " %")
end

local function Update()
    if not frame:IsVisible() then return end
    local _, token = UnitClass("player")
    subtitle:SetText((UnitName("player") or "") .. "  -  level " .. (UnitLevel("player") or 1) .. " "
        .. (CLASS_NAMES[token] or ""))
    for i = 1, table.getn(slots) do
        UpdateSlot(slots[i])
    end
    UpdateStats()
    UpdateItemStats()
end

frame:SetScript("OnShow", function()
    BuildSlots()
    AttachModel()
    Update()
    PlaySound("igCharacterInfoOpen")
end)
frame:SetScript("OnHide", function() PlaySound("igCharacterInfoClose") end)

local events = CreateFrame("Frame", "HeroDefenseCharacterEvents")
for _, e in pairs({ "UNIT_INVENTORY_CHANGED", "UNIT_STATS", "UNIT_LEVEL", "UNIT_MAXHEALTH", "UNIT_MAXMANA",
              "UNIT_RESISTANCES", "UNIT_DAMAGE", "UNIT_RANGEDDAMAGE", "UNIT_ATTACK_POWER",
              "PLAYER_ENTERING_WORLD", "CHAT_MSG_ADDON" }) do
    events:RegisterEvent(e)
end
-- Nasazeny trinket: jak se pocita a statistika ve hre (server TT;radek~radek, HdItems, changelog 78).
local trinketLines = {}
local TRINKET_SLOT = GetInventorySlotInfo("Trinket0Slot")
local origInventory = GameTooltip.SetInventoryItem
if origInventory then
    GameTooltip.SetInventoryItem = function(self, unit, slot)
        local has, cooldown, repair = origInventory(self, unit, slot)
        if has and unit == "player" and slot == TRINKET_SLOT and table.getn(trinketLines) > 0 then
            for i = 1, table.getn(trinketLines) do
                self:AddLine(trinketLines[i], 0.6, 0.9, 1, 1)
            end
            self:Show()
        end
        return has, cooldown, repair
    end
end

events:SetScript("OnEvent", function()
    if event == "CHAT_MSG_ADDON" then
        if arg1 == "HD" and arg2 and string.sub(arg2, 1, 3) == "TT;" then
            trinketLines = {}
            for l in string.gmatch(string.sub(arg2, 4), "([^~]+)") do
                table.insert(trinketLines, l)
            end
            return
        end
        if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "IS;" then return end
        local changed = false
        local i = 0
        for v in string.gmatch(string.sub(arg2, 4) .. ";", "([^;]*);") do
            i = i + 1
            local n = tonumber(v) or 0
            if itemValues[i] ~= n then
                itemValues[i] = n
                changed = true
            end
        end
        if changed then Update() end
        return
    end
    if arg1 and arg1 ~= "player" and event ~= "PLAYER_ENTERING_WORLD" then return end
    Update()
end)

function HeroDefense_ToggleCharacter()
    if frame:IsVisible() then
        frame:Hide()
    else
        frame:Show()
    end
end

SLASH_HERODEFENSECHAR1 = "/hdchar"
SlashCmdList["HERODEFENSECHAR"] = HeroDefense_ToggleCharacter
