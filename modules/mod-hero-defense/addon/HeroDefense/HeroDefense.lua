-- Hero Defense: UI addon (WoW 1.12, bezi v Benille).
--
-- Kresli horni listu (HP hradu jako "boss bar", vlna, odpocet, nepratele), okenko s goldy
-- hrace a panel statistik hracu (poskozeni hrdinou a vezemi, ziskane goldy, zustatek).
--
-- Data posila server (HdGame::SendHud v core/src/scripts/custom/hd_game_client.cpp) jednou za sekundu
-- jako addon zpravy s prefixem "HD" (udalost CHAT_MSG_ADDON). Pole jsou oddelena strednikem:
--   S;faze;vlna;vln;odpocet;nepratel;hp;maxhp;boss;hracu;moje arena;vysledek;v lobby;stavba (1 = ted jde stavet)
--     faze L = lobby, R = hra bezi, E = konec hry (vysledek: vyhra, prohra, ukonceno)
--     odpocet = s do dalsi vlny, -1 = neodpocitava se; moje arena 0 = hrac neni ve hre
--   P;poradi;jmeno;arena;dmg hrdiny;dmg vezi;goldy ziskane;goldy utracene;goldy ted;zabiti;pruniky;online
--   B;pocet;rasa a T;poradi;jmeno;cena;dmg min;dmg max;interval ms;dosah;splash r;splash %;popis
--     lista vezi (zakladni veze rasy stavby)
--   V;entry;jmeno;uroven;zaplaceno;prodej;muze;dmg min;dmg max;interval ms;dosah;moznosti;duvod;popis
--     a za nim O;poradi;entry;jmeno;cena;popis: panel veze, kterou ma hrac v cili (V;0 = neni vez)
--   IN;prijem;uroven;nejvyssi uroven;cena dalsi urovne;jeji prijem navic;zbyva vyplat;zaklad;odmena;propadla
--     prijem hrace po pristi vlne (zakladni prijem + Pokladnice), Pokladnice a odmena za cistou vlnu
--     (propadla 1 = z areny uz nekdo prosel); penize v copper, cena 0 = nejvyssi uroven, jen ve hre
-- Addon posila serveru (SendAddonMessage "HD", kanal PARTY, server ho zachyti i bez skupiny):
--   I info o vezi v cili, U;entry vylepseni veze v cili, X prodej veze v cili,
--   invest dalsi uroven Pokladnice (tlacitko pod goldy).
-- Goldy hrace v okenku bere addon primo z klienta (GetMoney), aby se menily hned.
--
-- Bez diakritiky: pisma hry 1.12 ceske znaky nemaji.

local HD = {
    state = nil,        -- posledni zprava S (rozdelena na pole)
    stateAt = 0,        -- GetTime() jejiho prijeti (odpocet bezi plynule mezi zpravami)
    players = {},       -- poradi -> hrac ze zpravy P
    towers = {},        -- poradi -> vez ze zpravy T (lista vezi)
    towerCount = 0,
    panel = nil,        -- vez v cili ze zpravy V (panel veze)
    options = {},       -- poradi -> moznost vylepseni ze zpravy O
    count = 0,          -- pocet hracu ve hre (ze zpravy S)
    frozen = false,     -- po konci hry zustanou statistiky posledni hry, dokud nezacne dalsi
    result = nil,       -- vysledek posledni hry
    statsShown = true,  -- panel statistik (prepina tlacitko na liste, krizek a /hd)
    lastMoney = nil,
    income = nil,       -- prijem a Pokladnice ze zpravy IN (jen ve hre)
}

local BAR_WIDTH = 480

-- Jednotny vzhled tlacitek nabidek (vsechna okna addonu): vyska 22 = puvodni vyska textury
-- UIPanelButtonTemplate (jinak se roztahne a deformuje), stejna sirka a pismo.
HD_BUTTON_WIDTH = 120
HD_BUTTON_HEIGHT = 22
function HeroDefense_StyleButton(b, width)
    HeroDefense_SkinButton(b)
    b:SetWidth(width or HD_BUTTON_WIDTH)
    b:SetHeight(HD_BUTTON_HEIGHT)
    if b.SetTextFontObject then
        b:SetTextFontObject(GameFontNormal)
        b:SetHighlightFontObject(GameFontHighlight)
        b:SetDisabledFontObject(GameFontDisable)
    end
end
local STATS_ROWS = 8
local ROW_HEIGHT = 16
local HIDE_AFTER = 5    -- s bez zpravy ze serveru: hrac neni u hry, vse se schova

-- ---- pomocne funkce -------------------------------------------------------------------

local function imod(a, b)
    return a - math.floor(a / b) * b
end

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

-- 1234567 -> "1 234 567"
local function thousands(n)
    local s = tostring(math.floor(tonumber(n) or 0))
    local out = ""
    while string.len(s) > 3 do
        out = " " .. string.sub(s, -3) .. out
        s = string.sub(s, 1, -4)
    end
    return s .. out
end

-- copper -> "12g 50s" (odmeny i ceny vezi jsou v celych silverech)
local function money(c)
    c = tonumber(c) or 0
    local g = math.floor(c / 10000)
    local s = math.floor(imod(c, 10000) / 100)
    if s > 0 then
        return thousands(g) .. "g " .. s .. "s"
    end
    return thousands(g) .. "g"
end

-- Vsechna okna Hero Defense maji ram dialogu WoW (jako Lobby, Talenty a menu), nadpis ve zlatem
-- banneru (Banner).
local function Panel(name, w, h)
    local f = CreateFrame("Frame", name, UIParent)
    f:SetWidth(w)
    f:SetHeight(h)
    HeroDefense_Skin(f)
    f:SetFrameStrata("MEDIUM")
    f:Hide()
    return f
end

-- Stitek nadpisu nad horni hranou panelu (Skin.lua); text nadpisu se presune do nej.
local function Banner(panel, title, width)
    HeroDefense_SkinTitle(panel, title)
end

local function Text(parent, font, point, rel, relPoint, x, y)
    local t = parent:CreateFontString(nil, "OVERLAY", font)
    t:SetPoint(point, rel, relPoint, x, y)
    return t
end

-- ---- horni lista: HP hradu, vlna, stav ----------------------------------------------------

local bar = Panel("HeroDefenseBar", BAR_WIDTH, 82)
bar:SetPoint("TOP", UIParent, "TOP", 0, -16)    -- banner nadpisu presahuje 12 px nad panel

bar.title = Text(bar, "GameFontNormal", "TOP", bar, "TOP", 0, -9)
Banner(bar, bar.title, 320)

local hp = CreateFrame("StatusBar", "HeroDefenseCastleHP", bar)
hp:SetWidth(BAR_WIDTH - 34)
hp:SetHeight(18)
hp:SetPoint("TOP", bar, "TOP", 0, -26)
hp:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
hp:SetMinMaxValues(0, 1)
hp:SetValue(1)
hp.bg = hp:CreateTexture(nil, "BACKGROUND")
hp.bg:SetAllPoints(hp)
hp.bg:SetTexture("Interface\\TargetingFrame\\UI-StatusBar")
hp.bg:SetVertexColor(0.25, 0.05, 0.05, 0.85)
hp.text = Text(hp, "GameFontHighlight", "CENTER", hp, "CENTER", 0, 1)

local statsButton = CreateFrame("Button", "HeroDefenseStatsButton", bar, "UIPanelButtonTemplate")
HeroDefense_StyleButton(statsButton)
statsButton:SetPoint("BOTTOMRIGHT", bar, "BOTTOMRIGHT", -17, 13)

-- Vlna vlevo, stav vpravo az k tlacitku (na stred by do nej delsi text narazel).
bar.wave = Text(bar, "GameFontHighlightSmall", "LEFT", bar, "BOTTOMLEFT", 18, 24)
bar.status = Text(bar, "GameFontNormalSmall", "RIGHT", statsButton, "LEFT", -10, 0)
bar.status:SetJustifyH("RIGHT")
statsButton:SetText("Statistiky")

-- ---- goldy hrace ---------------------------------------------------------------------------

local gold = Panel("HeroDefenseGold", 150, 82)
gold:SetPoint("LEFT", bar, "RIGHT", 10, 0)
gold.icon = gold:CreateTexture(nil, "ARTWORK")
gold.icon:SetWidth(32)
gold.icon:SetHeight(32)
gold.icon:SetPoint("LEFT", gold, "LEFT", 20, -4)
gold.icon:SetTexture("Interface\\Icons\\INV_Misc_Coin_01")
gold.label = Text(gold, "GameFontNormalSmall", "TOPLEFT", gold.icon, "TOPRIGHT", 8, 1)
gold.label:SetText("Goldy")
Banner(gold, gold.label, 150)
gold.value = Text(gold, "GameFontHighlightLarge", "LEFT", gold.icon, "RIGHT", 10, 0)
gold.value:SetTextColor(1, 0.82, 0)
gold.delta = Text(gold, "GameFontNormal", "TOP", gold, "BOTTOM", 0, -2)
-- Prijem (changelog 104, 105): ve hre je ikona s castkou nahore a pod ni tri radky, co hrac dostane po
-- pristi vlne: Pokladnice (koupeny prijem), zakladni prijem za vlnu a odmena za cistou vlnu. Pod okenkem
-- tlacitko Pokladnice (dalsi uroven prijmu). Data posila server radkem IN, jen ve hre (HD.UpdateIncome).
gold.rows = {}
for i, label in pairs({ "Pokladnice", "Za vlnu", "Cista vlna" }) do
    local y = -22 - i * 11
    local row = {
        label = Text(gold, "GameFontNormalSmall", "TOPLEFT", gold, "TOPLEFT", 18, y),
        value = Text(gold, "GameFontHighlightSmall", "TOPRIGHT", gold, "TOPRIGHT", -18, y),
    }
    row.label:SetText(label)
    row.label:Hide()
    row.value:Hide()
    gold.rows[i] = row
end
local invest = CreateFrame("Button", "HeroDefenseInvest", gold, "UIPanelButtonTemplate")
HeroDefense_StyleButton(invest, 150)
invest:SetPoint("TOP", gold, "BOTTOM", 0, 1)        -- prisazene k panelu Goldy (visi z nej)
invest:Hide()

-- ---- prepinac kamery (vlevo od listy, souměrne s goldy) --------------------------------------

-- WoW: puvodni kamera, kolecko odroluje do 50 yd. War view: vysoko nad postavou a vic shora,
-- kolecko do 100 yd. Pohled nastavuje funkce naseho klienta HeroDefense_CameraPose
-- (vzdalenost, sklon dolu ve stupnich); limit kolecka CVar cameraDistanceMax.
local CAMERA_MODES = {
    wow = { label = "Zblizka", max = 50, distance = 15, pitch = 26 },
    war = { label = "Shora", max = 100, distance = 80, pitch = 60 },
}

local camPanel = Panel("HeroDefenseCamera", 150, 82)    -- stejna vyska jako lista a goldy
camPanel:SetPoint("TOPRIGHT", bar, "TOPLEFT", -10, 0)
camPanel.label = Text(camPanel, "GameFontNormalSmall", "TOP", camPanel, "TOP", 0, -10)
camPanel.label:SetText("Kamera")
Banner(camPanel, camPanel.label, 150)
local camButton = CreateFrame("Button", "HeroDefenseCameraButton", camPanel, "UIPanelButtonTemplate")
HeroDefense_StyleButton(camButton)
camButton:SetPoint("TOP", camPanel, "TOP", 0, -22)

-- Ocicko (spectate): kamera se odpoji od hrdiny a lita volne (WASD, Space nahoru, C dolu,
-- Ctrl 5x rychleji). Hrdina stoji, kde stal, a dal bojuje. Veze jdou stavet odkudkoli,
-- plati je hrdina. Funkce naseho klienta HeroDefense_Spectate(zap).
local spectateButton = CreateFrame("Button", "HeroDefenseSpectateButton", camPanel, "UIPanelButtonTemplate")
HeroDefense_StyleButton(spectateButton)
spectateButton:SetPoint("TOP", camButton, "BOTTOM", 0, -3)

-- ---- panel statistik ------------------------------------------------------------------------

-- Karta Hraci a statistiky: v lobby pripojeni hraci a ovladani lobby (Pripojit se / Start hry /
-- Odejit z lobby), ve hre a po ni statistiky. Drive dve okna (panel lobby vpravo a statistiky).
local COLS = {
    { key = "name",   title = "Hrac (arena)", width = 120, justify = "LEFT" },
    { key = "hero",   title = "Hrdina",       width = 66,  justify = "RIGHT" },
    { key = "tower",  title = "Jednotky",     width = 70,  justify = "RIGHT" },
    { key = "earned", title = "Vydelano",    width = 70,  justify = "RIGHT" },
    { key = "gold",   title = "Goldy",        width = 70,  justify = "RIGHT" },
    { key = "kills",  title = "Zabiti",       width = 50,  justify = "RIGHT" },
}
local MAX_PLAYERS = 8
local LOBBY_FOOTER = 54     -- vyska spodku karty s tlacitky lobby
local STATS_PAD = 20        -- okraj tabulky vlevo i vpravo (ram okna ma 12)

-- Nasich 5 class podle id class a jejich barvy (jmena hracu v lobby).
local CLASS_COLORS = {
    [1] = { 0.78, 0.61, 0.43 },     -- Melee
    [3] = { 0.67, 0.83, 0.45 },     -- Ranged
    [7] = { 0.0, 0.44, 0.87 },      -- Shaman
    [8] = { 0.25, 0.78, 0.92 },     -- Spell
    [9] = { 0.53, 0.53, 0.93 },     -- DoT
}

local statsWidth = 2 * STATS_PAD
for i = 1, table.getn(COLS) do statsWidth = statsWidth + COLS[i].width end
local stats = Panel("HeroDefenseStats", statsWidth, 100)
stats:SetPoint("BOTTOMRIGHT", UIParent, "BOTTOMRIGHT", -12, 12)
stats:SetMovable(true)
stats:EnableMouse(true)
stats:RegisterForDrag("LeftButton")
stats:SetScript("OnDragStart", function() this:StartMoving() end)
stats:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
stats.title = Text(stats, "GameFontNormal", "TOPLEFT", stats, "TOPLEFT", 12, -11)
stats.title:SetText("Hraci a statistiky")
Banner(stats, stats.title, 300)
stats.result = Text(stats, "GameFontHighlightSmall", "TOPRIGHT", stats, "TOPRIGHT", -40, -18)

local close = CreateFrame("Button", "HeroDefenseStatsClose", stats, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", stats, "TOPRIGHT", -6, -6)

local function MakeRow(y, font)
    local row = {}
    local x = STATS_PAD
    for i = 1, table.getn(COLS) do
        local c = COLS[i]
        local fs = stats:CreateFontString(nil, "OVERLAY", font)
        fs:SetWidth(c.width)
        fs:SetHeight(14)
        fs:SetJustifyH(c.justify)
        fs:SetPoint("TOPLEFT", stats, "TOPLEFT", x, y)
        row[c.key] = fs
        x = x + c.width
    end
    return row
end

local function SetRow(row, values, r, g, b)
    for i = 1, table.getn(COLS) do
        local key = COLS[i].key
        row[key]:SetText(values[key] or "")
        if r then
            row[key]:SetTextColor(r, g, b)
        end
    end
end

stats.header = MakeRow(-32, "GameFontNormalSmall")
for i = 1, table.getn(COLS) do
    stats.header[COLS[i].key]:SetText(COLS[i].title)
end
stats.rows = {}
for i = 1, STATS_ROWS do
    stats.rows[i] = MakeRow(-32 - ROW_HEIGHT * i, "GameFontHighlightSmall")
end
stats.total = MakeRow(-32 - ROW_HEIGHT * (STATS_ROWS + 1), "GameFontNormalSmall")

-- Obchod s hracem: ramecek cile a ramecky party WoW (jejich nabidka Trade) jsou v Hero Defense
-- schovane (Unit.lua, Blizzard.lua). Obchod otevre pravy klik na hrace ve Statistikach nebo /obchod.
-- Server chce hrace do 10 yd (jinak hlasi, ze je moc daleko).
function HeroDefense_Trade(name)
    if name and name ~= "" then
        if string.lower(name) == string.lower(UnitName("player") or "") then
            return
        end
        TargetByName(name, true)
        if not (UnitExists("target") and UnitIsPlayer("target")
                and string.lower(UnitName("target") or "") == string.lower(name)) then
            UIErrorsFrame:AddMessage("Hrac " .. name .. " neni poblize.", 1, 0.1, 0.1)
            return
        end
    elseif not (UnitExists("target") and UnitIsPlayer("target") and not UnitIsUnit("target", "player")) then
        DEFAULT_CHAT_FRAME:AddMessage("|cffffd100Obchod:|r /obchod Jmeno, nebo zamer hrace a /obchod. "
            .. "Taky pravy klik na hrace ve Statistikach.")
        return
    end
    InitiateTrade("target")
end

-- Centralni log (server hd_log.h, HeroDefense.log): chyby Lua posle addon serveru jako LOG;L;text.
-- Puvodni obsluha chyb (okno chyby) zustava. Stejnou chybu jen jednou, nejvys 5 za minutu.
do
    local previous = geterrorhandler and geterrorhandler()
    local sent, minute, count = {}, 0, 0
    if seterrorhandler then
        seterrorhandler(function(msg)
            local text = tostring(msg or "?")
            if not sent[text] then
                sent[text] = true
                local now = GetTime()
                if now - minute >= 60 then
                    minute, count = now, 0
                end
                if count < 5 then
                    count = count + 1
                    pcall(SendAddonMessage, "HD", "LOG;L;" .. string.sub(string.gsub(text, "[%c]", " "), 1, 220), "PARTY")
                end
            end
            if previous then
                return previous(msg)
            end
        end)
    end
end

SLASH_HERODEFENSETRADE1 = "/obchod"
SLASH_HERODEFENSETRADE2 = "/trade"
SlashCmdList["HERODEFENSETRADE"] = function(msg)
    HeroDefense_Trade(string.gsub(msg or "", "^%s*(.-)%s*$", "%1"))
end

-- Neviditelne tlacitko pres kazdy radek hrace: pravy klik = obchod. Tazeni levym tlacitkem dal
-- posouva okno (tlacitko by ho jinak chytlo). Videt (a chytat mys) je jen u radku s hracem, se kterym
-- jde obchodovat (HD.UpdateStats): driv bylo vsech 8 porad, takze lezely i pres tlacitka lobby a pod
-- kartou, kde braly kliknuti do sveta (changelog 108).
for i = 1, STATS_ROWS do
    local hit = CreateFrame("Button", "HeroDefenseStatsRow" .. i, stats)
    hit:Hide()
    hit:SetHeight(ROW_HEIGHT)
    hit:SetPoint("TOPLEFT", stats, "TOPLEFT", STATS_PAD, -32 - ROW_HEIGHT * i)
    hit:SetPoint("TOPRIGHT", stats, "TOPRIGHT", -STATS_PAD, -32 - ROW_HEIGHT * i)
    hit:RegisterForClicks("RightButtonUp")
    hit:RegisterForDrag("LeftButton")
    hit:SetScript("OnDragStart", function() stats:StartMoving() end)
    hit:SetScript("OnDragStop", function() stats:StopMovingOrSizing() end)
    hit:SetScript("OnClick", function()
        if this.player then
            HeroDefense_Trade(this.player)
        end
    end)
    -- Predmet pretazeny na hrace: obchod rovnou s nim ve slotu (jako na ramecek cile WoW).
    hit:SetScript("OnReceiveDrag", function()
        if this.player and CursorHasItem() then
            TargetByName(this.player, true)
            if UnitExists("target") and string.lower(UnitName("target") or "") == string.lower(this.player) then
                DropItemOnUnit("target")
            else
                UIErrorsFrame:AddMessage("Hrac " .. this.player .. " neni poblize.", 1, 0.1, 0.1)
            end
        end
    end)
    hit:SetScript("OnEnter", function()
        if this.player then
            GameTooltip:SetOwner(this, "ANCHOR_TOPLEFT")
            GameTooltip:SetText(this.player)
            GameTooltip:AddLine("Pravy klik: obchod (do 10 yd)", 1, 1, 1)
            GameTooltip:AddLine("Pretazeny predmet: obchod s nim", 1, 1, 1)
            GameTooltip:Show()
        end
    end)
    hit:SetScript("OnLeave", function() GameTooltip:Hide() end)
    stats.rows[i].hit = hit
end
-- Text misto radku, kdyz v lobby ani ve hre nikdo neni (jinak by tlacitko Statistiky "nic nedelalo").
stats.empty = Text(stats, "GameFontHighlightSmall", "TOPLEFT", stats, "TOPLEFT", STATS_PAD, -32 - ROW_HEIGHT)
stats.empty:SetText("Zatim zadni hraci.")
stats.empty:Hide()

-- V lobby pod pripojenymi hraci: kdo je na serveru online, ale do lobby se nepripojil (zprava O ze
-- serveru). Jmena v barve class ve ctyrech sloupcich; co se nevejde, shrne radek "a dalsich N".
local ONLINE_COLS = 4
local ONLINE_SLOTS = 16
local ONLINE_GAP = 10       -- mezera nad oddilem
stats.onlineTitle = stats:CreateFontString("HeroDefenseStatsOnlineTitle", "OVERLAY", "GameFontNormalSmall")
stats.onlineTitle:Hide()
stats.onlineNames = {}
for i = 1, ONLINE_SLOTS do
    local fs = stats:CreateFontString("HeroDefenseStatsOnline" .. i, "OVERLAY", "GameFontHighlightSmall")
    fs:SetWidth((statsWidth - 2 * STATS_PAD) / ONLINE_COLS)
    fs:SetHeight(14)
    fs:SetJustifyH("LEFT")
    fs:Hide()
    stats.onlineNames[i] = fs
end

-- Rozlozi oddil online hracu od vysky top (px od horniho okraje karty) a vrati, kolik zabral.
local function LayoutOnline(lobby, top)
    local list = HD.online or {}
    if not lobby then
        stats.onlineTitle:Hide()
        for i = 1, ONLINE_SLOTS do stats.onlineNames[i]:Hide() end
        return 0
    end
    local total = HD.onlineTotal or 0
    local y = -(top + ONLINE_GAP)
    stats.onlineTitle:ClearAllPoints()
    stats.onlineTitle:SetPoint("TOPLEFT", stats, "TOPLEFT", STATS_PAD, y)
    if total == 0 then
        stats.onlineTitle:SetText("Online mimo lobby: nikdo dalsi")
    else
        stats.onlineTitle:SetText("Online mimo lobby: " .. total .. "  |cffaaaaaa(nepripojeni, hrat nebudou)|r")
    end
    stats.onlineTitle:Show()
    local shown = table.getn(list)
    -- Kdyz se vsichni nevejdou, posledni misto rekne, kolik jich zbyva.
    local more = total > ONLINE_SLOTS and (total - (ONLINE_SLOTS - 1)) or 0
    if shown > ONLINE_SLOTS then shown = ONLINE_SLOTS end
    if more > 0 then shown = ONLINE_SLOTS end
    local colWidth = (statsWidth - 2 * STATS_PAD) / ONLINE_COLS
    for i = 1, ONLINE_SLOTS do
        local fs = stats.onlineNames[i]
        if i <= shown then
            local col = math.fmod(i - 1, ONLINE_COLS)
            local row = math.floor((i - 1) / ONLINE_COLS)
            fs:ClearAllPoints()
            fs:SetPoint("TOPLEFT", stats, "TOPLEFT", STATS_PAD + col * colWidth, y - ROW_HEIGHT * (row + 1))
            if more > 0 and i == ONLINE_SLOTS then
                fs:SetText("a dalsich " .. more)
                fs:SetTextColor(0.67, 0.67, 0.67)
            else
                local p = list[i]
                local cc = p and CLASS_COLORS[p.class]
                fs:SetText(p and p.name or "")
                if cc then fs:SetTextColor(cc[1], cc[2], cc[3]) else fs:SetTextColor(1, 1, 1) end
            end
            fs:Show()
        else
            fs:Hide()
        end
    end
    local rows = math.floor((shown + ONLINE_COLS - 1) / ONLINE_COLS)
    return ONLINE_GAP + ROW_HEIGHT * (rows + 1)
end

-- Spodek karty v lobby: tlacitka lobby (prikazy serveru join / start / leave, jadro ChatHandler.cpp).
stats.note = Text(stats, "GameFontHighlightSmall", "BOTTOM", stats, "BOTTOM", 0, 44)
stats.note:SetText("Hru spusti kdokoli z pripojenych, vsichni se pak teleportuji do svych aren.")
-- Pevna mista: vlevo Pripojit se / Start hry, vpravo Odejit z lobby (sede, dokud hrac neni pripojeny).
-- Driv bylo Pripojit se samo na stredu a po pripojeni se zmenilo ve dve tlacitka vedle sebe: druhe
-- kliknuti na stejne misto pak padlo na Odejit z lobby (prava pulka), na Start hry (leva pulka), nebo
-- do mezery mezi nimi, a vypadalo to, ze tlacitko nereaguje na cele plose (backlog 22, changelog 108).
-- Po kliknuti obe na LOBBY_CLICK_GAP s zesednou, at dvojklik nespusti hned dalsi prikaz.
local LOBBY_CLICK_GAP = 0.6
stats.main = CreateFrame("Button", "HeroDefenseLobbyMain", stats, "UIPanelButtonTemplate")
HeroDefense_StyleButton(stats.main)
stats.main:SetPoint("BOTTOMRIGHT", stats, "BOTTOM", -5, 16)
stats.leave = CreateFrame("Button", "HeroDefenseLobbyLeave", stats, "UIPanelButtonTemplate")
HeroDefense_StyleButton(stats.leave)
stats.leave:SetPoint("BOTTOMLEFT", stats, "BOTTOM", 5, 16)
stats.leave:SetText("Odejit z lobby")
-- Tlacitka lobby nad okny, ktera kartu muzou prekryvat (Poskozeni, nahled vlny u praveho kraje):
-- jinak kliknuti na cast tlacitka chytne ramec pres nej (backlog 22).
stats.main:SetFrameStrata("HIGH")
stats.leave:SetFrameStrata("HIGH")

-- ---- lista vezi (stavba kliknutim, cena a staty v tooltipu) ----------------------------------

local TOWER_SLOTS = 7
-- Sirku a polohu (tesne nad spodni listou, stejne siroka) nastavuje Layout.lua; s ni se i
-- presouva (Frames.lua).
local towerBar = Panel("HeroDefenseTowerBar", 24 + TOWER_SLOTS * 56, 104)
towerBar:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 150)
towerBar.title = Text(towerBar, "GameFontNormalSmall", "TOP", towerBar, "TOP", 0, -9)
Banner(towerBar, towerBar.title, 220)
towerBar.hint = Text(towerBar, "GameFontHighlightSmall", "CENTER", towerBar, "CENTER", 0, -6)
towerBar.hint:SetWidth(150)
towerBar.buttons = {}
for i = 1, TOWER_SLOTS do
    local b = CreateFrame("Button", "HeroDefenseTower" .. i, towerBar)
    b:SetWidth(44)
    b:SetHeight(44)
    b:SetPoint("TOP", towerBar, "TOP", (i - (TOWER_SLOTS + 1) / 2) * 56, -28)   -- vycentrovane
    b:SetID(i)
    b.icon = b:CreateTexture(nil, "ARTWORK")
    b.icon:SetAllPoints(b)
    b:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
    b.key = Text(b, "GameFontHighlightSmall", "TOPLEFT", b, "TOPLEFT", 3, -3)
    b.cost = Text(b, "GameFontNormalSmall", "TOP", b, "BOTTOM", 0, -4)
    b:Hide()
    towerBar.buttons[i] = b
end

-- ---- panel veze v cili (vylepseni a prodej) ----------------------------------------------------

local PANEL_WIDTH = 320
local OPTION_SLOTS = 3
local towerPanel = Panel("HeroDefenseTowerPanel", PANEL_WIDTH, 120)
towerPanel:SetPoint("BOTTOM", towerBar, "TOP", 0, 18)    -- nad bannerem listy vezi
towerPanel:SetMovable(true)
towerPanel:EnableMouse(true)
towerPanel:RegisterForDrag("LeftButton")
towerPanel:SetScript("OnDragStart", function() this:StartMoving() end)
towerPanel:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
towerPanel.title = Text(towerPanel, "GameFontNormal", "TOPLEFT", towerPanel, "TOPLEFT", 18, -17)
towerPanel.tier = Text(towerPanel, "GameFontHighlightSmall", "TOPRIGHT", towerPanel, "TOPRIGHT", -18, -18)
towerPanel.stats = Text(towerPanel, "GameFontHighlightSmall", "TOPLEFT", towerPanel.title, "BOTTOMLEFT", 0, -5)
towerPanel.desc = Text(towerPanel, "GameFontNormalSmall", "TOPLEFT", towerPanel.stats, "BOTTOMLEFT", 0, -5)
towerPanel.desc:SetWidth(PANEL_WIDTH - 36)
towerPanel.desc:SetJustifyH("LEFT")
towerPanel.reason = Text(towerPanel, "GameFontNormalSmall", "TOPLEFT", towerPanel.desc, "BOTTOMLEFT", 0, -5)
towerPanel.reason:SetWidth(PANEL_WIDTH - 24)
towerPanel.reason:SetJustifyH("LEFT")
towerPanel.reason:SetTextColor(1, 0.3, 0.3)
towerPanel.options = {}
for i = 1, OPTION_SLOTS do
    local b = CreateFrame("Button", "HeroDefenseUpgrade" .. i, towerPanel, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(b, PANEL_WIDTH - 24)
    b:SetID(i)
    b:Hide()
    towerPanel.options[i] = b
end
towerPanel.sell = CreateFrame("Button", "HeroDefenseSell", towerPanel, "UIPanelButtonTemplate")
HeroDefense_StyleButton(towerPanel.sell, PANEL_WIDTH - 24)

-- ---- banner notifikaci pod listou hradu ---------------------------------------------------------
-- Ohlaseni vlny, bosse, odmeny, smrti a dalsi hlasky serveru (HdNotice, Announce; zpravy N a NW)
-- pod listou hradu (a pod panelem bosse nebo hlasovani, kdyz jsou videt).
-- U ohlaseni vlny model nepritele (PlayerModel:SetDisplayInfo, klient Benilla) a ikony roli
-- nepratel jako u ukazatelu zivotu. Chyby (druh X) a pruniky k hradu jsou mensi radky pod nim.
-- Do chatu hlasky pise server (yell hradu nebo systemova zprava), tady jsou jen na oci.
-- Pismo stejne jako v oknech (pismo GameFontNormal, Friz Quadrata), jen vetsi nez jejich 12 a 10, at je
-- hlaska videt: hlavni text 18, popisky roli 13, radky pod bannerem 15 (changelog 115). Predtim Barlow
-- Condensed: ExtraBold 36 / 20 / 24 (moc velke a tucne), pak Regular 12 / 10 / 12 (moc male a jine pismo
-- nez okna). Soubory Fonts\BarlowCondensed-*.ttf uz addon nepouziva.

local NOTICE_FONT = (GameFontNormal and GameFontNormal:GetFont()) or "Fonts\\FRIZQT__.TTF"
local NOTICE_SIZE = 18      -- hlavni text
local ROLE_SIZE = 13        -- popisky roli
local LINE_SIZE = 15        -- chyba a prunik pod bannerem
-- Banner je nejvys tak siroky jako lista hradu s okrajem, pod kterou stoji; delsi text se zalomi.
-- Drive mel radek az 820 px a banner zakryval tlacitko Investovat pod panelem Goldy (backlog 5).
local NOTICE_WIDTH = BAR_WIDTH + 20 -- nejsirsi banner
local NOTICE_MIN = 380      -- nejuzsi banner
local NOTICE_PAD = 48       -- okraj vlevo a vpravo (tam pruh prechazi do pruhledna)
local NOTICE_MAX = NOTICE_WIDTH - NOTICE_PAD * 2    -- nejsirsi radek textu bez modelu
local NOTICE_VPAD = 12      -- okraj nahore a dole
local MODEL_SIZE = 92       -- model nepritele vlevo od textu
local MODEL_GAP = 14
local ROLE_ICON = 20
local NOTICE_FADE_IN = 0.15
local NOTICE_FADE_OUT = 0.7

-- Role nepratel (server HdEnemyRole, stejne ikony jako u ukazatelu zivotu v klientu).
local ROLES = {
    S = { icon = "Interface\\Icons\\INV_Sword_04", label = "Utocnici" },
    D = { icon = "Interface\\Icons\\INV_Shield_06", label = "Tanci" },
    H = { icon = "Interface\\Icons\\Spell_ChargePositive", label = "Lecitele" },
    A = { icon = "Interface\\Icons\\Ability_BackStab", label = "Assassini" },
    -- Strelci utoci z dalky, oslabovaci snizuji poskozeni jednotek kolem sebe (changelog 25).
    R = { icon = "Interface\\Icons\\INV_Weapon_Bow_07", label = "Strelci" },
    W = { icon = "Interface\\Icons\\Spell_Shadow_Cripple", label = "Oslabovaci" },
    B = { icon = "Interface\\TargetingFrame\\UI-TargetingFrame-Skull", label = "Boss" },
    -- Miniboss (vlastnost elite ve vlne): u ukazatele zivotu ma lebku jako boss, v banneru vlastni popisek.
    M = { icon = "Interface\\TargetingFrame\\UI-TargetingFrame-Skull", label = "Minibossove" },
}
-- Druh hlasky: barva textu a linek, jak dlouho visi (s). W vlna a info, A assassini, B boss,
-- E konec hry, L hrac si zavolal elitu (oranzove jako Legendary), X chyba (jen radek pod bannerem).
local NOTICE_KINDS = {
    W = { color = { 1, 0.82, 0.25 }, time = 5 },
    A = { color = { 1, 0.2, 0.15 }, time = 8 },
    L = { color = { 1, 0.5, 0 }, time = 7 },
    B = { color = { 1, 0.38, 0.3 }, time = 6 },
    E = { color = { 1, 1, 1 }, time = 9 },
}

local notice = CreateFrame("Frame", "HeroDefenseNotice", UIParent)
notice:SetWidth(NOTICE_MIN)
notice:SetHeight(60)
notice:SetPoint("TOP", UIParent, "TOP", 0, -110)
notice:SetFrameStrata("HIGH")
notice:Hide()

-- Pruh ze tri dilu: vlevo prechod z pruhledna, uprostred plny, vpravo prechod do pruhledna.
-- edge nil = cela vyska banneru, "TOP" / "BOTTOM" = linka dane vysky u horni / dolni hrany.
local function Strip(layer, edge, height)
    local s = {}
    for i = 1, 3 do
        s[i] = notice:CreateTexture(nil, layer)
        -- Bila textura ze souboru, ne barva SetTexture(1, 1, 1, 1): klient benilla-wotlk prechod
        -- pruhlednosti (SetGradientAlpha) na barevne texture nekresli a okraje banneru byly bile.
        s[i]:SetTexture("Interface\\Buttons\\WHITE8X8")
    end
    local a, b = "TOP", "BOTTOM"
    if edge then
        a, b = edge, edge
    end
    s[1]:SetPoint(a .. "LEFT", notice, a .. "LEFT", 0, 0)
    s[1]:SetPoint(b .. "RIGHT", notice, b .. "LEFT", NOTICE_PAD, 0)
    s[2]:SetPoint(a .. "LEFT", notice, a .. "LEFT", NOTICE_PAD, 0)
    s[2]:SetPoint(b .. "RIGHT", notice, b .. "RIGHT", -NOTICE_PAD, 0)
    s[3]:SetPoint(a .. "LEFT", notice, a .. "RIGHT", -NOTICE_PAD, 0)
    s[3]:SetPoint(b .. "RIGHT", notice, b .. "RIGHT", 0, 0)
    if height then
        for i = 1, 3 do
            s[i]:SetHeight(height)
        end
    end
    return s
end

local function StripColor(s, r, g, b, a)
    s[1]:SetGradientAlpha("HORIZONTAL", r, g, b, 0, r, g, b, a)
    s[2]:SetVertexColor(r, g, b, a)
    s[3]:SetGradientAlpha("HORIZONTAL", r, g, b, a, r, g, b, 0)
end

notice.bg = Strip("BACKGROUND")
StripColor(notice.bg, 0.02, 0.02, 0.03, 0.78)
notice.top = Strip("BORDER", "TOP", 2)
notice.bottom = Strip("BORDER", "BOTTOM", 2)

-- outline: radky pod bannerem nemaji tmavy pruh, proto obrys; text v banneru ma jen stin jako pismo oken.
local function NoticeFont(fs, size, outline)
    if outline then
        fs:SetFont(NOTICE_FONT, size, "OUTLINE")
    else
        fs:SetFont(NOTICE_FONT, size)
    end
    fs:SetShadowColor(0, 0, 0, 0.9)
    fs:SetShadowOffset(1, -1)
end

notice.main = notice:CreateFontString(nil, "OVERLAY")
NoticeFont(notice.main, NOTICE_SIZE)

-- Model nepritele vlny (jen klient Benilla umi SetDisplayInfo, jinak zustane schovany).
notice.model = CreateFrame("PlayerModel", "HeroDefenseNoticeModel", notice)
notice.model:SetWidth(MODEL_SIZE)
notice.model:SetHeight(MODEL_SIZE)
notice.model:Hide()

-- Ikony roli s popisky pod hlavnim textem.
notice.roles = {}
for i = 1, 5 do
    local icon = notice:CreateTexture(nil, "ARTWORK")
    icon:SetWidth(ROLE_ICON)
    icon:SetHeight(ROLE_ICON)
    icon:SetTexCoord(0.07, 0.93, 0.07, 0.93)
    icon:Hide()
    local label = notice:CreateFontString(nil, "OVERLAY")
    NoticeFont(label, ROLE_SIZE)
    label:SetTextColor(0.92, 0.92, 0.92)
    label:Hide()
    notice.roles[i] = { icon = icon, label = label }
end

-- Mensi radky pod bannerem: chyba (X) a pruniky k hradu. Vlastni ramec, aby byly videt i bez
-- banneru (pak stoji na jeho miste).
local lines = CreateFrame("Frame", "HeroDefenseNoticeLines", UIParent)
lines:SetWidth(NOTICE_WIDTH)
lines:SetHeight(LINE_SIZE * 2 + 10)
lines:SetFrameStrata("HIGH")
lines.err = lines:CreateFontString(nil, "OVERLAY")
NoticeFont(lines.err, LINE_SIZE, true)
lines.err:SetPoint("TOP", lines, "TOP", 0, 0)
lines.err:SetWidth(NOTICE_WIDTH)     -- delsi radek se zalomi, at nezasahuje pod panel Goldy
lines.err:SetTextColor(1, 0.32, 0.25)
lines.leak = lines:CreateFontString(nil, "OVERLAY")
NoticeFont(lines.leak, LINE_SIZE, true)
lines.leak:SetWidth(NOTICE_WIDTH)
lines.leak:SetTextColor(1, 0.3, 0.3)

-- Banner stoji pod nejnizsim videtelnym z: lista hradu, panel bosse, hlasovani o pauze. Mimo hru
-- (nic z toho neni videt) nahore uprostred.
local NOTICE_ANCHORS = { "HeroDefenseBar", "HeroDefenseReady", "HeroDefenseBossBar", "HeroDefensePauseVote" }
local function PlaceNotice()
    local anchor, bottom = nil, nil
    for _, name in pairs(NOTICE_ANCHORS) do
        local f = getglobal(name)
        if f and f:IsShown() and f:GetBottom() then
            local b = f:GetBottom() * f:GetEffectiveScale()
            if not bottom or b < bottom then
                anchor, bottom = f, b
            end
        end
    end
    if notice.anchor ~= (anchor or UIParent) then
        notice.anchor = anchor or UIParent
        notice:ClearAllPoints()
        if anchor then
            notice:SetPoint("TOP", anchor, "BOTTOM", 0, -12)
        else
            notice:SetPoint("TOP", UIParent, "TOP", 0, -110)
        end
    end
    local below = notice:IsShown() and notice or (anchor or UIParent)
    if lines.below ~= below then
        lines.below = below
        lines:ClearAllPoints()
        if below == UIParent then
            lines:SetPoint("TOP", UIParent, "TOP", 0, -110)
        else
            lines:SetPoint("TOP", below, "BOTTOM", 0, -8)
        end
    end
    -- Prunik pod chybou, kdyz je chyba videt, jinak na jejim miste.
    lines.leak:ClearAllPoints()
    if lines.err:GetText() and lines.err:GetText() ~= "" then
        lines.leak:SetPoint("TOP", lines.err, "BOTTOM", 0, -4)
    else
        lines.leak:SetPoint("TOP", lines, "TOP", 0, 0)
    end
end
HD.PlaceNotice = PlaceNotice

-- Rozlozeni banneru: [model] [hlavni text / ikony roli], sirka podle textu, nejvys NOTICE_WIDTH.
local function LayoutNotice(display, roles)
    local hasModel = display and display > 0 and notice.model.SetDisplayInfo ~= nil
    local left = hasModel and (MODEL_SIZE + MODEL_GAP) or 0
    local textMax = NOTICE_MAX - left
    local main = notice.main
    main:SetWidth(textMax)
    local textW = main:GetStringWidth() or textMax
    local rows = math.ceil(textW / textMax)
    if rows < 1 then
        rows = 1
    end
    if textW < textMax then
        main:SetWidth(textW + 4)
    end
    local mainW = math.min(textW + 4, textMax)
    -- Zalomeni po slovech muze dat o radek vic, nez vychazi z delky textu.
    local mainH = math.max(rows * (NOTICE_SIZE + 4), (main.GetStringHeight and main:GetStringHeight() or 0) + 2)

    -- Role: ikona a popisek, za sebou.
    local roleW = 0
    local count = 0
    for i = 1, 5 do
        local slot = notice.roles[i]
        local def = roles and ROLES[string.sub(roles, i, i)]
        if def then
            count = count + 1
            slot.icon:SetTexture(def.icon)
            slot.label:SetText(def.label)
            slot.icon:Show()
            slot.label:Show()
            if count > 1 then
                roleW = roleW + 18
            end
            slot.x = roleW
            roleW = roleW + ROLE_ICON + 6 + (slot.label:GetStringWidth() or 60)
        else
            slot.icon:Hide()
            slot.label:Hide()
            slot.x = nil
        end
    end
    local roleH = count > 0 and (ROLE_ICON + 8) or 0

    local blockW = math.max(mainW, roleW)
    local blockH = mainH + roleH
    local h = math.max(blockH, hasModel and MODEL_SIZE or 0) + NOTICE_VPAD * 2
    local w = math.max(NOTICE_MIN, NOTICE_PAD * 2 + left + blockW)
    notice:SetWidth(w)
    notice:SetHeight(h)

    -- Blok textu na stred volneho mista (vpravo od modelu), svisle na stred banneru.
    local x0 = (w - left - blockW) / 2 + left
    local y0 = -(h - blockH) / 2
    main:ClearAllPoints()
    main:SetJustifyH(hasModel and "LEFT" or "CENTER")
    main:SetPoint("TOPLEFT", notice, "TOPLEFT", x0 + (blockW - mainW) / 2 * (hasModel and 0 or 1), y0)
    local rx = x0 + (hasModel and 0 or (blockW - roleW) / 2)
    for i = 1, 5 do
        local slot = notice.roles[i]
        if slot.x then
            slot.icon:ClearAllPoints()
            slot.icon:SetPoint("TOPLEFT", notice, "TOPLEFT", rx + slot.x, y0 - mainH - 6)
            slot.label:ClearAllPoints()
            slot.label:SetPoint("LEFT", slot.icon, "RIGHT", 6, 0)
        end
    end

    if hasModel then
        notice.model:ClearAllPoints()
        notice.model:SetPoint("LEFT", notice, "LEFT", (w - left - blockW) / 2, 0)
        notice.model:Show()
        notice.model:SetDisplayInfo(display)
        notice.model:SetRotation(0.6)
    else
        notice.model:Hide()
    end
end

notice:SetScript("OnUpdate", function()
    local now = GetTime()
    local shown = now - (notice.shownAt or now)
    local left = (notice.untilTime or now) - now
    if left <= 0 then
        notice:Hide()
        PlaceNotice()
        return
    end
    local a = 1
    if shown < NOTICE_FADE_IN then
        a = shown / NOTICE_FADE_IN
    end
    if left < NOTICE_FADE_OUT then
        a = math.min(a, left / NOTICE_FADE_OUT)
    end
    -- Pod kartami (kresli je klient nahore uprostred) by banner lezel pres jejich nadpis.
    if HeroDefense_CardsOpen and HeroDefense_CardsOpen() then
        a = 0
    end
    notice:SetAlpha(a)
end)

-- ---- vykresleni -----------------------------------------------------------------------------

function HD.UpdateGold()
    local m = GetMoney()
    gold.value:SetText(money(m))
    if HD.lastMoney and m ~= HD.lastMoney then
        local d = m - HD.lastMoney
        if d > 0 then
            gold.delta:SetText("|cff30ff30+" .. money(d) .. "|r")
        else
            gold.delta:SetText("|cffff5050-" .. money(-d) .. "|r")
        end
        HD.deltaUntil = GetTime() + 2
    end
    HD.lastMoney = m
    HD.UpdateIncome()   -- tlacitko Pokladnice podle goldu
end

-- Prijem a Pokladnice (zprava IN). Mimo hru nic: velka ikona a castka na stredu jako driv. Ve hre mala
-- ikona s castkou nahore a tri radky: Pokladnice a zakladni prijem (zelene, prijdou vzdy) a odmena za
-- cistou vlnu (zlata; cervene "propadla", kdyz z areny uz nekdo prosel; "-" u bosse a posledni vlny).
-- Tlacitko je vzdy klikaci, jen zesedne, kdyz investovat nejde (malo goldu, bezi vlna, nejvyssi
-- uroven): server pak odpovi, proc to nejde.
function HD.UpdateIncome()
    local inc = HD.income
    gold.icon:ClearAllPoints()
    gold.value:ClearAllPoints()
    gold.delta:ClearAllPoints()
    if not inc then
        gold.icon:SetWidth(32)
        gold.icon:SetHeight(32)
        gold.icon:SetPoint("LEFT", gold, "LEFT", 20, -4)
        gold.value:SetPoint("LEFT", gold.icon, "RIGHT", 10, 0)
        gold.delta:SetPoint("TOP", gold, "BOTTOM", 0, -2)
        for i = 1, 3 do
            gold.rows[i].label:Hide()
            gold.rows[i].value:Hide()
        end
        invest:Hide()
        return
    end
    gold.icon:SetWidth(20)
    gold.icon:SetHeight(20)
    gold.icon:SetPoint("TOPLEFT", gold, "TOPLEFT", 18, -10)
    gold.value:SetPoint("LEFT", gold.icon, "RIGHT", 6, 0)
    local function plus(c)
        return c > 0 and ("|cff30ff30+" .. money(c) .. "|r") or "|cff999999+0g|r"
    end
    gold.rows[1].value:SetText(plus(inc.now - inc.base))
    gold.rows[2].value:SetText(plus(inc.base))
    if inc.reward <= 0 then
        gold.rows[3].value:SetText("|cff999999-|r")
    elseif inc.breached then
        gold.rows[3].value:SetText("|cffff5050propadla|r")
    else
        gold.rows[3].value:SetText("|cffffd100+" .. money(inc.reward) .. "|r")
    end
    for i = 1, 3 do
        gold.rows[i].label:Show()
        gold.rows[i].value:Show()
    end
    gold.delta:SetPoint("TOP", invest, "BOTTOM", 0, -2)
    local ready = false
    if inc.cost > 0 then
        invest:SetText("Investovat " .. money(inc.cost))
        ready = HD.state and HD.state[14] ~= "0" and inc.left > 0 and GetMoney() >= inc.cost
    else
        invest:SetText("Pokladnice " .. inc.level .. "/" .. inc.max)
    end
    invest:SetAlpha(ready and 1 or 0.55)
    invest:Show()
end

function HD.InvestTooltip(btn)
    local inc = HD.income
    if not inc then
        return
    end
    GameTooltip:SetOwner(btn, "ANCHOR_RIGHT")
    GameTooltip:AddLine("Pokladnice (uroven " .. inc.level .. " z " .. inc.max .. ")", 1, 1, 1)
    GameTooltip:AddDoubleLine("Prijem po kazde vlne", money(inc.now), 1, 0.82, 0, 1, 1, 1)
    if inc.cost > 0 and inc.gain > 0 then
        GameTooltip:AddDoubleLine("Dalsi uroven", "+" .. money(inc.gain) .. " za " .. money(inc.cost), 1, 0.82, 0, 1, 1, 1)
        local back = math.ceil(inc.cost / inc.gain)
        if inc.left >= back then
            GameTooltip:AddLine("Vrati se za " .. back .. " vln, do konce hry zbyva " .. inc.left .. " vyplat.", 0.9, 0.9, 0.9, 1)
        else
            GameTooltip:AddLine("Do konce hry se uz nevrati: zbyva " .. inc.left .. " vyplat, vratila by se za " .. back .. ".", 1, 0.3, 0.3, 1)
        end
    else
        GameTooltip:AddLine("Nejvyssi uroven.", 0.9, 0.9, 0.9, 1)
    end
    GameTooltip:AddLine("Prijem dostanes po kazde vlne, i kdyz nepritel prosel. Investovat jde jen ve stavebni fazi a investice nejde vratit.", 0.6, 0.6, 0.6, 1)
    GameTooltip:Show()
end

invest:SetScript("OnClick", function() SendAddonMessage("HD", "invest", "PARTY") end)
invest:SetScript("OnEnter", function() HD.InvestTooltip(this) end)
invest:SetScript("OnLeave", function() GameTooltip:Hide() end)

function HD.UpdateBar()
    local s = HD.state
    if not s then
        return
    end
    local cur = tonumber(s[7]) or 0
    local max = tonumber(s[8]) or 1
    if max < 1 then
        max = 1
    end
    hp:SetMinMaxValues(0, max)
    hp:SetValue(cur)
    local pct = cur / max
    if pct > 0.5 then
        hp:SetStatusBarColor((1 - pct) * 2, 1, 0)
    else
        hp:SetStatusBarColor(1, pct * 2, 0)
    end
    hp.text:SetText(thousands(cur) .. " / " .. thousands(max) .. "   (" .. math.floor(pct * 100 + 0.5) .. " %)")

    local phase = s[2]
    local wave = tonumber(s[3]) or 0
    local waves = tonumber(s[4]) or 0
    local timer = tonumber(s[5]) or -1
    local enemies = tonumber(s[6]) or 0
    local boss = s[9] == "1"
    local myArena = tonumber(s[11]) or 0

    if myArena > 0 then
        bar.title:SetText("HRAD   |cffaaaaaa(tvoje arena " .. myArena .. ")|r")
    else
        bar.title:SetText("HRAD")
    end

    if phase == "R" and waves > 0 then
        bar.wave:SetText("Vlna " .. wave .. " / " .. waves)
    else
        bar.wave:SetText("")
    end

    local status
    if phase == "E" or (phase == "L" and HD.frozen) then
        status = "|cffffd100Konec hry: " .. (HD.result or "") .. "|r"
    elseif phase == "L" then
        status = "Lobby: pripoj se a spust hru"
    elseif boss then
        status = "|cffff4040BOSS! Vsichni k hradu|r"
    elseif timer >= 0 then
        local left = math.ceil(timer - (GetTime() - HD.stateAt))
        if left < 0 then
            left = 0
        end
        -- Stavebni faze: odpocet do dalsi vlny (posledni sekundy cervene).
        local color = "|cffffffff"
        if left <= 5 then
            color = "|cffff5050"
        end
        status = "|cff40c0ffSTAVBA|r  -  vlna " .. (wave + 1) .. " za " .. color .. left .. " s|r"
    else
        status = "Nepratel: |cffffffff" .. enemies .. "|r"
    end
    bar.status:SetText(status)
end

function HD.UpdateStats()
    local list = {}
    for i = 1, HD.count do
        if HD.players[i] then
            table.insert(list, HD.players[i])
        end
    end
    local n = table.getn(list)
    -- V lobby je karta videt vzdy (je na ni ovladani lobby), jinak podle prepinace.
    local lobby = HD.state and HD.state[2] == "L"
    -- V lobby prepinac nic nezmeni (karta je videt vzdy): tlacitko je sede (backlog 39).
    if lobby then statsButton:Disable() else statsButton:Enable() end
    if not HD.state or not (HD.statsShown or lobby) then
        stats:Hide()
        return
    end
    local joined = lobby and HD.state[13] == "1"
    local footer = 0
    if lobby then
        footer = LOBBY_FOOTER
        stats.title:SetText(HD.frozen and "Lobby - posledni hra" or ("Lobby - hraci " .. n .. " / " .. MAX_PLAYERS))
        stats.header.name:SetText(HD.frozen and "Hrac (arena)" or "V lobby, budou hrat")
        stats.main:SetText(joined and "Start hry" or "Pripojit se")
        stats.main:Show()
        stats.leave:Show()
        stats.note:Show()
        -- Tlacitka stoji na miste. Chvili po kliknuti jsou seda obe (HD.LobbyCommand), Odejit z lobby
        -- i dokud hrac neni pripojeny.
        local ready = not HD.lobbyClickAt
        if ready then stats.main:Enable() else stats.main:Disable() end
        if ready and joined then stats.leave:Enable() else stats.leave:Disable() end
        HeroDefenseStatsClose:Hide()
    else
        stats.title:SetText("Statistiky")
        stats.header.name:SetText("Hrac (arena)")
        stats.main:Hide()
        stats.leave:Hide()
        stats.note:Hide()
        HeroDefenseStatsClose:Show()
    end
    if n == 0 then
        for i = 1, STATS_ROWS do
            SetRow(stats.rows[i], {})
            stats.rows[i].hit.player = nil
            stats.rows[i].hit:Hide()
        end
        SetRow(stats.total, {})
        stats.result:SetText("")
        stats.empty:SetText(lobby and "V lobby zatim nikdo neni. Pripoj se tlacitkem dole." or "Zatim zadni hraci.")
        stats.empty:Show()
        local top = 32 + ROW_HEIGHT * 2
        stats:SetHeight(top + LayoutOnline(lobby, top) + 14 + footer)
        stats:Show()
        return
    end
    stats.empty:Hide()
    -- Nejvic poskozeni nahore.
    table.sort(list, function(a, b) return a.hero + a.tower > b.hero + b.tower end)

    local me = UnitName("player")
    local tot = { hero = 0, tower = 0, earned = 0, gold = 0, kills = 0 }
    for i = 1, STATS_ROWS do
        local p = list[i]
        if p then
            local name = p.name
            if p.arena > 0 then
                name = name .. " (" .. p.arena .. ")"
            end
            local r, g, b = 1, 1, 1
            -- V lobby jmena v barve class (jako drive panel lobby).
            local cc = lobby and not HD.frozen and CLASS_COLORS[p.class]
            if cc then
                r, g, b = cc[1], cc[2], cc[3]
            end
            if p.name == me then
                r, g, b = 0.3, 1, 0.3
            elseif not p.online then
                r, g, b = 0.5, 0.5, 0.5
                name = name .. " off"
            end
            SetRow(stats.rows[i], {
                name = name,
                hero = thousands(p.hero),
                tower = thousands(p.tower),
                earned = money(p.earned),
                gold = money(p.gold),
                kills = thousands(p.kills),
            }, r, g, b)
            stats.rows[i].hit.player = (p.name ~= me and p.online) and p.name or nil
            if stats.rows[i].hit.player then stats.rows[i].hit:Show() else stats.rows[i].hit:Hide() end
            tot.hero = tot.hero + p.hero
            tot.tower = tot.tower + p.tower
            tot.earned = tot.earned + p.earned
            tot.gold = tot.gold + p.gold
            tot.kills = tot.kills + p.kills
        else
            SetRow(stats.rows[i], {})
            stats.rows[i].hit.player = nil
            stats.rows[i].hit:Hide()
        end
    end

    -- Souhet hned pod poslednim hracem.
    local y = -32 - ROW_HEIGHT * (n + 1) - 2
    for i = 1, table.getn(COLS) do
        local key = COLS[i].key
        stats.total[key]:ClearAllPoints()
    end
    local x = STATS_PAD
    for i = 1, table.getn(COLS) do
        local key = COLS[i].key
        stats.total[key]:SetPoint("TOPLEFT", stats, "TOPLEFT", x, y)
        x = x + COLS[i].width
    end
    SetRow(stats.total, {
        name = "Celkem",
        hero = thousands(tot.hero),
        tower = thousands(tot.tower),
        earned = money(tot.earned),
        gold = money(tot.gold),
        kills = thousands(tot.kills),
    })
    local top = 32 + ROW_HEIGHT * (n + 2)
    stats:SetHeight(top + LayoutOnline(lobby, top) + 14 + footer)

    if HD.frozen and HD.result then
        stats.result:SetText("|cffffd100Konec hry: " .. HD.result .. "|r")
    else
        stats.result:SetText("")
    end
    stats:Show()
end

-- Ikona kouzla stavby ze spellbooku (kouzla vezi pojmenoval nas klient podle vezi).
local function SpellIcon(name)
    local i = 1
    while true do
        local n = GetSpellName(i, BOOKTYPE_SPELL)
        if not n then
            return "Interface\\Icons\\INV_Misc_QuestionMark"
        end
        if n == name then
            return GetSpellTexture(i, BOOKTYPE_SPELL)
        end
        i = i + 1
    end
end

-- Stavet a vylepsovat jde jen ve stavebni fazi mezi vlnami (posledni pole zpravy S, server).
local function BuildPhase()
    return not (HD.state and HD.state[14] == "0")
end

-- Ve hre se veze plati; v lobby (ladeni) jsou zdarma.
local function CanAfford(t)
    return not (HD.state and HD.state[2] == "R") or GetMoney() >= t.cost
end

function HD.UpdateTowerBar()
    if not bar:IsShown() then
        towerBar:Hide()
        return
    end
    local n = HD.towerCount or 0
    if n == 0 then
        towerBar.title:SetText("Jednotky")
        towerBar.hint:SetText("Rasu stavby vyberes na kartach po startu hry")
    else
        towerBar.title:SetText("Jednotky (" .. (HD.race or "") .. ")" .. (BuildPhase() and "" or " - stavba az po vlne"))
        towerBar.hint:SetText("")
    end
    for i = 1, TOWER_SLOTS do
        local b = towerBar.buttons[i]
        local t = HD.towers[i]
        if i <= n and t then
            b.icon:SetTexture(SpellIcon(t.name))
            b.cost:SetText(money(t.cost))
            -- Klavesa z Key Bindings, kdyz je nastavena.
            b.key:SetText(GetBindingKey("HERODEFENSE_TOWER" .. i) or "")
            if not BuildPhase() then
                -- Bezi vlna: sede, stavet nejde.
                b.icon:SetVertexColor(0.35, 0.35, 0.35)
                b.cost:SetTextColor(0.5, 0.5, 0.5)
            elseif CanAfford(t) then
                b.icon:SetVertexColor(1, 1, 1)
                b.cost:SetTextColor(1, 0.82, 0)
            else
                b.icon:SetVertexColor(0.9, 0.25, 0.25)
                b.cost:SetTextColor(1, 0.25, 0.25)
            end
            b:Show()
        else
            b:Hide()
        end
    end
    towerBar:Show()
end

function HeroDefense_CastTower(i)
    local t = HD.towers[i]
    if not t or i > (HD.towerCount or 0) then
        return
    end
    if not BuildPhase() then
        HD.Error("Stavet se da jen ve stavebni fazi mezi vlnami.")
        return
    end
    if not CanAfford(t) then
        HD.Error("Nemas dost goldu na " .. t.name .. " (" .. money(t.cost) .. ")")
        return
    end
    CastSpellByName(t.name)
end

function HD.TowerTooltip(btn)
    local t = HD.towers[btn:GetID()]
    if not t then
        return
    end
    local sec = t.interval / 1000
    GameTooltip:SetOwner(btn, "ANCHOR_TOP")
    GameTooltip:AddLine(t.name, 1, 1, 1)
    GameTooltip:AddDoubleLine("Cena", money(t.cost), 1, 0.82, 0, 1, 1, 1)
    if t.dmax > 0 then
        GameTooltip:AddDoubleLine("Poskozeni", t.dmin .. " - " .. t.dmax, 1, 0.82, 0, 1, 1, 1)
        GameTooltip:AddDoubleLine("Utok", string.format("kazdych %.1f s", sec), 1, 0.82, 0, 1, 1, 1)
    end
    if sec > 0 and t.dmax > 0 then
        GameTooltip:AddDoubleLine("DPS", string.format("%.1f", (t.dmin + t.dmax) / 2 / sec), 1, 0.82, 0, 1, 1, 1)
    end
    if t.range > 0 then
        GameTooltip:AddDoubleLine("Dosah", t.range .. " yd", 1, 0.82, 0, 1, 1, 1)
    end
    if t.splashR > 0 and t.splashPct > 0 then
        GameTooltip:AddDoubleLine("Splash", t.splashPct .. " % v okruhu " .. t.splashR .. " yd", 1, 0.82, 0, 1, 1, 1)
    end
    if t.desc and t.desc ~= "" then
        GameTooltip:AddLine(t.desc, 0.9, 0.9, 0.9, 1)
    end
    GameTooltip:AddLine("Klikni a vyber pole ve sve arene. Ve vlne jednotka jde naproti nepratelum, po kole se vrati. Vylepseni: vyber ji jako cil.", 0.6, 0.6, 0.6, 1)
    GameTooltip:Show()
end

for i = 1, TOWER_SLOTS do
    local b = towerBar.buttons[i]
    b:SetScript("OnClick", function() HeroDefense_CastTower(this:GetID()) end)
    b:SetScript("OnEnter", function() HD.TowerTooltip(this) end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
end

-- ---- panel veze ------------------------------------------------------------------------------

local function InGame()
    return HD.state and HD.state[2] == "R"
end

-- Stacky buffu Arcane Overcharger (Arkanove pretizeni) na vybrane vezi.
function HD.OverchargeStacks()
    for i = 1, 32 do
        local texture, count = UnitBuff("target", i)
        if not texture then
            return 0
        end
        if string.find(texture, "WispSplode") then
            return count or 1
        end
    end
    return 0
end

-- Cislo stacku u buffu v ramecku cile: 1.12 ho ukazuje jen u debuffu (TargetFrame.lua), buff
-- Arkanove pretizeni by bez nej nesel spocitat.
local buffCounts = {}
local function TargetBuffCounts()
    for i = 1, 32 do
        local button = getglobal("TargetFrameBuff" .. i)
        if not button then
            return
        end
        local _, count = UnitBuff("target", i)
        local text = buffCounts[i]
        if count and count > 1 then
            if not text then
                text = button:CreateFontString(nil, "OVERLAY", "NumberFontNormalSmall")
                text:SetPoint("BOTTOMRIGHT", button, "BOTTOMRIGHT", 2, 0)
                buffCounts[i] = text
            end
            text:SetText(count)
            text:Show()
        elseif text then
            text:Hide()
        end
    end
end

if TargetDebuffButton_Update then
    local origTargetDebuffUpdate = TargetDebuffButton_Update
    TargetDebuffButton_Update = function()
        origTargetDebuffUpdate()
        TargetBuffCounts()
    end
end

function HD.UpdateTowerPanel()
    local p = HD.panel
    if not p or not bar:IsShown() or not UnitExists("target") then
        towerPanel:Hide()
        return
    end
    towerPanel.title:SetText(p.name)
    towerPanel.tier:SetText(p.tier > 0 and ("Uroven " .. (p.tier + 1)) or "Zakladni")
    if p.dmax > 0 then
        towerPanel.stats:SetText(string.format("Poskozeni %d - %d, kazdych %.1f s, dosah %d yd",
            p.dmin, p.dmax, p.interval / 1000, p.range))
    else
        towerPanel.stats:SetText("Neutoci")
    end
    local stacks = HD.OverchargeStacks()
    if stacks > 0 then
        towerPanel.stats:SetText(towerPanel.stats:GetText() .. "\nArkanove pretizeni: x" .. stacks)
    end
    towerPanel.desc:SetText(p.desc)
    towerPanel.reason:SetText(p.manage and "" or p.reason)

    local y = -14 - towerPanel.title:GetHeight() - towerPanel.stats:GetHeight() - towerPanel.desc:GetHeight() - 16
    if not p.manage and p.reason ~= "" then
        y = y - towerPanel.reason:GetHeight() - 5
    end
    for i = 1, OPTION_SLOTS do
        local b = towerPanel.options[i]
        local o = HD.options[i]
        if i <= p.count and o then
            b:ClearAllPoints()
            b:SetPoint("TOPLEFT", towerPanel, "TOPLEFT", 12, y)
            local cost = o.cost > 0 and ("  (" .. money(o.cost) .. ")") or ""
            b:SetText("Vylepsit: " .. o.name .. cost)
            if p.manage and (not InGame() or GetMoney() >= o.cost) then
                b:Enable()
            else
                b:Disable()
            end
            b:Show()
            y = y - (HD_BUTTON_HEIGHT + 2)
        else
            b:Hide()
        end
    end
    if p.count == 0 then
        y = y - 2
    end
    towerPanel.sell:ClearAllPoints()
    towerPanel.sell:SetPoint("TOPLEFT", towerPanel, "TOPLEFT", 12, y - 4)
    if InGame() then
        towerPanel.sell:SetText("Prodat za " .. money(p.sell))
    else
        towerPanel.sell:SetText("Zbourat")
    end
    if p.manage then
        towerPanel.sell:Enable()
    else
        towerPanel.sell:Disable()
    end
    towerPanel:SetHeight(-y + 4 + HD_BUTTON_HEIGHT + 12)
    towerPanel:Show()
end

function HD.OptionTooltip(btn)
    local o = HD.options[btn:GetID()]
    if not o then
        return
    end
    GameTooltip:SetOwner(btn, "ANCHOR_RIGHT")
    GameTooltip:AddLine(o.name, 1, 1, 1)
    if o.cost > 0 then
        GameTooltip:AddDoubleLine("Cena", money(o.cost), 1, 0.82, 0, 1, 1, 1)
    end
    GameTooltip:AddLine(o.desc, 0.9, 0.9, 0.9, 1)
    GameTooltip:Show()
end

for i = 1, OPTION_SLOTS do
    local b = towerPanel.options[i]
    b:SetScript("OnClick", function()
        local o = HD.options[this:GetID()]
        if o then
            SendAddonMessage("HD", "U;" .. o.entry, "PARTY")
        end
    end)
    b:SetScript("OnEnter", function() HD.OptionTooltip(this) end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
end
towerPanel.sell:SetScript("OnClick", function() SendAddonMessage("HD", "X", "PARTY") end)
local infoTimer = CreateFrame("Frame")
infoTimer:SetScript("OnUpdate", function()
    if HD.infoAgain then
        HD.infoAgain = HD.infoAgain - (arg1 or 0)
        if HD.infoAgain <= 0 then
            HD.infoAgain = nil
            if UnitExists("target") and not UnitIsPlayer("target") then
                SendAddonMessage("HD", "I", "PARTY")
            end
        end
    end
end)

-- Notifikace (server: N;druh;text, u vlny NW;druh;display;role;text). Druhy v NOTICE_KINDS,
-- X chyba jen radkem pod bannerem. display = model nepritele, roles = znaky roli (S D H A R W B M).
function HD.Notify(kind, text, display, roles)
    local now = GetTime()
    if kind == "X" then
        lines.err:SetText(text)
        lines.err:SetAlpha(1)
        HD.errUntil = now + 3
        PlaceNotice()
        return
    end
    local def = NOTICE_KINDS[kind] or NOTICE_KINDS.W
    local c = def.color
    if kind == "A" then
        PlaySound("RaidWarning")
    end
    notice.main:SetTextColor(c[1], c[2], c[3])
    StripColor(notice.top, c[1], c[2], c[3], 0.9)
    StripColor(notice.bottom, c[1], c[2], c[3], 0.9)
    notice.main:SetText(text)
    -- Nova hlaska behem zobrazene se nerozsviti znovu od nuly (jen se prepise).
    if not notice:IsShown() then
        notice.shownAt = now
        notice:SetAlpha(0)
    end
    notice.untilTime = now + def.time
    notice:Show()
    -- Az po Show: model si postavi kopii jen ve viditelnem ramci.
    LayoutNotice(display, roles)
    PlaceNotice()
end

-- Chyba z addonu (bez serveru): radek pod bannerem a do chatu, jako HdNotice druhu X.
function HD.Error(text)
    HD.Notify("X", text)
    DEFAULT_CHAT_FRAME:AddMessage(text, 1, 0.3, 0.3)
end

-- Pruniky z vlastni areny: v okne 3 s se scitaji do jednoho radku.
function HD.Leak(hp)
    local now = GetTime()
    if not HD.leakUntil or now > HD.leakUntil then
        HD.leakCount = 0
        HD.leakHp = 0
    end
    HD.leakCount = HD.leakCount + 1
    HD.leakHp = HD.leakHp + hp
    local text = "Prunik k hradu! -" .. HD.leakHp .. " HP"
    if HD.leakCount > 1 then
        text = text .. "  (" .. HD.leakCount .. "x)"
    end
    lines.leak:SetText(text)
    lines.leak:SetAlpha(1)
    HD.leakUntil = now + 3
    PlaceNotice()
end

-- Zhasinani notifikaci (posledni sekundu plynule).
local function Fade(fs, untilTime, now)
    if not untilTime then
        return nil
    end
    local left = untilTime - now
    if left <= 0 then
        fs:SetText("")
        return nil
    end
    if left < 1 then
        fs:SetAlpha(left)
    end
    return untilTime
end

-- Kamera: tlacitko ukazuje rezim, do ktereho prepne.
function HD.UpdateCameraButton()
    if HD.cameraMode == "war" then
        camButton:SetText(CAMERA_MODES.wow.label)
    else
        camButton:SetText(CAMERA_MODES.war.label)
    end
end

-- move = false jen nastavi limit kolecka (pri vstupu do sveta), kameru neposune.
function HD.SetCameraMode(mode, move)
    local m = CAMERA_MODES[mode]
    if not m then
        return
    end
    HD.cameraMode = mode
    SetCVar("cameraDistanceMax", m.max)
    if move and HeroDefense_CameraPose then
        HeroDefense_CameraPose(m.distance, m.pitch)
    end
    HD.UpdateCameraButton()
end

-- Volba pohledu z ocicka: nejdriv zpet k hrdinovi, pak zvoleny pohled (tlacitko ukazuje,
-- na ktery pohled prepne).
function HD.LeaveSpectate()
    if not HD.spectating then
        return
    end
    HD.spectating = false
    if HeroDefense_Spectate then
        HeroDefense_Spectate(false)
    end
    HD.UpdateSpectateButton()
end

function HeroDefense_ToggleCamera()
    HD.LeaveSpectate()
    if HD.cameraMode == "war" then
        HD.SetCameraMode("wow", true)
    else
        HD.SetCameraMode("war", true)
    end
end

camButton:SetScript("OnClick", function() HeroDefense_ToggleCamera() end)

function HD.UpdateSpectateButton()
    if HD.spectating then
        spectateButton:SetText("Zpet k hrdinovi")
    else
        spectateButton:SetText("Ocicko")
    end
end

function HeroDefense_ToggleSpectate()
    if not HeroDefense_Spectate then
        HD.Notify("W", "Ocicko potrebuje klienta Benilla z vetve hero-defense.")
        return
    end
    HD.spectating = not HD.spectating
    HeroDefense_Spectate(HD.spectating)
    HD.UpdateSpectateButton()
end

spectateButton:SetScript("OnClick", function() HeroDefense_ToggleSpectate() end)
HD.UpdateSpectateButton()

function HD.ToggleStats(on)
    if on == nil then
        on = not HD.statsShown
    end
    HD.statsShown = on
    HD.UpdateStats()
end

function HD.ShowHud()
    if not bar:IsShown() then
        bar:Show()
        gold:Show()
        camPanel:Show()
        HD.lastMoney = nil
        HD.UpdateGold()
    end
end

function HD.HideHud()
    bar:Hide()
    gold:Hide()
    camPanel:Hide()
    stats:Hide()
    towerBar:Hide()
    towerPanel:Hide()
end

-- ---- zpravy ze serveru ----------------------------------------------------------------------

function HD.OnMessage(msg)
    local f = split(msg)
    if f[1] == "S" then
        HD.state = f
        HD.stateAt = GetTime()
        local phase = f[2]
        if phase == "E" then
            -- Statistiky posledni hry zustanou zobrazene (P radky teto zpravy je jeste doplni).
            HD.frozen = true
            HD.result = f[12]
            HD.acceptPlayers = true
            HD.count = tonumber(f[10]) or 0
        elseif phase == "R" then
            HD.frozen = false
            HD.acceptPlayers = true
            HD.count = tonumber(f[10]) or 0
        else
            -- Lobby: po konci hry nechat posledni vysledky, jinak ukazat prihlasene hrace.
            HD.acceptPlayers = not HD.frozen
            if not HD.frozen then
                HD.count = tonumber(f[10]) or 0
            end
        end
        -- Prijem jen hraci ve hre (radek IN prijde za S); po hre a mimo ni okenko jako driv.
        if phase ~= "R" or f[13] ~= "1" then
            HD.income = nil
        end
        HD.ShowHud()
        HD.UpdateBar()
        HD.UpdateStats()
        HD.UpdateTowerBar()
        HD.UpdateIncome()
    elseif f[1] == "IN" then
        HD.income = {
            now = tonumber(f[2]) or 0,
            level = tonumber(f[3]) or 0,
            max = tonumber(f[4]) or 0,
            cost = tonumber(f[5]) or 0,
            gain = tonumber(f[6]) or 0,
            left = tonumber(f[7]) or 0,
            base = tonumber(f[8]) or 0,
            reward = tonumber(f[9]) or 0,
            breached = f[10] == "1",
        }
        HD.UpdateIncome()
    elseif f[1] == "P" and HD.acceptPlayers then
        local i = tonumber(f[2])
        if i then
            HD.players[i] = {
                name = f[3] or "?",
                arena = tonumber(f[4]) or 0,
                hero = tonumber(f[5]) or 0,
                tower = tonumber(f[6]) or 0,
                earned = tonumber(f[7]) or 0,
                spent = tonumber(f[8]) or 0,
                gold = tonumber(f[9]) or 0,
                kills = tonumber(f[10]) or 0,
                leaks = tonumber(f[11]) or 0,
                online = f[12] == "1",
                class = tonumber(f[13]) or 0,
            }
            HD.UpdateStats()
        end
    elseif f[1] == "OL" then
        -- Online hraci mimo lobby: OL;celkem;od;jmeno:class;... (od = 1 zacina novy seznam).
        -- Radek "O" je moznost vylepseni jednotky (nize).
        local from = tonumber(f[3]) or 1
        if from <= 1 or not HD.online then
            HD.online = {}
        end
        HD.onlineTotal = tonumber(f[2]) or 0
        for i = 4, table.getn(f) do
            local colon = string.find(f[i], ":", 1, 1)
            if colon then
                HD.online[from + i - 4] = {
                    name = string.sub(f[i], 1, colon - 1),
                    class = tonumber(string.sub(f[i], colon + 1)) or 0,
                }
            end
        end
        HD.UpdateStats()
    elseif f[1] == "B" then
        HD.towerCount = tonumber(f[2]) or 0
        HD.race = f[3] or ""
        HD.UpdateTowerBar()
    elseif f[1] == "T" then
        local i = tonumber(f[2])
        if i then
            HD.towers[i] = {
                name = f[3] or "?",
                cost = tonumber(f[4]) or 0,
                dmin = tonumber(f[5]) or 0,
                dmax = tonumber(f[6]) or 0,
                interval = tonumber(f[7]) or 0,
                range = tonumber(f[8]) or 0,
                splashR = tonumber(f[9]) or 0,
                splashPct = tonumber(f[10]) or 0,
                desc = f[11] or "",
            }
            HD.UpdateTowerBar()
        end
    elseif f[1] == "V" then
        if f[2] == "0" or not f[3] then
            HD.panel = nil
            HD.options = {}
        else
            -- Popis je posledni pole a muze obsahovat cokoli.
            local desc = f[14] or ""
            for k = 15, table.getn(f) do
                desc = desc .. ";" .. f[k]
            end
            HD.panel = {
                entry = tonumber(f[2]) or 0,
                name = f[3],
                tier = tonumber(f[4]) or 0,
                invested = tonumber(f[5]) or 0,
                sell = tonumber(f[6]) or 0,
                manage = f[7] == "1",
                dmin = tonumber(f[8]) or 0,
                dmax = tonumber(f[9]) or 0,
                interval = tonumber(f[10]) or 0,
                range = tonumber(f[11]) or 0,
                count = tonumber(f[12]) or 0,
                reason = f[13] or "",
                desc = desc,
            }
            HD.options = {}
        end
        HD.UpdateTowerPanel()
    elseif f[1] == "O" then
        local i = tonumber(f[2])
        if i then
            HD.options[i] = {
                entry = tonumber(f[3]) or 0,
                name = f[4] or "?",
                cost = tonumber(f[5]) or 0,
                desc = f[6] or "",
            }
            HD.UpdateTowerPanel()
        end
    elseif f[1] == "N" then
        -- Text je vse za "N;druh;" (muze obsahovat cokoli).
        HD.Notify(f[2], string.sub(msg, string.len(f[2]) + 4))
    elseif f[1] == "NW" then
        -- Ohlaseni vlny: NW;druh;display;role;text, text je vse za ctvrtym strednikem.
        local head = "NW;" .. (f[2] or "") .. ";" .. (f[3] or "") .. ";" .. (f[4] or "") .. ";"
        HD.Notify(f[2], string.sub(msg, string.len(head) + 1), tonumber(f[3]) or 0, f[4] or "")
    elseif f[1] == "L" then
        HD.Leak(tonumber(f[2]) or 0)
    end
end

-- ---- udalosti -------------------------------------------------------------------------------

statsButton:SetScript("OnClick", function() HD.ToggleStats() end)
-- Prikaz lobby: tlacitka hned zesednou (odezva na kliknuti) a LOBBY_CLICK_GAP s zustanou, at dalsi
-- kliknuti neposle prikaz znovu nebo jiny (server mezitim posle novy stav). Zpet je zapne OnUpdate nize.
function HD.LobbyCommand(text)
    HD.lobbyClickAt = GetTime()
    stats.main:Disable()
    stats.leave:Disable()
    SendAddonMessage("HD", text, "PARTY")
end
stats.main:SetScript("OnClick", function()
    -- Nova hra: misto vysledku posledni hry ukazat pripojene hrace.
    HD.frozen = false
    HD.acceptPlayers = true
    HD.LobbyCommand((HD.state and HD.state[13] == "1") and "start" or "join")
end)
stats.leave:SetScript("OnClick", function() HD.LobbyCommand("leave") end)
close:SetScript("OnClick", function() HD.ToggleStats(false) end)

local events = CreateFrame("Frame", "HeroDefenseEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:RegisterEvent("PLAYER_MONEY")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:RegisterEvent("PLAYER_TARGET_CHANGED")
events:SetScript("OnEvent", function()
    if event == "CHAT_MSG_ADDON" then
        if arg1 == "HD" and arg2 then
            HD.OnMessage(arg2)
        end
    elseif event == "PLAYER_MONEY" then
        HD.UpdateGold()
        HD.UpdateTowerBar()
        HD.UpdateTowerPanel()
    elseif event == "PLAYER_TARGET_CHANGED" then
        -- Panel veze: server pozna vez podle cile hrace a posle V (a pak kazdou sekundu znovu).
        HD.panel = nil
        HD.options = {}
        towerPanel:Hide()
        if HD.state and UnitExists("target") and not UnitIsPlayer("target") then
            SendAddonMessage("HD", "I", "PARTY")
            -- Klient muze cil serveru poslat az po teto udalosti: zeptat se jeste jednou.
            HD.infoAgain = 0.3
        end
    elseif event == "PLAYER_ENTERING_WORLD" then
        HD.lastMoney = nil
        HD.UpdateGold()
        -- Po prihlaseni rezim WoW (limit kolecka), kamera zustane, kde je.
        if not HD.cameraMode then
            HD.SetCameraMode("wow", false)
        end
    end
end)

-- Plynuly odpocet, zhasnuti zmeny goldu a schovani lista mimo hru.
local elapsed = 0
events:SetScript("OnUpdate", function()
    elapsed = elapsed + (arg1 or 0)
    if elapsed < 0.2 then
        return
    end
    elapsed = 0
    -- Tlacitka lobby po kliknuti zase zapnout (HD.LobbyCommand).
    if HD.lobbyClickAt and GetTime() - HD.lobbyClickAt >= LOBBY_CLICK_GAP then
        HD.lobbyClickAt = nil
        HD.UpdateStats()
    end
    if HD.state and GetTime() - HD.stateAt > HIDE_AFTER then
        HD.state = nil
        HD.HideHud()
    elseif HD.state then
        HD.UpdateBar()
    end
    local now = GetTime()
    HD.errUntil = Fade(lines.err, HD.errUntil, now)
    HD.leakUntil = Fade(lines.leak, HD.leakUntil, now)
    PlaceNotice()
    if HD.deltaUntil and GetTime() > HD.deltaUntil then
        gold.delta:SetText("")
        HD.deltaUntil = nil
    end
end)

-- Klavesove zkratky (Bindings.xml, v menu Key Bindings pod Hero Defense).
BINDING_HEADER_HERODEFENSE = "Argent Stand"
BINDING_NAME_HERODEFENSE_TOWER1 = "Jednotka 1"
BINDING_NAME_HERODEFENSE_TOWER2 = "Jednotka 2"
BINDING_NAME_HERODEFENSE_TOWER3 = "Jednotka 3"
BINDING_NAME_HERODEFENSE_TOWER4 = "Jednotka 4"
BINDING_NAME_HERODEFENSE_TOWER5 = "Jednotka 5"
BINDING_NAME_HERODEFENSE_TOWER6 = "Jednotka 6"
BINDING_NAME_HERODEFENSE_TOWER7 = "Jednotka 7"
BINDING_NAME_HERODEFENSE_STATS = "Statistiky"
BINDING_NAME_HERODEFENSE_CAMERA = "Kamera: zblizka / shora"
BINDING_NAME_HERODEFENSE_SPECTATE = "Ocicko (volna kamera) / zpet k hrdinovi"

function HeroDefense_ToggleStats()
    HD.ToggleStats()
end

SLASH_HERODEFENSE1 = "/hd"
SlashCmdList["HERODEFENSE"] = function()
    HD.ToggleStats()
end

-- Test vizualu kouzel (jen v lobby): /hdvis <cislo kouzla> [start]. Nejblizsi vez do 40 yd
-- "vystreli" kouzlo na tvuj cil (nebo na tebe). "start" posle pred nim i zacatek seslani,
-- jako skutecne kouzlo. Pro vyber strel a efektu vezi (HERO_DEFENSE_TOWERS.md, cast Vizualy).
SLASH_HDVIS1 = "/hdvis"
SlashCmdList["HDVIS"] = function(msg)
    local _, _, id, rest = string.find(msg or "", "^%s*(%d+)%s*(%a*)")
    if not id then
        DEFAULT_CHAT_FRAME:AddMessage("Argent Stand: /hdvis <cislo kouzla> [start]")
        return
    end
    SendAddonMessage("HD", "Z;" .. id .. ";" .. (rest == "start" and "1" or "0"), "PARTY")
end
