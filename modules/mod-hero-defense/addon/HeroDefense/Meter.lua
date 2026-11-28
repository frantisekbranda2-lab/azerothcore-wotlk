-- Hero Defense: okno Poskozeni (jako Recount). Kolik poskozeni dal hrdina a ktera jednotka hrace,
-- za aktualni vlnu nebo za celou hru, serazene od nejvic. Cisla nad nepratele ukazuji jen poskozeni
-- hrdiny (klient), jednotky jsou tady.
--
-- Server (HdGame::SendMeter, kazdou sekundu pri zmene):
--   DM;pocet;vlna                              zacatek seznamu (a cislo vlny), za nim pocet radku DU
--   DU;jmeno;vlna;hra;pocet jednotek;hrdina     hrdina = 1 (jmeno hrace), jednotky podle jmena veze
-- /hdm okno ukaze nebo schova. Ve hre se ukaze samo na zacatku kazde vlny, dokud ho hrac nezavre.

local WIDTH = 250
local ROWS = 10
local ROW_HEIGHT = 18
local TOP = 34          -- pod nadpisem a prepinacem
local BOTTOM = 14

-- Barvy class hrdiny (jako statistiky v HeroDefense.lua), jednotky sede modre.
local CLASS_COLORS = {
    [1] = { 0.78, 0.61, 0.43 },     -- Melee
    [3] = { 0.67, 0.83, 0.45 },     -- Ranged
    [7] = { 0.0, 0.44, 0.87 },      -- Shaman
    [8] = { 0.25, 0.78, 0.92 },     -- Spell
    [9] = { 0.53, 0.53, 0.93 },     -- DoT
}
local UNIT_COLOR = { 0.45, 0.55, 0.7 }
local CLASS_IDS = { WARRIOR = 1, HUNTER = 3, SHAMAN = 7, MAGE = 8, WARLOCK = 9 }

local entries = {}      -- { name, wave, game, count, hero }
local pending = nil     -- prichazejici seznam (DM .. DU)
local expected = 0
local mode = "wave"     -- "wave" = za vlnu, "game" = za hru
local waveNo = 0        -- cislo aktualni (posledni) vlny
local closed = false    -- hrac okno zavrel: samo se uz neukaze (do /hdm)

local frame = CreateFrame("Frame", "HeroDefenseMeter", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(TOP + BOTTOM + ROW_HEIGHT)
frame:SetPoint("RIGHT", UIParent, "RIGHT", -12, 40)
HeroDefense_Skin(frame)
frame:SetFrameStrata("MEDIUM")
frame:Hide()

frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
frame.title:SetPoint("TOPLEFT", frame, "TOPLEFT", 12, -11)
HeroDefense_SkinTitle(frame, frame.title)

local close = CreateFrame("Button", "HeroDefenseMeterClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)
close:SetScript("OnClick", function()
    closed = true
    frame:Hide()
end)

-- Prepinac Vlna / Hra (klik na text).
local toggle = CreateFrame("Button", "HeroDefenseMeterMode", frame)
toggle:SetWidth(110)
toggle:SetHeight(16)
toggle:SetPoint("TOPLEFT", frame, "TOPLEFT", 12, -14)
toggle.text = toggle:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
toggle.text:SetPoint("LEFT", toggle, "LEFT", 0, 0)

local empty = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
empty:SetPoint("TOPLEFT", frame, "TOPLEFT", 14, -TOP - 2)
empty:SetText("Zatim zadne poskozeni.")

local rows = {}
for i = 1, ROWS do
    local bar = CreateFrame("StatusBar", nil, frame)
    bar:SetWidth(WIDTH - 28)
    bar:SetHeight(ROW_HEIGHT - 2)
    bar:SetPoint("TOPLEFT", frame, "TOPLEFT", 14, -TOP - (i - 1) * ROW_HEIGHT)
    bar:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
    bar:SetMinMaxValues(0, 1)
    bar.bg = bar:CreateTexture(nil, "BACKGROUND")
    bar.bg:SetAllPoints(bar)
    bar.bg:SetTexture("Interface\\TargetingFrame\\UI-StatusBar")
    bar.bg:SetVertexColor(0.1, 0.1, 0.1, 0.6)
    bar.name = bar:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    bar.name:SetPoint("LEFT", bar, "LEFT", 4, 0)
    bar.name:SetJustifyH("LEFT")
    bar.value = bar:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    bar.value:SetPoint("RIGHT", bar, "RIGHT", -4, 0)
    bar.value:SetJustifyH("RIGHT")
    bar:Hide()
    rows[i] = bar
end

local function Thousands(n)
    local s = tostring(math.floor(n + 0.5))
    local out = ""
    while string.len(s) > 3 do
        out = " " .. string.sub(s, -3) .. out
        s = string.sub(s, 1, -4)
    end
    return s .. out
end

local function HeroColor()
    local _, token = UnitClass("player")
    return CLASS_COLORS[CLASS_IDS[token or ""] or 0] or UNIT_COLOR
end

local function Update()
    frame.title:SetText("Poskozeni")
    local waveLabel = (waveNo > 0) and ("Vlna " .. waveNo) or "Vlna"
    if mode == "wave" then
        toggle.text:SetText("|cffffd100" .. waveLabel .. "|r  /  Hra")
    else
        toggle.text:SetText(waveLabel .. "  /  |cffffd100Hra|r")
    end
    -- Serazeni podle zvoleneho rezimu, nulove pryc.
    local list = {}
    local total = 0
    for i = 1, table.getn(entries) do
        local e = entries[i]
        local v = (mode == "wave") and e.wave or e.game
        if v > 0 then
            table.insert(list, { e = e, v = v })
            total = total + v
        end
    end
    table.sort(list, function(a, b) return a.v > b.v end)
    local top = list[1] and list[1].v or 1
    local shown = math.min(table.getn(list), ROWS)
    for i = 1, ROWS do
        local bar = rows[i]
        local item = list[i]
        if item then
            local c = item.e.hero and HeroColor() or UNIT_COLOR
            bar:SetStatusBarColor(c[1], c[2], c[3], 0.85)
            bar:SetValue(item.v / top)
            local label = item.e.name
            if not item.e.hero and item.e.count > 1 then
                label = label .. " (" .. item.e.count .. "x)"
            elseif not item.e.hero and item.e.count == 0 then
                label = label .. " (prodana)"
            end
            bar.name:SetText(label)
            bar.value:SetText(Thousands(item.v) .. "  " .. math.floor(item.v * 100 / total + 0.5) .. " %")
            bar:Show()
        else
            bar:Hide()
        end
    end
    if shown == 0 then empty:Show() else empty:Hide() end
    frame:SetHeight(TOP + BOTTOM + math.max(1, shown) * ROW_HEIGHT)
end

toggle:SetScript("OnClick", function()
    mode = (mode == "wave") and "game" or "wave"
    Update()
end)

-- Poloha a presouvani tazenim: Frames.lua (vychozi u praveho kraje pod nahledem vlny).

local function Split(s)
    local t = {}
    for v in string.gmatch(s .. ";", "([^;]*);") do
        table.insert(t, v)
    end
    return t
end

local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 then return end
    local kind = string.sub(arg2, 1, 3)
    if kind == "DM;" then
        local f = Split(arg2)
        expected = tonumber(f[2]) or 0
        waveNo = tonumber(f[3]) or waveNo
        pending = {}
        if expected == 0 then
            entries = pending
            pending = nil
            Update()
        end
    elseif kind == "DU;" and pending then
        local f = Split(arg2)
        local before = table.getn(entries)
        table.insert(pending, {
            name = f[2] or "?",
            wave = tonumber(f[3]) or 0,
            game = tonumber(f[4]) or 0,
            count = tonumber(f[5]) or 0,
            hero = f[6] == "1",
        })
        if table.getn(pending) >= expected then
            entries = pending
            pending = nil
            -- Prvni poskozeni ve hre: okno se ukaze samo (dokud ho hrac nezavre).
            if not closed and not frame:IsShown() and before == 0 and table.getn(entries) > 0 then
                frame:Show()
            end
            Update()
        end
    end
end)

SLASH_HDMETER1 = "/hdm"
SlashCmdList["HDMETER"] = function()
    if frame:IsShown() then
        closed = true
        frame:Hide()
    else
        closed = false
        Update()
        frame:Show()
    end
end

Update()
