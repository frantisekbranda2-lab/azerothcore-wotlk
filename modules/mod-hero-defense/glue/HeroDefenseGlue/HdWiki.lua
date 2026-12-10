-- Hero Defense: encyklopedie v menu (changelog 50, protokol v src/hd_wiki.h).
-- Stejny obsah a rozlozeni jako okno ve hre (addon Wiki.lua): ctyri zalozky (Jednotky, Predmety,
-- Hrdinove, Vlny), vlevo seznam s filtrem skupiny, vpravo detail polozky s odkazy na dalsi polozky.
-- Obsah sklada server; menu se pta prikazem "W;L;zalozka" a "W;D;zalozka;id" stejnou cestou jako
-- lobby (HeroDefense_LobbySend), odpoved jsou radky HD_GLUE_DATA zakoncene LE. Ptat se smi jen
-- serveru, ktery lobby umi (HdLobby.supported): starsi by odpovedel stavem lobby a okno by zustalo
-- prazdne.

local WIDTH, HEIGHT = 960, 640;
local LIST_W = 300;
local LIST_ROWS, LIST_H = 20, 22;
local DETAIL_ROWS, DETAIL_H = 24, 17;
local TOP = 108;
local FILTERS = 11;
local TAB_NAMES = { "Jednotky", "Predmety", "Hrdinove", "Vlny" };
local root = CharacterSelectUI;

local COLORS = {
    w = { 1, 1, 1 }, y = { 1, 0.82, 0 }, r = { 1, 0.35, 0.3 }, d = { 0.6, 0.6, 0.6 },
    ["2"] = { 0.12, 1, 0 }, ["3"] = { 0, 0.55, 1 }, ["4"] = { 0.75, 0.35, 1 }, ["5"] = { 1, 0.5, 0 },
};

local tabs = {};
for i = 1, 4 do
    tabs[i] = { groups = {}, entries = {}, loaded = false, asked = false, filter = "", listOffset = 0 };
end
local details = {};
local activeTab = 1;
local detailOffset = 0;
local incomingList, incomingDetail;
local Redraw;

local function Split(s)
    local t = {};
    local start = 1;
    while ( true ) do
        local i = string.find(s, ";", start, 1);
        if ( not i ) then
            table.insert(t, string.sub(s, start));
            return t;
        end
        table.insert(t, string.sub(s, start, i - 1));
        start = i + 1;
    end
end

local function Send(command)
    if ( HdLobby and HdLobby.supported and HeroDefense_LobbySend ) then
        HeroDefense_LobbySend("W;"..command);
        return true;
    end
    return false;
end

local function SetColor(fs, code)
    local c = COLORS[code or "w"] or COLORS.w;
    fs:SetTextColor(c[1], c[2], c[3]);
end

-- ---- okno -----------------------------------------------------------------------------

local panel = HDG.Panel("HdWikiPanel", root, WIDTH, HEIGHT);
panel:SetPoint("CENTER", root, "CENTER", 0, -24);     -- pod nadpisem hry
panel:SetFrameStrata("DIALOG");
panel:EnableMouse(true);
panel:Hide();
-- Panely HDG jsou pruhledne: cerny podklad o uroven niz, videt jen s oknem.
local under = CreateFrame("Frame", nil, root);
under:SetFrameStrata("DIALOG");
under:SetFrameLevel(math.max(0, panel:GetFrameLevel() - 1));
under:SetAllPoints(panel);
under:EnableMouse(true);
under.fill = under:CreateTexture(nil, "BACKGROUND");
under.fill:SetTexture(HDG.WHITE);
under.fill:SetVertexColor(0, 0, 0, 1);
under.fill:SetAllPoints(under);
under:Hide();
panel:SetScript("OnShow", function() under:Show(); end);
panel:SetScript("OnHide", function() under:Hide(); end);
HDG.Dim(panel, function() panel:Hide(); end);
HDG.Header(panel, "Encyklopedie", 220);

local function Toggle(name, parent, width, height)
    local t = CreateFrame("Button", name, parent);
    t:SetWidth(width);
    t:SetHeight(height);
    t:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(t, false);
    t.label = HDG.Text(t, "GlueFontNormalSmall", "CENTER", t, "CENTER", 0, 0);
    return t;
end

local TAB_GAP = 8;
local TAB_W = ( WIDTH - 40 - 3 * TAB_GAP ) / 4;
local tabButtons = {};
for i = 1, 4 do
    local t = Toggle("HdWikiTab"..i, panel, TAB_W, 32);
    t:SetPoint("TOPLEFT", panel, "TOPLEFT", 20 + (i - 1) * (TAB_W + TAB_GAP), -32);
    t.label:SetText(TAB_NAMES[i]);
    tabButtons[i] = t;
end

local FILTER_W = ( WIDTH - 40 - (FILTERS - 1) * 4 ) / FILTERS;
local filterButtons = {};
for i = 1, FILTERS do
    local b = Toggle("HdWikiFilter"..i, panel, FILTER_W, 26);
    b:SetPoint("TOPLEFT", panel, "TOPLEFT", 20 + (i - 1) * (FILTER_W + 4), -72);
    b:Hide();
    filterButtons[i] = b;
end

local list = HDG.Slot("HdWikiList", panel, LIST_W, LIST_ROWS * LIST_H + 8);
list:SetPoint("TOPLEFT", panel, "TOPLEFT", 20, -TOP);
list:EnableMouse(true);
list:EnableMouseWheel(true);

local listRows = {};
for i = 1, LIST_ROWS do
    local r = CreateFrame("Button", "HdWikiRow"..i, list);
    r:SetWidth(LIST_W - 22);      -- vpravo posuvnik
    r:SetHeight(LIST_H);
    r:SetPoint("TOPLEFT", list, "TOPLEFT", 4, -4 - (i - 1) * LIST_H);
    r.bg = r:CreateTexture(nil, "BACKGROUND");
    r.bg:SetTexture(HDG.WHITE);
    r.bg:SetAllPoints(r);
    r.bg:SetVertexColor(1, 0.82, 0, 0);
    r.name = r:CreateFontString(nil, "OVERLAY", "GlueFontHighlightSmall");
    r.name:SetJustifyH("LEFT");
    r.name:SetWordWrap(false);      -- dlouhe jmeno se usekne, nezalomi do dalsiho radku
    r.note = HDG.Text(r, "GlueFontDisableSmall", "RIGHT", r, "RIGHT", -6, 0);
    r:EnableMouseWheel(true);
    r:Hide();
    listRows[i] = r;
end
local listMore = HDG.Text(panel, "GlueFontDisableSmall", "TOPLEFT", list, "BOTTOMLEFT", 4, -8);

local detail = HDG.Slot("HdWikiDetail", panel, WIDTH - LIST_W - 52, LIST_ROWS * LIST_H + 8);
detail:SetPoint("TOPLEFT", list, "TOPRIGHT", 12, 0);
detail:EnableMouse(true);
detail:EnableMouseWheel(true);
local detailTitle = HDG.Text(detail, "GlueFontNormal", "TOPLEFT", detail, "TOPLEFT", 12, -10);

local detailRows = {};
for i = 1, DETAIL_ROWS do
    local r = CreateFrame("Button", "HdWikiLine"..i, detail);
    r:SetWidth(WIDTH - LIST_W - 90);
    r:SetHeight(DETAIL_H);
    r:SetPoint("TOPLEFT", detail, "TOPLEFT", 12, -34 - (i - 1) * DETAIL_H);
    r.text = r:CreateFontString(nil, "OVERLAY", "GlueFontHighlightSmall");
    r.text:SetJustifyH("LEFT");
    -- Udaj "Nazev: hodnota": nazev zvlast (jina barva), hodnota hned za nim.
    r.value = r:CreateFontString(nil, "OVERLAY", "GlueFontHighlightSmall");
    r.value:SetPoint("LEFT", r.text, "RIGHT", 5, 0);
    r.note = HDG.Text(r, "GlueFontDisableSmall", "RIGHT", r, "RIGHT", -8, 0);
    r:EnableMouseWheel(true);
    r:Hide();
    detailRows[i] = r;
end
local detailMore = HDG.Text(panel, "GlueFontDisableSmall", "TOPRIGHT", detail, "BOTTOMRIGHT", -4, -8);
local listBar = HDG.ScrollBar(list);
local detailBar = HDG.ScrollBar(detail);

local closeButton = HDG.Button("HdWikiClose", panel, "Zavrit", 150, 34);
closeButton:SetPoint("BOTTOM", panel, "BOTTOM", 0, 14);
closeButton:SetScript("OnClick", function() panel:Hide(); end);

-- ---- data -----------------------------------------------------------------------------

local function Visible(t)
    local out = {};
    for _, e in ipairs(t.entries) do
        if ( t.filter == "" or e.group == "" or e.group == t.filter ) then
            table.insert(out, e);
        end
    end
    return out;
end

local function Select(tabNo, id)
    local t = tabs[tabNo];
    t.selected = id;
    detailOffset = 0;
    if ( not details[tabNo..":"..id] ) then
        Send("D;"..tabNo..";"..id);
    end
    Redraw();
end

local function Follow(tabNo, id)
    local t = tabs[tabNo];
    for _, e in ipairs(t.entries) do
        if ( e.id == id ) then
            if ( t.filter ~= "" and e.group ~= "" and e.group ~= t.filter ) then
                t.filter = e.group;
            end
            break;
        end
    end
    Select(tabNo, id);
    local visible = Visible(t);
    for i, e in ipairs(visible) do
        if ( e.id == id ) then
            if ( i <= t.listOffset or i > t.listOffset + LIST_ROWS ) then
                t.listOffset = i - 3;
            end
            break;
        end
    end
    Redraw();
end

-- force = okno se prave otevrelo: zalozka, ktera se nenacetla, se zepta znovu.
local function OpenTab(tabNo, force)
    activeTab = tabNo;
    detailOffset = 0;
    local t = tabs[tabNo];
    if ( not t.loaded and ( force or not t.asked ) ) then
        t.asked = Send("L;"..tabNo);
    end
    Redraw();
end

-- ---- vykresleni -----------------------------------------------------------------------

Redraw = function()
    local t = tabs[activeTab];
    for i = 1, 4 do
        HDG.SlotColors(tabButtons[i], i == activeTab);
        tabButtons[i].label:SetTextColor(1, 0.82, 0);
    end

    -- Filtr: "Vse" a skupiny zalozky, tlacitka pres sirku okna (cim min skupin, tim sirsi).
    local groups = t.groups;
    local shown = math.min(FILTERS, table.getn(groups) + 1);
    local width = math.min(160, ( WIDTH - 40 - (shown - 1) * 4 ) / shown);
    for i = 1, FILTERS do
        local b = filterButtons[i];
        local g = i > 1 and groups[i - 1] or nil;
        if ( table.getn(groups) == 0 or ( i > 1 and not g ) ) then
            b:Hide();
        else
            b:SetWidth(width);
            b:ClearAllPoints();
            b:SetPoint("TOPLEFT", panel, "TOPLEFT", 20 + (i - 1) * (width + 4), -72);
            local key = g and g.key or "";
            b.label:SetText(g and g.name or "Vse");
            HDG.SlotColors(b, t.filter == key);
            b:SetScript("OnClick", function()
                t.filter = key;
                t.listOffset = 0;
                Redraw();
            end);
            b:Show();
        end
    end

    local visible = Visible(t);
    local total = table.getn(visible);
    if ( t.listOffset > total - LIST_ROWS ) then t.listOffset = total - LIST_ROWS; end
    if ( t.listOffset < 0 ) then t.listOffset = 0; end
    for i = 1, LIST_ROWS do
        local r, e = listRows[i], visible[t.listOffset + i];
        if ( not e ) then
            r:Hide();
        else
            r.name:ClearAllPoints();
            r.name:SetPoint("LEFT", r, "LEFT", 6 + (e.indent or 0) * 14, 0);
            r.name:SetWidth(LIST_W - 78 - (e.indent or 0) * 14);
            r.name:SetText(e.name);
            r.note:SetText(e.note or "");
            SetColor(r.name, e.color);
            if ( e.id == "" ) then
                r.bg:SetVertexColor(1, 1, 1, 0.06);
                r:SetScript("OnClick", function() end);
            else
                r.bg:SetVertexColor(1, 0.82, 0, t.selected == e.id and 0.22 or 0);
                local id = e.id;
                r:SetScript("OnClick", function() Select(activeTab, id); end);
            end
            r:Show();
        end
    end
    listBar.Set(t.listOffset, LIST_ROWS, t.loaded and total or 0);
    if ( not t.loaded ) then
        listMore:SetText(t.asked and "Nacitam..." or "Server encyklopedii neumi.");
    elseif ( total > LIST_ROWS ) then
        listMore:SetText((t.listOffset + 1).." - "..math.min(t.listOffset + LIST_ROWS, total).." z "..total);
    else
        listMore:SetText("");
    end

    local d = t.selected and details[activeTab..":"..t.selected] or nil;
    if ( not d ) then
        detailTitle:SetText(t.selected and "Nacitam..." or "Vyber polozku ze seznamu vlevo");
        SetColor(detailTitle, "d");
        for i = 1, DETAIL_ROWS do detailRows[i]:Hide(); end
        detailMore:SetText("");
        detailBar.Set(0, DETAIL_ROWS, 0);
        return;
    end
    detailTitle:SetText(d.title);
    SetColor(detailTitle, d.color == "w" and "y" or d.color);
    local dLines = HeroDefense_Lang and HeroDefense_Lang.Paragraphs(d, 70) or d.lines;
    local lines = table.getn(dLines);
    if ( detailOffset > lines - DETAIL_ROWS ) then detailOffset = lines - DETAIL_ROWS; end
    if ( detailOffset < 0 ) then detailOffset = 0; end
    for i = 1, DETAIL_ROWS do
        local r, l = detailRows[i], dLines[detailOffset + i];
        if ( not l ) then
            r:Hide();
        else
            r.text:ClearAllPoints();
            r.text:SetPoint("LEFT", r, "LEFT", (l.indent or 0) * 16, 0);
            r.note:SetText(l.note or "");
            r.value:SetText("");
            if ( l.link ) then
                r.text:SetText((l.current and "> " or "- ")..l.text);
                if ( l.current ) then
                    r.text:SetTextColor(1, 0.82, 0);
                    r:SetScript("OnClick", function() end);
                else
                    r.text:SetTextColor(0.45, 0.8, 1);
                    local id = l.link;
                    r:SetScript("OnClick", function() Follow(activeTab, id); end);
                end
            else
                r:SetScript("OnClick", function() end);
                if ( l.style == "h" ) then
                    r.text:SetText(l.text);
                    r.text:SetTextColor(1, 0.82, 0);
                elseif ( l.style == "s" ) then
                    local at = string.find(l.text, ": ", 1, 1);
                    if ( at ) then
                        r.text:SetText(string.sub(l.text, 1, at));
                        r.value:SetText(string.sub(l.text, at + 2));
                    else
                        r.text:SetText(l.text);
                    end
                    r.text:SetTextColor(0.78, 0.69, 0.44);
                    r.value:SetTextColor(1, 1, 1);
                else
                    r.text:SetText(l.text);
                    r.text:SetTextColor(0.86, 0.86, 0.86);
                end
            end
            r:Show();
        end
    end
    detailBar.Set(detailOffset, DETAIL_ROWS, lines);
    if ( lines > DETAIL_ROWS ) then
        detailMore:SetText((detailOffset + 1).." - "..math.min(detailOffset + DETAIL_ROWS, lines).." z "..lines);
    else
        detailMore:SetText("");
    end
end

for i = 1, 4 do
    local n = i;
    tabButtons[i]:SetScript("OnClick", function() OpenTab(n); end);
end

local function ListWheel(self, delta)
    local t = tabs[activeTab];
    t.listOffset = t.listOffset - (delta or 0) * 3;
    Redraw();
end
local function DetailWheel(self, delta)
    detailOffset = detailOffset - (delta or 0) * 3;
    Redraw();
end
listBar.onJump = function(first) tabs[activeTab].listOffset = first; Redraw(); end;
detailBar.onJump = function(first) detailOffset = first; Redraw(); end;
list:SetScript("OnMouseWheel", ListWheel);
detail:SetScript("OnMouseWheel", DetailWheel);
for i = 1, LIST_ROWS do listRows[i]:SetScript("OnMouseWheel", ListWheel); end
for i = 1, DETAIL_ROWS do detailRows[i]:SetScript("OnMouseWheel", DetailWheel); end

-- ---- radky serveru --------------------------------------------------------------------

local dataFrame = CreateFrame("Frame", "HdWikiDataFrame");
dataFrame:RegisterEvent("HD_GLUE_DATA");
dataFrame:SetScript("OnEvent", function(self, event, line)
    line = line or "";
    if ( string.sub(line, 1, 1) ~= "W" ) then
        return;
    end
    local f = Split(line);
    local op = f[1];
    if ( op == "WB" ) then
        incomingList = { tab = tonumber(f[2]) or 0, groups = {}, entries = {} };
    elseif ( op == "WG" and incomingList ) then
        table.insert(incomingList.groups, { key = f[2] or "", name = f[3] or "" });
    elseif ( op == "WE" and incomingList ) then
        table.insert(incomingList.entries, {
            id = f[2] or "", group = f[3] or "", indent = tonumber(f[4]) or 0, color = f[5] or "w",
            name = f[6] or "", note = f[7] or "",
        });
    elseif ( op == "WX" and incomingList ) then
        local t = tabs[incomingList.tab];
        if ( t ) then
            t.groups = incomingList.groups;
            t.entries = incomingList.entries;
            t.loaded = true;
            if ( not t.selected and t.entries[1] and t.entries[1].id ~= "" ) then
                t.selected = t.entries[1].id;
                Send("D;"..incomingList.tab..";"..t.selected);
            end
        end
        incomingList = nil;
        if ( panel:IsShown() ) then Redraw(); end
    elseif ( op == "WDB" ) then
        incomingDetail = { tab = tonumber(f[2]) or 0, id = f[3] or "", color = f[4] or "w", title = f[5] or "", lines = {} };
    elseif ( op == "WD" and incomingDetail ) then
        local at = string.find(line, ";", 4, 1);
        table.insert(incomingDetail.lines, { style = f[2] or "t", text = at and string.sub(line, at + 1) or "" });
    elseif ( op == "WDL" and incomingDetail ) then
        table.insert(incomingDetail.lines, {
            link = f[2] or "", indent = tonumber(f[3]) or 0, current = f[4] == "1", text = f[5] or "", note = f[6] or "",
        });
    elseif ( op == "WDX" and incomingDetail ) then
        details[incomingDetail.tab..":"..incomingDetail.id] = incomingDetail;
        incomingDetail = nil;
        if ( panel:IsShown() ) then Redraw(); end
    end
end);

function HdWiki_Toggle()
    if ( panel:IsShown() ) then
        panel:Hide();
    else
        panel:Show();
        OpenTab(activeTab, true);
    end
end

-- Jiny jazyk (HdLang.lua): odstavce detailu se prekladaji a lamou znovu.
if ( HeroDefense_Lang ) then
    HeroDefense_Lang.OnChange(function() if ( panel:IsShown() ) then Redraw(); end end);
end
