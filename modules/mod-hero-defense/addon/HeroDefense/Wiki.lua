-- Hero Defense: encyklopedie ve hre (changelog 50, protokol v src/hd_wiki.h).
-- Ctyri zalozky (Jednotky, Predmety, Hrdinove, Vlny). Vlevo seznam s filtrem skupiny (rasa, druh
-- predmetu, class), vpravo detail polozky; odkazy v detailu (strom vylepseni, talenty kouzla) vedou
-- na dalsi polozku. Obsah sklada server, okno ho jen kresli a drzi si ho do konce sezeni.
-- Okno otevira tlacitko s otaznikem ve spodni liste, klavesa (Key Bindings) nebo /wiki.
--
-- Prikazy addonu: "W;L;zalozka" seznam, "W;D;zalozka;id" detail. Odpoved (zpravy addonu):
--   WB;zalozka / WG;klic;nazev / WE;id;skupina;odsazeni;barva;nazev;poznamka / WX;zalozka
--   WDB;zalozka;id;barva;nazev / WD;styl;text / WDL;id;odsazeni;znak;text;poznamka / WDX;zalozka;id

local WIDTH, HEIGHT = 860, 540
local LIST_W = 290
local LIST_ROWS, LIST_H = 20, 20
local DETAIL_ROWS, DETAIL_H = 24, 15
local TOP = 82                  -- pod zalozkami a filtrem
local FILTERS = 11              -- "Vse" a nejvys 10 skupin
local TAB_NAMES = { "Jednotky", "Predmety", "Hrdinove", "Vlny" }

local COLORS = {
    w = { 1, 1, 1 }, y = { 1, 0.82, 0 }, r = { 1, 0.35, 0.3 }, d = { 0.6, 0.6, 0.6 },
    ["2"] = { 0.12, 1, 0 }, ["3"] = { 0, 0.55, 1 }, ["4"] = { 0.75, 0.35, 1 }, ["5"] = { 1, 0.5, 0 },
}

-- tabs[n] = { groups = {{key,name}}, entries = {...}, loaded, filter, selected, listOffset }
local tabs = {}
for i = 1, 4 do
    tabs[i] = { groups = {}, entries = {}, loaded = false, asked = false, filter = "", listOffset = 0 }
end
local details = {}              -- [zalozka .. ":" .. id] = { title, color, lines }
local activeTab = 1
local detailOffset = 0
local incomingList, incomingDetail
local Redraw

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

local function Send(command)
    SendAddonMessage("HD", "W;" .. command, "PARTY")
end

local function SetColor(fs, code)
    local c = COLORS[code or "w"] or COLORS.w
    fs:SetTextColor(c[1], c[2], c[3])
end

-- ---- okno -----------------------------------------------------------------------------

local frame = CreateFrame("Frame", "HeroDefenseWiki", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(HEIGHT)
frame:SetPoint("CENTER", UIParent, "CENTER", 0, 30)
frame:SetFrameStrata("HIGH")
HeroDefense_Skin(frame)
frame:EnableMouse(true)
frame:Hide()
table.insert(UISpecialFrames, "HeroDefenseWiki")    -- Esc zavre

frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
frame.title:SetText("Encyklopedie")
HeroDefense_SkinTitle(frame, frame.title)

local close = CreateFrame("Button", "HeroDefenseWikiClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)
close:SetScript("OnClick", function() frame:Hide() end)

local tabButtons = {}
for i = 1, 4 do
    local b = CreateFrame("Button", "HeroDefenseWikiTab" .. i, frame, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(b, 130)
    b:SetPoint("TOPLEFT", frame, "TOPLEFT", 14 + (i - 1) * 136, -22)
    b:SetText(TAB_NAMES[i])
    tabButtons[i] = b
end

local filterButtons = {}
for i = 1, FILTERS do
    local b = CreateFrame("Button", "HeroDefenseWikiFilter" .. i, frame, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(b, 72)
    b:SetHeight(20)
    b:SetPoint("TOPLEFT", frame, "TOPLEFT", 14 + (i - 1) * 75, -52)
    b:Hide()
    filterButtons[i] = b
end

-- Seznam vlevo.
local list = CreateFrame("Frame", "HeroDefenseWikiList", frame)
list:SetWidth(LIST_W)
list:SetHeight(LIST_ROWS * LIST_H)
list:SetPoint("TOPLEFT", frame, "TOPLEFT", 14, -TOP)
list:EnableMouse(true)
list:EnableMouseWheel(true)
list.bg = list:CreateTexture(nil, "BACKGROUND")
list.bg:SetAllPoints(list)
list.bg:SetTexture("Interface\\Buttons\\WHITE8X8")
list.bg:SetVertexColor(0, 0, 0, 0.25)

local listRows = {}
for i = 1, LIST_ROWS do
    local r = CreateFrame("Button", "HeroDefenseWikiRow" .. i, list)
    r:SetWidth(LIST_W - 14)     -- vpravo posuvnik
    r:SetHeight(LIST_H)
    r:SetPoint("TOPLEFT", list, "TOPLEFT", 0, -(i - 1) * LIST_H)
    r.bg = r:CreateTexture(nil, "BACKGROUND")
    r.bg:SetAllPoints(r)
    r.bg:SetTexture("Interface\\Buttons\\WHITE8X8")
    r.bg:SetVertexColor(1, 0.82, 0, 0)
    r.name = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.name:SetJustifyH("LEFT")
    r.name:SetHeight(LIST_H)
    r.name:SetWordWrap(false)       -- dlouhe jmeno se usekne, nezalomi do dalsiho radku
    r.note = r:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
    r.note:SetPoint("RIGHT", r, "RIGHT", -6, 0)
    r.note:SetJustifyH("RIGHT")
    r:EnableMouseWheel(true)
    r:Hide()
    listRows[i] = r
end

local listMore = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
listMore:SetPoint("TOPLEFT", list, "BOTTOMLEFT", 2, -6)

-- Detail vpravo.
local detail = CreateFrame("Frame", "HeroDefenseWikiDetail", frame)
detail:SetWidth(WIDTH - LIST_W - 40)
detail:SetHeight(LIST_ROWS * LIST_H)
detail:SetPoint("TOPLEFT", list, "TOPRIGHT", 12, 0)
detail:EnableMouse(true)
detail:EnableMouseWheel(true)
detail.bg = detail:CreateTexture(nil, "BACKGROUND")
detail.bg:SetAllPoints(detail)
detail.bg:SetTexture("Interface\\Buttons\\WHITE8X8")
detail.bg:SetVertexColor(0, 0, 0, 0.25)

local detailTitle = detail:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
detailTitle:SetPoint("TOPLEFT", detail, "TOPLEFT", 10, -8)
detailTitle:SetJustifyH("LEFT")

local detailRows = {}
for i = 1, DETAIL_ROWS do
    local r = CreateFrame("Button", "HeroDefenseWikiLine" .. i, detail)
    r:SetWidth(WIDTH - LIST_W - 72)
    r:SetHeight(DETAIL_H)
    r:SetPoint("TOPLEFT", detail, "TOPLEFT", 10, -32 - (i - 1) * DETAIL_H)
    r.text = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.text:SetJustifyH("LEFT")
    r.text:SetHeight(DETAIL_H)
    r.text:SetWordWrap(false)
    r.note = r:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
    r.note:SetPoint("RIGHT", r, "RIGHT", -8, 0)
    r:EnableMouseWheel(true)
    r:Hide()
    detailRows[i] = r
end

local detailMore = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
detailMore:SetPoint("TOPRIGHT", detail, "BOTTOMRIGHT", -2, -6)
local listBar = HeroDefense_ScrollBar(list)
local detailBar = HeroDefense_ScrollBar(detail)

-- ---- data -----------------------------------------------------------------------------

local function Visible(t)
    local out = {}
    for _, e in ipairs(t.entries) do
        if t.filter == "" or e.group == "" or e.group == t.filter then
            table.insert(out, e)
        end
    end
    return out
end

local function Select(tabNo, id)
    local t = tabs[tabNo]
    t.selected = id
    detailOffset = 0
    if not details[tabNo .. ":" .. id] then
        Send("D;" .. tabNo .. ";" .. id)
    end
    Redraw()
end

-- Odkaz z detailu: polozka muze byt v jine skupine, nez je filtr (talent jine class ne, ale jistota).
local function Follow(tabNo, id)
    local t = tabs[tabNo]
    for _, e in ipairs(t.entries) do
        if e.id == id then
            if t.filter ~= "" and e.group ~= "" and e.group ~= t.filter then
                t.filter = e.group
            end
            break
        end
    end
    Select(tabNo, id)
    -- Vybrany radek do videni seznamu.
    local visible = Visible(t)
    for i, e in ipairs(visible) do
        if e.id == id then
            if i <= t.listOffset or i > t.listOffset + LIST_ROWS then
                t.listOffset = i - 3
            end
            break
        end
    end
    Redraw()
end

-- force = okno se prave otevrelo: zalozka, ktera se nenacetla (odpoved se ztratila), se zepta znovu.
local function OpenTab(tabNo, force)
    activeTab = tabNo
    detailOffset = 0
    local t = tabs[tabNo]
    if not t.loaded and (force or not t.asked) then
        t.asked = true
        Send("L;" .. tabNo)
    end
    Redraw()
end

-- ---- vykresleni -----------------------------------------------------------------------

Redraw = function()
    local t = tabs[activeTab]
    for i = 1, 4 do
        if i == activeTab then tabButtons[i]:LockHighlight() else tabButtons[i]:UnlockHighlight() end
    end

    -- Filtr: "Vse" a skupiny zalozky, tlacitka pres sirku okna (cim min skupin, tim sirsi).
    local groups = t.groups
    local shown = math.min(FILTERS, table.getn(groups) + 1)
    local width = math.min(140, math.floor((WIDTH - 28 - (shown - 1) * 3) / shown))
    for i = 1, FILTERS do
        local b = filterButtons[i]
        local g = i > 1 and groups[i - 1] or nil
        if table.getn(groups) == 0 or (i > 1 and not g) then
            b:Hide()
        else
            b:SetWidth(width)
            b:ClearAllPoints()
            b:SetPoint("TOPLEFT", frame, "TOPLEFT", 14 + (i - 1) * (width + 3), -52)
            local key = g and g.key or ""
            b:SetText(g and g.name or "Vse")
            if t.filter == key then b:LockHighlight() else b:UnlockHighlight() end
            b:SetScript("OnClick", function()
                t.filter = key
                t.listOffset = 0
                Redraw()
            end)
            b:Show()
        end
    end

    -- Seznam.
    local visible = Visible(t)
    local total = table.getn(visible)
    if t.listOffset > total - LIST_ROWS then t.listOffset = total - LIST_ROWS end
    if t.listOffset < 0 then t.listOffset = 0 end
    for i = 1, LIST_ROWS do
        local r, e = listRows[i], visible[t.listOffset + i]
        if not e then
            r:Hide()
        else
            r.name:ClearAllPoints()
            r.name:SetPoint("LEFT", r, "LEFT", 6 + (e.indent or 0) * 14, 0)
            r.name:SetWidth(LIST_W - 70 - (e.indent or 0) * 14)
            r.name:SetText(e.name)
            r.note:SetText(e.note or "")
            SetColor(r.name, e.color)
            if e.id == "" then
                r.bg:SetVertexColor(1, 1, 1, 0.06)
                r:SetScript("OnClick", function() end)
            else
                r.bg:SetVertexColor(1, 0.82, 0, t.selected == e.id and 0.22 or 0)
                local id = e.id
                r:SetScript("OnClick", function() Select(activeTab, id) end)
            end
            r:Show()
        end
    end
    listBar.Set(t.listOffset, LIST_ROWS, t.loaded and total or 0)
    if not t.loaded then
        listMore:SetText("Nacitam...")
    elseif total > LIST_ROWS then
        listMore:SetText((t.listOffset + 1) .. " - " .. math.min(t.listOffset + LIST_ROWS, total) .. " z " .. total)
    else
        listMore:SetText("")
    end

    -- Detail.
    local d = t.selected and details[activeTab .. ":" .. t.selected] or nil
    if not d then
        detailTitle:SetText(t.selected and "Nacitam..." or "Vyber polozku ze seznamu vlevo")
        SetColor(detailTitle, t.selected and "d" or "d")
        for i = 1, DETAIL_ROWS do detailRows[i]:Hide() end
        detailMore:SetText("")
        detailBar.Set(0, DETAIL_ROWS, 0)
        return
    end
    detailTitle:SetText(d.title)
    SetColor(detailTitle, d.color == "w" and "y" or d.color)
    local dLines = HeroDefense_Lang and HeroDefense_Lang.Paragraphs(d, 70) or d.lines
    local lines = table.getn(dLines)
    if detailOffset > lines - DETAIL_ROWS then detailOffset = lines - DETAIL_ROWS end
    if detailOffset < 0 then detailOffset = 0 end
    for i = 1, DETAIL_ROWS do
        local r, l = detailRows[i], dLines[detailOffset + i]
        if not l then
            r:Hide()
        else
            r.text:ClearAllPoints()
            r.text:SetPoint("LEFT", r, "LEFT", (l.indent or 0) * 16, 0)
            r.note:SetText(l.note or "")
            if l.link then
                r.text:SetText((l.current and "> " or "- ") .. l.text)
                if l.current then
                    r.text:SetTextColor(1, 0.82, 0)
                    r:SetScript("OnClick", function() end)
                else
                    r.text:SetTextColor(0.45, 0.8, 1)
                    local id = l.link
                    r:SetScript("OnClick", function() Follow(activeTab, id) end)
                end
            else
                r:SetScript("OnClick", function() end)
                if l.style == "h" then
                    r.text:SetText(l.text)
                    r.text:SetTextColor(1, 0.82, 0)
                elseif l.style == "s" then
                    local at = string.find(l.text, ": ", 1, 1)
                    if at then
                        r.text:SetText("|cffc8b070" .. string.sub(l.text, 1, at) .. "|r" .. string.sub(l.text, at + 1))
                    else
                        r.text:SetText(l.text)
                    end
                    r.text:SetTextColor(1, 1, 1)
                else
                    r.text:SetText(l.text)
                    r.text:SetTextColor(0.86, 0.86, 0.86)
                end
            end
            r:Show()
        end
    end
    detailBar.Set(detailOffset, DETAIL_ROWS, lines)
    if lines > DETAIL_ROWS then
        detailMore:SetText((detailOffset + 1) .. " - " .. math.min(detailOffset + DETAIL_ROWS, lines) .. " z " .. lines)
    else
        detailMore:SetText("")
    end
end

for i = 1, 4 do
    tabButtons[i]:SetScript("OnClick", function() OpenTab(i) end)
end

local function ListWheel()
    local t = tabs[activeTab]
    t.listOffset = t.listOffset - (arg1 or 0) * 3
    Redraw()
end
local function DetailWheel()
    detailOffset = detailOffset - (arg1 or 0) * 3
    Redraw()
end
listBar.onJump = function(first) tabs[activeTab].listOffset = first; Redraw() end
detailBar.onJump = function(first) detailOffset = first; Redraw() end
list:SetScript("OnMouseWheel", ListWheel)
detail:SetScript("OnMouseWheel", DetailWheel)
for i = 1, LIST_ROWS do listRows[i]:SetScript("OnMouseWheel", ListWheel) end
for i = 1, DETAIL_ROWS do detailRows[i]:SetScript("OnMouseWheel", DetailWheel) end

-- ---- zpravy serveru -------------------------------------------------------------------

local events = CreateFrame("Frame", "HeroDefenseWikiEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 1) ~= "W" then
        return
    end
    local f = split(arg2)
    local op = f[1]
    if op == "WB" then
        incomingList = { tab = tonumber(f[2]) or 0, groups = {}, entries = {} }
    elseif op == "WG" and incomingList then
        table.insert(incomingList.groups, { key = f[2] or "", name = f[3] or "" })
    elseif op == "WE" and incomingList then
        table.insert(incomingList.entries, {
            id = f[2] or "", group = f[3] or "", indent = tonumber(f[4]) or 0, color = f[5] or "w",
            name = f[6] or "", note = f[7] or "",
        })
    elseif op == "WX" and incomingList then
        local t = tabs[incomingList.tab]
        if t then
            t.groups = incomingList.groups
            t.entries = incomingList.entries
            t.loaded = true
            -- Prvni polozka (uvod zalozky) rovnou otevrena.
            if not t.selected and t.entries[1] and t.entries[1].id ~= "" then
                t.selected = t.entries[1].id
                Send("D;" .. incomingList.tab .. ";" .. t.selected)
            end
        end
        incomingList = nil
        if frame:IsShown() then Redraw() end
    elseif op == "WDB" then
        incomingDetail = { tab = tonumber(f[2]) or 0, id = f[3] or "", color = f[4] or "w", title = f[5] or "", lines = {} }
    elseif op == "WD" and incomingDetail then
        -- Text muze obsahovat dvojtecky, ne stredniky: vse za druhym strednikem.
        local at = string.find(arg2, ";", 4, 1)
        table.insert(incomingDetail.lines, { style = f[2] or "t", text = at and string.sub(arg2, at + 1) or "" })
    elseif op == "WDL" and incomingDetail then
        table.insert(incomingDetail.lines, {
            link = f[2] or "", indent = tonumber(f[3]) or 0, current = f[4] == "1", text = f[5] or "", note = f[6] or "",
        })
    elseif op == "WDX" and incomingDetail then
        details[incomingDetail.tab .. ":" .. incomingDetail.id] = incomingDetail
        incomingDetail = nil
        if frame:IsShown() then Redraw() end
    end
end)

function HeroDefense_ToggleWiki()
    if frame:IsShown() then
        frame:Hide()
    else
        frame:Show()
        OpenTab(activeTab, true)
    end
end

-- Tlacitko ve spodni liste vedle talentu (umisteni v Layout.lua), vzhled jako mikro tlacitka WoW.
local wb = CreateFrame("Button", "HeroDefenseWikiMicroButton", UIParent)
wb:SetWidth(28)
wb:SetHeight(58)
wb:SetNormalTexture("Interface\\Buttons\\UI-MicroButton-Help-Up")
wb:SetPushedTexture("Interface\\Buttons\\UI-MicroButton-Help-Down")
wb:SetHighlightTexture("Interface\\Buttons\\UI-MicroButton-Hilight")
wb:SetScript("OnClick", function() HeroDefense_ToggleWiki() end)
wb:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_RIGHT")
    GameTooltip:SetText("Encyklopedie")
    GameTooltip:AddLine("Jednotky, predmety, hrdinove a vlny", 1, 1, 1)
    GameTooltip:Show()
end)
wb:SetScript("OnLeave", function() GameTooltip:Hide() end)

BINDING_NAME_HERODEFENSE_WIKI = "Encyklopedie"
SLASH_HERODEFENSEWIKI1 = "/wiki"
SLASH_HERODEFENSEWIKI2 = "/encyklopedie"
SlashCmdList["HERODEFENSEWIKI"] = function() HeroDefense_ToggleWiki() end

-- Jiny jazyk (Lang.lua): odstavce detailu se prekladaji a lamou znovu.
if HeroDefense_Lang then
    HeroDefense_Lang.OnChange(function() if frame:IsShown() then Redraw() end end)
end
