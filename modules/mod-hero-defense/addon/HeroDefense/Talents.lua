-- Hero Defense: okno talentu ve hre (HERO_DEFENSE_HEROES.md, faze 4).
-- Za kazdy level jeden bod, prvni uz na levelu 1. Talenty plati jen pro jednu hru. 2 stromy,
-- 6 urovni: koren (startovni kouzlo stromu), prvni talent, dve vetve po trech a vrchol. Klik na talent
-- = naucit rank. Odemykani (hd_talent.cpp):
--   - koren: da startovni kouzlo. Vzit jde jen jeden za hru a je to prvni talent vubec (na zacatku hry ho
--     nabidnou i karty). Druhy strom je pristupny od sveho prvniho talentu.
--   - talent s navaznosti (req1, req2): predchozi talent ve vetvi musi mit plny rank, u dvou staci jeden
--     z nich. Navaznost kresli cara mezi talenty (zlata = splneno).
--   - prvni talent stromu (bez navaznosti): staci mit koren.
-- Data posila server (hd_talent.cpp): TT nazev stromu, TD definice talentu, TS stav hrace.
-- Okno se otevira tlacitkem "Talenty" na horni liste, klavesou (Key Bindings) nebo /hdt.

local TIERS = 6
local COLS = 3
local BUTTON = 44           -- velikost policka talentu
local COL_STEP = 70         -- rozestup sloupcu
local FIRST_Y = -56         -- horni hrana prvni urovne pod horni hranou stromu
local LINE = 3              -- tloustka cary navaznosti
local TITLE_FONT = "Fonts\\MORPHEUS.TTF"

local T = { trees = {}, defs = {}, ranks = {}, free = 0, level = 0 }

local function split(s, sep)
    local t = {}
    local start = 1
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

local function Send(cmd)
    SendAddonMessage("HD", cmd, "PARTY")
end

-- ---- okno -----------------------------------------------------------------------------------

local frame = CreateFrame("Frame", "HeroDefenseTalentFrame", UIParent)
frame:SetWidth(560)
frame:SetHeight(440)
frame:SetPoint("CENTER", UIParent, "CENTER", 0, 30)
HeroDefense_Skin(frame)
frame:SetFrameStrata("DIALOG")
frame:EnableMouse(true)
frame:SetMovable(true)
frame:RegisterForDrag("LeftButton")
frame:SetScript("OnDragStart", function() this:StartMoving() end)
frame:SetScript("OnDragStop", function() this:StopMovingOrSizing() end)
frame:Hide()
table.insert(UISpecialFrames, "HeroDefenseTalentFrame")   -- Esc zavre

local headerText = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
headerText:SetText("Talenty")
HeroDefense_SkinTitle(frame, headerText)

local pointsText = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
pointsText:SetPoint("TOP", frame, "TOP", 0, -34)

local note = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
note:SetPoint("BOTTOM", frame, "BOTTOM", 0, 22)
note:SetWidth(520)
note:SetText("Bod za kazdy level. Nahore startovni kouzlo (jen jedno), talent ve vetvi odemkne plny rank predchoziho. Na zacatku a konci hry se talenty smazou.")

local close = CreateFrame("Button", nil, frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)

-- Dva stromy vedle sebe, kazdy az 6 x 3 policka (rozmisti je Update podle poctu urovni).
local treeFrames = {}
local buttons = {}      -- [strom][uroven][sloupec]
for tree = 1, 2 do
    local tf = CreateFrame("Frame", nil, frame)
    tf:SetWidth(250)
    tf:SetHeight(320)
    tf:SetPoint("TOPLEFT", frame, "TOPLEFT", 22 + (tree - 1) * 266, -62)
    HeroDefense_Skin(tf, { shadow = false })
    tf.title = tf:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    tf.title:SetFont(TITLE_FONT, 22, "OUTLINE")
    tf.title:SetPoint("TOP", tf, "TOP", 0, -10)
    tf.points = tf:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    tf.points:SetPoint("TOP", tf.title, "BOTTOM", 0, -2)
    tf.lines = {}       -- cary navaznosti (textury k pouziti znovu)
    tf.lineCount = 0
    treeFrames[tree] = tf
    buttons[tree] = {}
    for tier = 1, TIERS do
        buttons[tree][tier] = {}
        for col = 1, COLS do
            local b = CreateFrame("Button", nil, tf)
            b:SetWidth(BUTTON)
            b:SetHeight(BUTTON)
            b:SetPoint("TOP", tf, "TOP", (col - 2) * COL_STEP, FIRST_Y - (tier - 1) * 84)
            b.icon = b:CreateTexture(nil, "ARTWORK")
            b.icon:SetAllPoints(b)
            b.border = b:CreateTexture(nil, "OVERLAY")
            b.border:SetTexture("Interface\\Buttons\\UI-Quickslot2")
            b.border:SetWidth(72)
            b.border:SetHeight(72)
            b.border:SetPoint("CENTER", b, "CENTER", 0, 0)
            b:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
            b.rankBg = b:CreateTexture(nil, "OVERLAY")
            b.rankBg:SetTexture(0, 0, 0, 0.8)
            b.rankBg:SetWidth(26)
            b.rankBg:SetHeight(14)
            b.rankBg:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", 6, -6)
            b.rank = b:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
            b.rank:SetPoint("CENTER", b.rankBg, "CENTER", 0, 0)
            b:SetScript("OnClick", function()
                if this.def then Send("talent;" .. this.def.id) end
            end)
            b:SetScript("OnEnter", function() HeroDefenseTalents_Tooltip(this) end)
            b:SetScript("OnLeave", function() GameTooltip:Hide() end)
            b:Hide()
            buttons[tree][tier][col] = b
        end
    end
end

-- ---- logika ---------------------------------------------------------------------------------

local function PointsInTree(tree)
    local n = 0
    for id, rank in pairs(T.ranks) do
        local d = T.defs[id]
        if d and d.tree == tree then n = n + rank end
    end
    return n
end

local function Describe(def, rank)
    -- "%d" v popisu = zaklad + hodnota x rank (u nenauceneho talentu hodnota prvniho ranku).
    local value = (def.base or 0) + def.value * math.max(rank, 1)
    return (string.gsub(def.descr, "%%d", tostring(value)))
end

-- Ma talent plny rank? (navaznost)
local function Full(id)
    local d = id and T.defs[id]
    return d ~= nil and (T.ranks[id] or 0) >= d.max
end

local function HasReq(def)
    return (def.req1 or 0) > 0 or (def.req2 or 0) > 0
end

-- Nauceny koren (startovni kouzlo), nebo nil.
local function ChosenRoot()
    for id, def in pairs(T.defs) do
        if def.root and (T.ranks[id] or 0) > 0 then
            return def
        end
    end
    return nil
end

-- Koren stromu, nebo nil.
local function RootOf(tree)
    for id, def in pairs(T.defs) do
        if def.root and def.tree == tree then
            return def
        end
    end
    return nil
end

-- Jde talent ucit (kdyz je volny bod)? Koren jen jeden, ostatni az s korenem.
local function Unlocked(def)
    local chosen = ChosenRoot()
    if def.root then
        return chosen == nil
    end
    if not chosen then
        return false
    end
    if HasReq(def) then
        return Full(def.req1) or Full(def.req2)
    end
    return true
end

-- ---- cary navaznosti ------------------------------------------------------------------------

-- Usecka v ramci stromu: souradnice od stredu horni hrany stromu (x doprava, y dolu zaporne).
local function Segment(tf, x1, y1, x2, y2, met)
    tf.lineCount = tf.lineCount + 1
    local t = tf.lines[tf.lineCount]
    if not t then
        t = tf:CreateTexture(nil, "ARTWORK")
        tf.lines[tf.lineCount] = t
    end
    local left, right = math.min(x1, x2), math.max(x1, x2)
    local top, bottom = math.max(y1, y2), math.min(y1, y2)
    t:ClearAllPoints()
    t:SetPoint("TOPLEFT", tf, "TOP", left - LINE / 2, top + LINE / 2)
    t:SetWidth(right - left + LINE)
    t:SetHeight(top - bottom + LINE)
    if met then
        t:SetTexture(1, 0.82, 0, 0.9)
    else
        t:SetTexture(0.4, 0.4, 0.4, 0.9)
    end
    t:Show()
end

-- Cara od predchoziho talentu k navazujicimu: ve stejnem sloupci rovne dolu, jinak s jednim rohem
-- (ze stredu do vetve nejdriv do strany, z vetve do stredu nejdriv dolu).
local function Link(tf, parent, child, step)
    local px, cx = (parent.col - 2) * COL_STEP, (child.col - 2) * COL_STEP
    local pTop = FIRST_Y - (parent.tier - 1) * step
    local cTop = FIRST_Y - (child.tier - 1) * step
    local met = Full(parent.id)
    if parent.col == child.col then
        Segment(tf, px, pTop - BUTTON, cx, cTop, met)
    elseif parent.col == 2 then
        local side = cx < px and -1 or 1
        local y = pTop - BUTTON / 2
        Segment(tf, px + side * BUTTON / 2, y, cx, y, met)
        Segment(tf, cx, y, cx, cTop, met)
    else
        local side = px < cx and -1 or 1
        local y = cTop - BUTTON / 2
        Segment(tf, px, pTop - BUTTON, px, y, met)
        Segment(tf, px, y, cx + side * BUTTON / 2, y, met)
    end
end

function HeroDefenseTalents_Tooltip(b)
    local def = b.def
    if not def then return end
    local rank = T.ranks[def.id] or 0
    GameTooltip:SetOwner(b, "ANCHOR_RIGHT")
    GameTooltip:AddLine(def.name)
    GameTooltip:AddLine("Rank " .. rank .. "/" .. def.max, 1, 1, 1)
    GameTooltip:AddLine(Describe(def, rank), 1, 0.82, 0, 1)
    if rank > 0 and rank < def.max then
        GameTooltip:AddLine(" ")
        GameTooltip:AddLine("Dalsi rank:", 1, 1, 1)
        GameTooltip:AddLine(Describe(def, rank + 1), 1, 0.82, 0, 1)
    end
    local chosen = ChosenRoot()
    if def.root then
        GameTooltip:AddLine("Startovni kouzlo", 0.6, 0.8, 1)
        if chosen and chosen.id ~= def.id then
            GameTooltip:AddLine("Startovni kouzlo uz mas: " .. chosen.name, 1, 0.2, 0.2, 1)
        end
    elseif not chosen then
        GameTooltip:AddLine("Nejdriv vyber startovni kouzlo (horni talent jednoho ze stromu)", 1, 0.2, 0.2, 1)
    elseif HasReq(def) then
        -- Navaznost: predchozi talent ve vetvi na plny rank (u dvou staci jeden).
        if not Unlocked(def) then
            local names = {}
            local reqs = { def.req1 or 0, def.req2 or 0 }
            for i = 1, 2 do
                local id = reqs[i]
                if id > 0 and T.defs[id] then table.insert(names, T.defs[id].name) end
            end
            GameTooltip:AddLine("Vyzaduje plny rank: " .. table.concat(names, " nebo "), 1, 0.2, 0.2, 1)
        end
    end
    GameTooltip:Show()
end

local function Update()
    pointsText:SetText("Volne body: |cffffffff" .. T.free .. "|r   (level " .. T.level .. ")")
    if HeroDefenseTalentMicroButton then
        HeroDefenseTalentMicroButton.badge:SetText(T.free > 0 and T.free or "")
    end
    -- Vyska okna podle poctu urovni; vic urovni = mensi rozestup.
    local tiers = 3
    for id, def in pairs(T.defs) do
        if def.tier > tiers then tiers = def.tier end
    end
    if tiers > TIERS then tiers = TIERS end
    local step = (tiers > 5 and 66) or (tiers > 3 and 72) or 84
    local treeHeight = -FIRST_Y + (tiers - 1) * step + BUTTON + 28
    frame:SetHeight(treeHeight + 120)
    for tree = 1, 2 do
        local tf = treeFrames[tree]
        tf:SetHeight(treeHeight)
        tf.title:SetText(T.trees[tree] or "")
        tf.title:SetTextColor(1, 0.82, 0)
        tf.points:SetText(PointsInTree(tree) .. " bodu")
        for i = 1, tf.lineCount do
            tf.lines[i]:Hide()
        end
        tf.lineCount = 0
        for tier = 1, TIERS do
            for col = 1, COLS do
                local b = buttons[tree][tier][col]
                b:Hide()
                b.def = nil
                b:ClearAllPoints()
                b:SetPoint("TOP", tf, "TOP", (col - 2) * COL_STEP, FIRST_Y - (tier - 1) * step)
            end
        end
    end
    -- Cary navaznosti pod policky.
    for id, def in pairs(T.defs) do
        local tf = treeFrames[def.tree]
        if tf and def.tier <= TIERS then
            local reqs = { def.req1 or 0, def.req2 or 0 }
            for i = 1, 2 do
                local parent = reqs[i] > 0 and T.defs[reqs[i]]
                if parent and parent.tree == def.tree then
                    Link(tf, parent, def, step)
                end
            end
            -- Prvni talent stromu visi pod korenem (cara je zlata, kdyz je to zvoleny koren).
            if not def.root and not HasReq(def) then
                local root = RootOf(def.tree)
                if root then
                    Link(tf, root, def, step)
                end
            end
        end
    end
    for id, def in pairs(T.defs) do
        local b = buttons[def.tree] and buttons[def.tree][def.tier] and buttons[def.tree][def.tier][def.col]
        if b then
            local rank = T.ranks[id] or 0
            local open = Unlocked(def)
            b.def = def
            b.icon:SetTexture("Interface\\Icons\\" .. def.icon)
            b.rank:SetText(rank .. "/" .. def.max)
            if rank >= def.max then
                b.icon:SetVertexColor(1, 1, 1)
                b.rank:SetTextColor(1, 0.82, 0)         -- plny: zlata
            elseif rank > 0 or (open and T.free > 0) then
                b.icon:SetVertexColor(1, 1, 1)
                b.rank:SetTextColor(0.1, 1, 0.1)         -- lze ucit: zelena
            else
                b.icon:SetVertexColor(0.35, 0.35, 0.35)
                b.rank:SetTextColor(0.6, 0.6, 0.6)       -- zamceny: seda
            end
            b:Show()
        end
    end
end

function HeroDefense_ToggleTalents()
    if frame:IsShown() then
        frame:Hide()
    else
        frame:Show()
        Send("talents")
    end
end

-- Tlacitko ve spodni liste vedle Postavy a Knihy kouzel (umisteni v Layout.lua), vzhled jako
-- mikro tlacitka WoW. Cislo = volne body.
local tb = CreateFrame("Button", "HeroDefenseTalentMicroButton", UIParent)
tb:SetWidth(28)
tb:SetHeight(58)
tb:SetNormalTexture("Interface\\Buttons\\UI-MicroButton-Talents-Up")
tb:SetPushedTexture("Interface\\Buttons\\UI-MicroButton-Talents-Down")
tb:SetHighlightTexture("Interface\\Buttons\\UI-MicroButton-Hilight")
tb.badge = tb:CreateFontString(nil, "OVERLAY", "NumberFontNormal")
tb.badge:SetPoint("TOP", tb, "TOP", 0, -26)
tb.badge:SetTextColor(0.1, 1, 0.1)
tb:SetScript("OnClick", function() HeroDefense_ToggleTalents() end)
tb:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
    GameTooltip:SetText("Talenty")
    GameTooltip:AddLine("Volne body: " .. T.free .. " (bod za kazdy level)", 1, 1, 1)
    GameTooltip:Show()
end)
tb:SetScript("OnLeave", function() GameTooltip:Hide() end)

BINDING_NAME_HERODEFENSE_TALENTS = "Talenty"
SLASH_HERODEFENSETALENTS1 = "/hdt"
SlashCmdList["HERODEFENSETALENTS"] = function() HeroDefense_ToggleTalents() end

local events = CreateFrame("Frame", "HeroDefenseTalentEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:RegisterEvent("PLAYER_LEVEL_UP")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:SetScript("OnEvent", function()
    if event == "PLAYER_LEVEL_UP" or event == "PLAYER_ENTERING_WORLD" then
        -- Novy bod: stav znovu (i pro pocet na tlacitku).
        Send("talents")
        return
    end
    if arg1 ~= "HD" or not arg2 then
        return
    end
    local f = split(arg2, ";")
    if f[1] == "TT" then
        -- Prvni strom = zacatek definic: stare zahodit (jina class, zmena talentu na serveru).
        if tonumber(f[2]) == 1 then
            T.defs = {}
        end
        T.trees[tonumber(f[2]) or 0] = f[3]
    elseif f[1] == "TD" then
        local id = tonumber(f[2])
        if id then
            T.defs[id] = {
                id = id, tree = tonumber(f[3]) or 1, tier = tonumber(f[4]) or 1, col = tonumber(f[5]) or 1,
                max = tonumber(f[6]) or 1, icon = f[7] or "", name = f[8] or "?", descr = f[9] or "",
                value = tonumber(f[10]) or 0, base = tonumber(f[11]) or 0,
                req1 = tonumber(f[12]) or 0, req2 = tonumber(f[13]) or 0,
                root = f[14] == "1",
            }
        end
    elseif f[1] == "TS" then
        T.free = tonumber(f[2]) or 0
        T.level = tonumber(f[3]) or 0
        T.ranks = {}
        if f[4] and f[4] ~= "" then
            local list = split(f[4], ",")
            for i = 1, table.getn(list) do
                local p = split(list[i], ":")
                local id = tonumber(p[1])
                if id then T.ranks[id] = tonumber(p[2]) or 0 end
            end
        end
        Update()
    end
end)
