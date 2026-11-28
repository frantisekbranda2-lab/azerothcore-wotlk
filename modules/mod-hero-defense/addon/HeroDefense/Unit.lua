-- Hero Defense: panel hrdiny a docasny panel bosse ve vzhledu UI (Skin.lua).
--
-- Panel hrdiny nahrazuje ramecek hrace WoW (PlayerFrame): jmeno a level na stitku, pruh HP
-- a pruh many (vzteku, energie podle class), nic dalsiho. Ramecek cile WoW (TargetFrame, cil cile,
-- kombo body) je pryc, v Hero Defense ho neni potreba.
-- Panel bosse se ukaze pod listou HP hradu, jen dokud boss zije: server posila
-- BH;hp;maxhp;jmeno (BH;0 = boss neni) se zpravou HUD (HdGame::SendHud, hd_game_client.cpp).
-- Polohu obou panelu ridi Frames.lua (panel hrdiny vlevo nahore, boss pod listou hradu).

local function Kill(name)
    local f = getglobal(name)
    if f then
        f:Hide()
        f.Show = function() end
    end
end
Kill("PlayerFrame")
Kill("TargetFrame")
Kill("TargetofTargetFrame")
Kill("ComboFrame")

local BAR_TEXTURE = "Interface\\TargetingFrame\\UI-StatusBar"

-- Pruh s tmavym pozadim a textem "hodnota / max" uprostred.
local function Bar(parent, name, height)
    local b = CreateFrame("StatusBar", name, parent)
    b:SetHeight(height)
    b:SetStatusBarTexture(BAR_TEXTURE)
    b:SetMinMaxValues(0, 1)
    b:SetValue(1)
    b.bg = b:CreateTexture(nil, "BACKGROUND")
    b.bg:SetAllPoints(b)
    b.bg:SetTexture(BAR_TEXTURE)
    b.bg:SetVertexColor(0.05, 0.05, 0.05, 0.85)
    b.text = b:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    b.text:SetPoint("CENTER", b, "CENTER", 0, 1)
    return b
end

local function SetBar(b, value, max, text)
    max = math.max(1, max or 1)
    b:SetMinMaxValues(0, max)
    b:SetValue(math.min(value or 0, max))
    b.text:SetText(text or ((value or 0) .. " / " .. max))
end

-- ---- panel hrdiny ------------------------------------------------------------------------

local WIDTH = 220
local hero = CreateFrame("Frame", "HeroDefenseHeroFrame", UIParent)
hero:SetWidth(WIDTH)
hero:SetHeight(58)
hero:SetPoint("TOPLEFT", UIParent, "TOPLEFT", 12, -25)
hero:SetFrameStrata("MEDIUM")
HeroDefense_Skin(hero)
hero.title = hero:CreateFontString(nil, "OVERLAY", "GameFontNormal")
HeroDefense_SkinTitle(hero, hero.title)
hero.hp = Bar(hero, "HeroDefenseHeroHealth", 16)
hero.hp:SetPoint("TOPLEFT", hero, "TOPLEFT", 10, -14)
hero.hp:SetPoint("TOPRIGHT", hero, "TOPRIGHT", -10, -14)
hero.hp:SetStatusBarColor(0.1, 0.75, 0.1)
hero.power = Bar(hero, "HeroDefenseHeroPower", 12)
hero.power:SetPoint("TOPLEFT", hero.hp, "BOTTOMLEFT", 0, -4)
hero.power:SetPoint("TOPRIGHT", hero.hp, "BOTTOMRIGHT", 0, -4)

-- Barvy many, vzteku, energie (jako ManaBarColor WoW).
local POWER_COLORS = {
    [0] = { 0.0, 0.35, 1.0 },
    [1] = { 0.9, 0.1, 0.1 },
    [2] = { 1.0, 0.5, 0.25 },
    [3] = { 1.0, 0.85, 0.1 },
}

local function UpdateHero()
    local name = UnitName("player") or ""
    hero.title:SetText(name .. "  |cffffffff" .. (UnitLevel("player") or 1) .. "|r")
    local hp, maxHp = UnitHealth("player") or 0, UnitHealthMax("player") or 1
    if UnitIsDeadOrGhost and UnitIsDeadOrGhost("player") then
        SetBar(hero.hp, 0, maxHp, "Mrtvy")
    else
        SetBar(hero.hp, hp, maxHp)
    end
    local t = UnitPowerType("player") or 0
    local c = POWER_COLORS[t] or POWER_COLORS[0]
    hero.power:SetStatusBarColor(c[1], c[2], c[3])
    SetBar(hero.power, UnitMana("player") or 0, UnitManaMax("player") or 1)
end

local events = {
    "PLAYER_ENTERING_WORLD", "PLAYER_LEVEL_UP", "UNIT_HEALTH", "UNIT_MAXHEALTH", "UNIT_MANA", "UNIT_MAXMANA",
    "UNIT_RAGE", "UNIT_MAXRAGE", "UNIT_ENERGY", "UNIT_MAXENERGY", "UNIT_DISPLAYPOWER", "UNIT_NAME_UPDATE",
    "PLAYER_DEAD", "PLAYER_ALIVE", "PLAYER_UNGHOST",
}
for _, e in pairs(events) do hero:RegisterEvent(e) end
hero:SetScript("OnEvent", function()
    if arg1 and string.find(event, "^UNIT_") and arg1 ~= "player" then return end
    UpdateHero()
end)
-- Zaloha (regenerace many, zmeny bez udalosti): dvakrat za sekundu.
local elapsed = 0
hero:SetScript("OnUpdate", function()
    elapsed = elapsed + arg1
    if elapsed < 0.5 then return end
    elapsed = 0
    UpdateHero()
end)
hero:Show()
UpdateHero()

-- ---- docasny panel bosse ------------------------------------------------------------------

local boss = CreateFrame("Frame", "HeroDefenseBossBar", UIParent)
boss:SetWidth(480)
boss:SetHeight(44)
boss:SetPoint("TOP", UIParent, "TOP", 0, -140)
boss:SetFrameStrata("MEDIUM")
HeroDefense_Skin(boss, { accent = { 1, 0.25, 0.15 } })
boss.title = boss:CreateFontString(nil, "OVERLAY", "GameFontNormal")
HeroDefense_SkinTitle(boss, boss.title)
boss.hp = Bar(boss, "HeroDefenseBossHealth", 18)
boss.hp:SetPoint("TOPLEFT", boss, "TOPLEFT", 17, -16)
boss.hp:SetPoint("TOPRIGHT", boss, "TOPRIGHT", -17, -16)
boss.hp:SetStatusBarColor(0.8, 0.1, 0.1)
boss.hp.text:SetFontObject(GameFontHighlight)
boss:Hide()

local seen = 0      -- GetTime() posledni zpravy BH (bez zprav = hrac neni u hry, panel pryc)

local function split(s, sep)
    local t, start = {}, 1
    while true do
        local i = string.find(s, sep, start, 1)
        if not i then
            table.insert(t, string.sub(s, start))
            return t
        end
        table.insert(t, string.sub(s, start, i - 1))
        start = i + 1
    end
end

local net = CreateFrame("Frame", "HeroDefenseUnitEvents")
net:RegisterEvent("CHAT_MSG_ADDON")
net:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "BH;" then return end
    local f = split(arg2, ";")
    local hp, maxHp = tonumber(f[2]) or 0, tonumber(f[3]) or 0
    seen = GetTime()
    if hp <= 0 or maxHp <= 0 then
        boss:Hide()
        return
    end
    boss.title:SetText("Boss: " .. (f[4] or ""))
    SetBar(boss.hp, hp, maxHp, hp .. " / " .. maxHp .. "   (" .. math.floor(hp * 100 / maxHp + 0.5) .. " %)")
    boss:Show()
end)
net:SetScript("OnUpdate", function()
    if boss:IsShown() and GetTime() - seen > 5 then boss:Hide() end
end)
