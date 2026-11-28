-- Hero Defense: plovouci ikona spustene schopnosti. Kdyz se spusti schopnost itemu (trinket nebo
-- legendary se sanci) nebo jednotky (Kel'Thuzad: Raise dead), ukaze se napravo od hrdiny jeji ikona
-- s kratkym textem, stoupa nahoru a pomalu mizi. At je videt, ze se schopnost opravdu spustila.
--
-- Server (HdItems::ShowProc, hd_tower_ability.cpp):
--   PX;I;sablona itemu;text    ikona nasazeneho kusu s touto sablonou (0 nebo nenalezen = otaznik)
--   PX;S;jmeno ikony;text      ikona z Interface\Icons (schopnost jednotky)
-- /hdproc ukaze zkusebni ikonu.

local ICON = 34             -- velikost ikony
local START_X = 150         -- napravo od stredu obrazovky (hrdina je uprostred)
local START_Y = -30
local RISE = 110            -- o kolik vystoupa
local LIFE = 2.2            -- jak dlouho je videt (s)
local FADE_FROM = 0.45      -- od jake casti zivota zacne mizet
local GAP = 40              -- rozestup, kdyz jich prijde vic naraz
local MAX = 6
local UNKNOWN = "Interface\\Icons\\INV_Misc_QuestionMark"

local pool = {}             -- ramce k pouziti
local active = {}           -- prave viditelne

local function NewFrame()
    local f = CreateFrame("Frame", nil, UIParent)
    f:SetWidth(ICON)
    f:SetHeight(ICON)
    f:SetFrameStrata("HIGH")
    f.icon = f:CreateTexture(nil, "ARTWORK")
    f.icon:SetAllPoints(f)
    f.icon:SetTexCoord(0.07, 0.93, 0.07, 0.93)
    f.text = f:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    f.text:SetPoint("LEFT", f, "RIGHT", 6, 0)
    f:Hide()
    return f
end

-- Ikona nasazeneho kusu podle cisla sablony v odkazu (item:12345:...).
local function ItemTexture(entry)
    if not entry or entry == 0 then
        return nil
    end
    for slot = 1, 19 do
        local link = GetInventoryItemLink("player", slot)
        if link and string.find(link, "item:" .. entry .. ":", 1, true) then
            return GetInventoryItemTexture("player", slot)
        end
    end
    return nil
end

local driver = CreateFrame("Frame")
driver:Hide()
driver:SetScript("OnUpdate", function()
    local dt = arg1 or 0
    local i = 1
    while i <= table.getn(active) do
        local f = active[i]
        f.age = f.age + dt
        if f.age >= LIFE then
            f:Hide()
            table.remove(active, i)
            table.insert(pool, f)
        else
            local p = f.age / LIFE
            f:ClearAllPoints()
            f:SetPoint("CENTER", UIParent, "CENTER", START_X, f.y0 + RISE * p)
            local a = 1
            if p > FADE_FROM then
                a = 1 - (p - FADE_FROM) / (1 - FADE_FROM)
            end
            f:SetAlpha(a)
            i = i + 1
        end
    end
    if table.getn(active) == 0 then
        driver:Hide()
    end
end)

local function Show(texture, text)
    -- Plno: nejstarsi uvolnit.
    if table.getn(active) >= MAX then
        local old = table.remove(active, 1)
        old:Hide()
        table.insert(pool, old)
    end
    local f = table.remove(pool) or NewFrame()
    f.icon:SetTexture(texture or UNKNOWN)
    f.text:SetText(text or "")
    f.age = 0
    -- Vic ikon ve stejnou chvili: nova zacina pod tou posledni, at se neprekryvaji.
    local y0 = START_Y
    local last = active[table.getn(active)]
    if last then
        local lastY = last.y0 + RISE * (last.age / LIFE)
        if lastY - GAP < y0 then
            y0 = lastY - GAP
        end
    end
    f.y0 = y0
    f:ClearAllPoints()
    f:SetPoint("CENTER", UIParent, "CENTER", START_X, y0)
    f:SetAlpha(1)
    f:Show()
    table.insert(active, f)
    driver:Show()
end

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
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "PX;" then return end
    local f = Split(arg2)
    local text = f[4] or ""
    for k = 5, table.getn(f) do     -- text muze obsahovat strednik
        text = text .. ";" .. f[k]
    end
    if f[2] == "I" then
        Show(ItemTexture(tonumber(f[3])), text)
    elseif f[2] == "S" then
        Show(f[3] and f[3] ~= "" and ("Interface\\Icons\\" .. f[3]) or nil, text)
    end
end)

SLASH_HDPROC1 = "/hdproc"
SlashCmdList["HDPROC"] = function()
    Show("Interface\\Icons\\Spell_Shadow_AnimateDead", "Raise dead: zkouska")
end
