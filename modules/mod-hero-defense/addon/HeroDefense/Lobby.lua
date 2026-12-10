-- Hero Defense: lobby u hradu (navrh "Hero Defense menu", obrazovka 6).
-- Lobby je oblast kolem hradu, hraci se volne pohybuji. Nahore napis LOBBY, vlevo info pred hrou.
-- Pripojeni hraci a tlacitka (Pripojit se / Start hry / Odejit z lobby) jsou v karte Hraci a
-- statistiky (HeroDefense.lua). Jediny hrac hru spusti sam, vice hracu o startu hlasuje (Pause.lua);
-- vsichni se pak teleportuji do svych aren.
-- Stav chodi ze serveru (S a P zpravy addonu), prikazy jdou na server pres
-- SendAddonMessage("HD", "join"|"leave"|"start") (jadro: ChatHandler.cpp).

local SHOW_FOR = 3          -- s po posledni zprave S, pak se lobby schova (hrac odesel)
local TITLE_FONT = "Fonts\\MORPHEUS.TTF"

local L = { count = 0, joined = false, at = 0, phase = nil }

local function split(s)
    local t = {}
    local start = 1
    while true do
        local i = string.find(s, ";", start, 1)
        if not i then
            table.insert(t, string.sub(s, start))
            return t
        end
        table.insert(t, string.sub(s, start, i - 1))
        start = i + 1
    end
end

local function Panel(name, w, h)
    local f = CreateFrame("Frame", name, UIParent)
    f:SetWidth(w)
    f:SetHeight(h)
    HeroDefense_Skin(f)
    f:SetFrameStrata("MEDIUM")
    f:Hide()
    return f
end

local function Title(parent, size)
    local t = parent:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    t:SetFont(TITLE_FONT, size, "OUTLINE")
    t:SetTextColor(1, 0.82, 0)
    t:SetShadowColor(0, 0, 0, 1)
    t:SetShadowOffset(2, -2)
    return t
end

local function Divider(parent, width)
    local t = parent:CreateTexture(nil, "ARTWORK")
    t:SetTexture("Interface\\QuestFrame\\UI-HorizontalBreak")
    t:SetWidth(width)
    t:SetHeight(32)
    return t
end

local function Header(parent, text, width)
    local t = parent:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    t:SetText(text)
    HeroDefense_SkinTitle(parent, t)
    return t
end

-- ---- napis nahore ---------------------------------------------------------------------------

local banner = CreateFrame("Frame", "HeroDefenseLobbyBanner", UIParent)
banner:SetWidth(560)
banner:SetHeight(90)
banner:SetPoint("TOP", UIParent, "TOP", 0, -116)    -- pod horni listou (ta konci na -98)
banner:Hide()
local bannerTitle = Title(banner, 40)
bannerTitle:SetPoint("TOP", banner, "TOP", 0, 0)
bannerTitle:SetText("Lobby")
local bannerLine = Divider(banner, 360)
bannerLine:SetPoint("TOP", bannerTitle, "BOTTOM", 0, 4)
local bannerText = banner:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
bannerText:SetPoint("TOP", bannerLine, "BOTTOM", 0, 6)

-- ---- info vlevo -----------------------------------------------------------------------------

local info = Panel("HeroDefenseLobbyInfo", 260, 170)
info:SetPoint("TOPLEFT", UIParent, "TOPLEFT", 12, -150)    -- okraj 12 px jako chat a statistiky
Header(info, "Pred hrou", 200)
local infoText = info:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
infoText:SetPoint("TOPLEFT", info, "TOPLEFT", 22, -34)
infoText:SetWidth(216)
infoText:SetJustifyH("LEFT")
-- Pocet vln a bossove vlny podle tabulky hd_wave (30 vln, is_boss u 10, 20 a 30).
infoText:SetText("|cffffd100Hra:|r 30 vln, boss ve vlnach 10, 20 a 30\n\n"
    .. "|cffffd100Knihovnik:|r knizky kouzel az ve hre")

-- ---- logika ---------------------------------------------------------------------------------

local function Update()
    local show = L.phase == "L" and GetTime() - L.at < SHOW_FOR
    if not show then
        banner:Hide()
        info:Hide()
        return
    end
    -- Pod kartami (vyber rasy hned po startu) by napis lezel pres jejich nadpis, pod oknem tutorialu
    -- by prosvital jeho zahlavim.
    if (HeroDefense_CardsOpen and HeroDefense_CardsOpen())
        or (HeroDefenseTutorial and HeroDefenseTutorial:IsShown()) then
        banner:Hide()
    else
        banner:Show()
    end
    info:Show()

    if L.count == 0 then
        bannerText:SetText("Pripoj se a spust hru.")
    else
        -- Jediny hrac spousti sam, vice hracu o startu hlasuje (Pause.lua, changelog 70).
        bannerText:SetText(L.count == 1 and "1 hrac pripraven. Spust hru tlacitkem Start hry."
            or L.count .. " hraci pripraveni. O startu hry se hlasuje.")
    end
end

local events = CreateFrame("Frame", "HeroDefenseLobbyEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 then
        return
    end
    local f = split(arg2)
    if f[1] == "S" then
        L.phase = f[2]
        L.at = GetTime()
        L.count = tonumber(f[10]) or 0
        L.joined = f[13] == "1"
        Update()
    end
end)

-- Schovani, kdyz zpravy prestanou chodit (hrac odesel od hradu).
local elapsed = 0
events:SetScript("OnUpdate", function()
    elapsed = elapsed + (arg1 or 0)
    if elapsed > 0.5 then
        elapsed = 0
        if banner:IsShown() or info:IsShown() then
            Update()
        end
    end
end)
