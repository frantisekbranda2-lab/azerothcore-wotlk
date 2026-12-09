-- Hero Defense: lobby v menu (changelog 45, zalozky changelog 46; protokol v src/hd_lobby.h).
-- Lobby je skupina uctu s vlastni instanci hry. Okno Lobby (tlacitko v menu) ma tri zalozky,
-- videt je vzdy jedna pres cele okno: Moje lobby (clenove: ucet a hrdina, zadosti o vstup),
-- Hraci online (hledani, Pozvat) a Lobby na serveru (hledani, Pozadat o vstup). Pozvanka
-- a zadost o vstup vyskoci jako dotaz i mimo okno.
-- Pratele (changelog 47): na zalozce Hraci online se hrac vybere kliknutim na radek a tlacitko
-- vlevo dole (jinde Zalozit lobby / Odejit z lobby) ho prida do pratel nebo z nich odebere.
-- Pratele jsou v seznamu vzdy prvni, podle abecedy.
--
-- Klient v menu sam ze site necte: menu se serveru pta prikazem "LB;S" kazde 2 s, odpoved je
-- cely stav v radcich HD_GLUE_DATA (LB zacatek ... LE konec). Ptat se smi jen serveru, ktery
-- lobby umi (posle radek LV se seznamem postav): starsi server by neodpovedel a spojeni v menu
-- by zustalo cekat.

HdLobby = {
    supported = false,
    lobby = 0, leader = "", amLeader = false, playing = 0,
    members = {}, invites = {}, requests = {}, lobbies = {}, online = {},
};

local POLL_SECONDS = 2;
local POLL_RETRY_SECONDS = 10;
local ROWS = 10;
local LIST_W = 680;
local TAB_MINE, TAB_ONLINE, TAB_LOBBIES = 1, 2, 3;
local root = CharacterSelectUI;

local CLASS_BY_ID = { [1] = "WARRIOR", [3] = "HUNTER", [7] = "SHAMAN", [8] = "MAGE", [9] = "WARLOCK" };
local STATE_TEXT = { [0] = "odpojen", [1] = "v menu", [2] = "ve hre" };
local STATE_COLOR = { [0] = { 0.5, 0.5, 0.5 }, [1] = { 1, 1, 1 }, [2] = { 0.4, 1, 0.4 } };
local GOLD = { 1, 0.82, 0 };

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

local waiting, waitingFor = false, 0;

local function Send(command)
    if ( not HdLobby.supported or not HeroDefense_LobbySend ) then
        return;
    end
    waiting = true;
    waitingFor = 0;
    HeroDefense_LobbySend("LB;"..command);
end

-- ---- okno -----------------------------------------------------------------------------

-- Okno lezi pres menu a panel hrdiny: panely HDG jsou pruhledne, proto pod sebe dostane cerny
-- podklad (ramec o uroven niz), ktery je videt jen s nim a nepousti kliknuti na tlacitka pod nim.
local function Opaque(f)
    local b = CreateFrame("Frame", nil, f:GetParent());
    b:SetFrameStrata(f:GetFrameStrata());
    b:SetFrameLevel(math.max(0, f:GetFrameLevel() - 1));
    b:SetAllPoints(f);
    b:EnableMouse(true);
    local t = b:CreateTexture(nil, "BACKGROUND");
    t:SetTexture(HDG.WHITE);
    t:SetVertexColor(0, 0, 0, 1);
    t:SetAllPoints(b);
    b:Hide();
    f:SetScript("OnShow", function() b:Show(); end);
    f:SetScript("OnHide", function() b:Hide(); end);
end

local panel = HDG.Panel("HdLobbyPanel", root, LIST_W + 40, 520);
panel:SetPoint("CENTER", root, "CENTER", 0, 0);
panel:SetFrameStrata("DIALOG");
panel:EnableMouse(true);
panel:Hide();
Opaque(panel);
HDG.Dim(panel, function() panel:Hide(); end);
HDG.Header(panel, "Lobby", 220);

local Redraw;
local activeTab = TAB_MINE;
local selected;     -- ucet vybrany na zalozce Hraci online

-- Zalozky: tri prepinace pres sirku okna, vybrana je zvyraznena jako vybrany hrdina v seznamu.
local TAB_GAP = 8;
local TAB_W = ( LIST_W - 2 * TAB_GAP ) / 3;
local tabs = {};
for i = 1, 3 do
    local t = CreateFrame("Button", "HdLobbyTab"..i, panel);
    t:SetWidth(TAB_W);
    t:SetHeight(32);
    t:SetPoint("TOPLEFT", panel, "TOPLEFT", 20 + (i - 1) * (TAB_W + TAB_GAP), -36);
    t:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(t, false);
    t.label = HDG.Text(t, "GlueFontNormalSmall", "CENTER", t, "CENTER", 0, 0);
    t:SetScript("OnClick", function()
        activeTab = i;
        selected = nil;
        Redraw();
    end);
    tabs[i] = t;
end

-- Pod zalozkami: u Moje lobby veta o lobby, u seznamu hledani.
local infoText = HDG.Text(panel, "GlueFontHighlightSmall", "TOPLEFT", panel, "TOPLEFT", 24, -84);
infoText:SetWidth(LIST_W - 8);
infoText:SetJustifyH("LEFT");

local search = CreateFrame("EditBox", "HdLobbySearch", panel);
search:SetWidth(LIST_W);
search:SetHeight(28);
search:SetPoint("TOPLEFT", panel, "TOPLEFT", 20, -76);
search:SetBackdrop(HDG.SLOT_BACKDROP);
HDG.SlotColors(search, false);
search:SetFontObject(GlueEditBoxFont);
search:SetTextInsets(10, 10, 0, 0);
search:SetMaxLetters(24);
search:SetAutoFocus(false);
search:SetScript("OnEscapePressed", function(self) self:SetText(""); self:ClearFocus(); end);
search:SetScript("OnEnterPressed", function(self) self:ClearFocus(); end);
local searchHint = HDG.Text(search, "GlueFontDisableSmall", "LEFT", search, "LEFT", 10, 0);

-- Radek seznamu pres sirku okna: tri sloupce textu (kdo, hrdina, stav) a az dve tlacitka vpravo.
-- Tentyz radek slouzi i jako mezititulek (bez ramecku, zlaty text).
local rows = {};
for i = 1, ROWS do
    local r = CreateFrame("Button", "HdLobbyRow"..i, panel);
    r:SetWidth(LIST_W);
    r:SetHeight(32);
    r:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(r, false);
    r:SetScript("OnClick", function(self)
        if ( self.key ) then
            selected = selected ~= self.key and self.key or nil;
            Redraw();
        end
    end);
    r:SetPoint("TOPLEFT", panel, "TOPLEFT", 20, -112 - (i - 1) * 34);
    r.a = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 10, 0);
    r.b = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 230, 0);
    r.c = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 420, 0);
    r.buttons = {};
    for j = 1, 2 do
        local b = HDG.Button("HdLobbyRow"..i.."B"..j, r, "", 84, 24);
        b:SetPoint("RIGHT", r, "RIGHT", -4 - (j - 1) * 88, 0);
        b:Hide();
        r.buttons[j] = b;
    end
    r:Hide();
    rows[i] = r;
end
local moreText = HDG.Text(panel, "GlueFontDisableSmall", "TOPLEFT", panel, "TOPLEFT", 24, -112 - ROWS * 34);
local emptyText = HDG.Text(panel, "GlueFontDisable", "TOP", panel, "TOP", 0, -200);
emptyText:SetWidth(LIST_W - 80);

local mineButton = HDG.Button("HdLobbyMineButton", panel, "Zalozit lobby", 180, 34);
mineButton:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", 20, 16);
local noticeText = HDG.Text(panel, "GlueFontNormalSmall", "BOTTOM", panel, "BOTTOM", 0, 26);
noticeText:SetWidth(LIST_W - 380);
local closeButton = HDG.Button("HdLobbyClose", panel, "Zavrit", 150, 34);
closeButton:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -20, 16);
closeButton:SetScript("OnClick", function() panel:Hide(); end);

local function HeroText(e)
    local file = CLASS_BY_ID[e.class or 0];
    local cinfo = file and HDG.CLASS[file];
    if ( not e.hero or e.hero == "" ) then
        return "hrdina nevybran";
    end
    return e.hero..( cinfo and "  -  "..cinfo.name or "" );
end

-- ---- dotaz (pozvanka, zadost o vstup) ---------------------------------------------------

local ask = HDG.Panel("HdLobbyAsk", root, 440, 190);
ask:SetPoint("CENTER", root, "CENTER", 0, 60);
ask:SetFrameStrata("FULLSCREEN_DIALOG");
ask:EnableMouse(true);
ask:Hide();
Opaque(ask);
HDG.Dim(ask);
local _, askTitle = HDG.Header(ask, "", 240);
local askText = HDG.Text(ask, "GlueFontHighlight", "TOP", ask, "TOP", 0, -56);
askText:SetWidth(390);
local askYes = HDG.Button("HdLobbyAskYes", ask, "Prijmout", 150, 38);
askYes:SetPoint("BOTTOMRIGHT", ask, "BOTTOM", -8, 22);
local askNo = HDG.Button("HdLobbyAskNo", ask, "Odmitnout", 150, 38);
askNo:SetPoint("BOTTOMLEFT", ask, "BOTTOM", 8, 22);

-- Na co uz hrac odpovedel; drzi se, dokud to server ve stavu jeste posila.
local answered = {};
local asking;

local function Answer(command)
    if ( asking ) then
        answered[asking.key] = true;
        Send(command);
        asking = nil;
    end
    ask:Hide();
end

local function UpdateAsk()
    local seen = {};
    local nextAsk;
    for _, e in ipairs(HdLobby.invites) do
        local key = "I"..e.id;
        seen[key] = true;
        if ( not nextAsk and not answered[key] ) then
            nextAsk = {
                key = key, title = "Pozvanka do lobby",
                text = e.leader.." te zve do sveho lobby (hracu: "..e.count.."). Prijetim opustis sve dosavadni lobby.",
                yes = "A;"..e.id, no = "D;"..e.id,
            };
        end
    end
    for _, e in ipairs(HdLobby.requests) do
        local key = "Q"..e.name;
        seen[key] = true;
        if ( not nextAsk and not answered[key] ) then
            nextAsk = {
                key = key, title = "Zadost o vstup",
                text = e.name.." ("..HeroText(e)..") zada o vstup do tveho lobby.",
                yes = "Y;"..e.name, no = "X;"..e.name,
            };
        end
    end
    for key in pairs(answered) do
        if ( not seen[key] ) then answered[key] = nil; end
    end
    if ( not nextAsk ) then
        asking = nil;
        ask:Hide();
        return;
    end
    if ( asking and asking.key == nextAsk.key and ask:IsShown() ) then
        return;
    end
    asking = nextAsk;
    askTitle:SetText(nextAsk.title);
    askText:SetText(nextAsk.text);
    ask:Show();
end
askYes:SetScript("OnClick", function() if ( asking ) then Answer(asking.yes); end end);
askNo:SetScript("OnClick", function() if ( asking ) then Answer(asking.no); end end);

-- ---- vykresleni -----------------------------------------------------------------------

local function Matches(needle, ...)
    if ( needle == "" ) then return true; end
    for i = 1, select("#", ...) do
        local s = select(i, ...);
        if ( s and string.find(string.lower(s), needle, 1, true) ) then return true; end
    end
    return false;
end

local function SetButton(b, action)
    if ( not action ) then
        b:Hide();
        return;
    end
    b:SetText(action.text);
    if ( action.command ) then
        local command = action.command;
        b:SetScript("OnClick", function() Send(command); end);
        b:Enable();
    else
        b:SetScript("OnClick", function() end);
        b:Disable();
    end
    b:Show();
end

local function StateText(e)
    return STATE_TEXT[e.state] or "", STATE_COLOR[e.state] or STATE_COLOR[1];
end

-- Polozky zalozky: { a, b, c, color (sloupce c), actions = { vpravo, vlevo od nej }, header }.
local function MineItems(L)
    local items = {};
    for _, e in ipairs(L.members) do
        local state, color = StateText(e);
        table.insert(items, {
            a = e.name..( e.name == L.leader and "  (vede)" or "" ), b = HeroText(e), c = state, color = color,
            actions = { L.amLeader and e.name ~= L.leader and { text = "Vyradit", command = "K;"..e.name } or nil },
        });
    end
    if ( L.amLeader and #L.requests > 0 ) then
        table.insert(items, { header = "Zadosti o vstup" });
        for _, e in ipairs(L.requests) do
            table.insert(items, {
                a = e.name, b = HeroText(e), c = "",
                actions = { { text = "Zamitnout", command = "X;"..e.name }, { text = "Prijmout", command = "Y;"..e.name } },
            });
        end
    end
    return items, #items;
end

-- Pratele prvni, v obou skupinach podle abecedy.
local function OnlineOrder(a, b)
    if ( a.friend ~= b.friend ) then return a.friend; end
    return string.lower(a.name) < string.lower(b.name);
end

local function OnlineItems(L, needle)
    local items = {};
    local list = {};
    for _, e in ipairs(L.online) do table.insert(list, e); end
    table.sort(list, OnlineOrder);
    for _, e in ipairs(list) do
        if ( Matches(needle, e.name, e.hero) ) then
            local state, color = StateText(e);
            local action;
            if ( L.lobby > 0 and e.lobby == L.lobby ) then
                state = "v mem lobby";
            elseif ( e.invited ) then
                action = { text = "Pozvan" };
            else
                action = { text = "Pozvat", command = "I;"..e.name };
            end
            table.insert(items, { a = e.name..( e.friend and "  (pritel)" or "" ), b = HeroText(e), c = state, color = color,
                                  actions = { action }, key = e.name, friend = e.friend });
        end
    end
    return items, #L.online;
end

local function LobbyItems(L, needle)
    local items = {};
    for _, e in ipairs(L.lobbies) do
        if ( Matches(needle, e.leader) ) then
            local action;
            local note = "";
            if ( e.id == L.lobby ) then
                note = "moje";
            elseif ( e.mark == 2 ) then
                note = "pozvanka";
                action = { text = "Vstoupit", command = "A;"..e.id };
            elseif ( e.mark == 1 ) then
                action = { text = "Zadano" };
            else
                action = { text = "Pozadat", command = "J;"..e.id };
            end
            table.insert(items, { a = "Lobby hrace "..e.leader, b = "Hracu: "..e.count, c = note, color = GOLD, actions = { action } });
        end
    end
    return items, #L.lobbies;
end

local shownNeedle;

Redraw = function()
    local L = HdLobby;

    -- Stitek tlacitka v menu a poznamka u vybraneho hrdiny.
    if ( HdMenuLobby ) then
        HdMenuLobby:SetText(L.lobby > 0 and "Lobby ("..#L.members..")" or "Lobby");
    end
    if ( HdSelect and HdSelect.statNote and L.supported ) then
        if ( L.lobby > 0 ) then
            HdSelect.statNote:SetText("Lobby: hracu "..#L.members..", vede "..L.leader..( L.playing > 0 and ". Ve hre: "..L.playing or "" )..".");
        else
            HdSelect.statNote:SetText("Bez lobby. Hrat zalozi vlastni hru; spoluhrace pozves v Lobby.");
        end
    end

    -- Zalozky s pocty; u Moje lobby navic pocet cekajicich zadosti.
    local waitingRequests = L.amLeader and #L.requests or 0;
    tabs[TAB_MINE].label:SetText("Moje lobby"..( L.lobby > 0 and " ("..#L.members..")" or "" )
        ..( waitingRequests > 0 and "  -  zadosti: "..waitingRequests or "" ));
    tabs[TAB_ONLINE].label:SetText("Hraci online ("..#L.online..")");
    tabs[TAB_LOBBIES].label:SetText("Lobby na serveru ("..#L.lobbies..")");
    for i = 1, 3 do
        HDG.SlotColors(tabs[i], i == activeTab);
        if ( i == activeTab ) then
            tabs[i].label:SetTextColor(1, 1, 1);
        else
            tabs[i].label:SetTextColor(GOLD[1], GOLD[2], GOLD[3]);
        end
    end

    local needle = string.lower(search:GetText() or "");
    shownNeedle = needle;
    local items, total, empty;
    if ( activeTab == TAB_MINE ) then
        search:Hide();
        infoText:Show();
        if ( L.lobby > 0 ) then
            infoText:SetText("Vede "..L.leader..". Do hry vstoupi kazdy clen tlacitkem Hrat"..( L.playing > 0 and "; ve hre uz je "..L.playing.."." or "." ));
        else
            infoText:SetText("Nejsi v zadnem lobby.");
        end
        items, total = MineItems(L);
        empty = "Zaloz lobby a pozvi hrace na zalozce Hraci online, nebo pozadej o vstup na zalozce Lobby na serveru.";
    else
        infoText:Hide();
        search:Show();
        if ( needle == "" ) then searchHint:Show(); else searchHint:Hide(); end
        if ( activeTab == TAB_ONLINE ) then
            searchHint:SetText("Hledat ucet nebo hrdinu");
            items, total = OnlineItems(L, needle);
            empty = total == 0 and "Nikdo dalsi neni online." or "Hledani nic nenaslo.";
        else
            searchHint:SetText("Hledat lobby podle vedouciho");
            items, total = LobbyItems(L, needle);
            empty = total == 0 and "Zadne lobby zatim neni." or "Hledani nic nenaslo.";
        end
    end

    -- Tlacitko vlevo dole: na zalozce Hraci online pratele (pro vybraneho hrace), jinde lobby.
    local picked;
    if ( activeTab == TAB_ONLINE ) then
        for _, e in ipairs(items) do
            if ( e.key == selected ) then picked = e; end
        end
        if ( not picked ) then selected = nil; end
        if ( picked and picked.friend ) then
            mineButton:SetText("Odebrat z pratel");
            mineButton:SetScript("OnClick", function() Send("U;"..picked.key); end);
            mineButton:Enable();
        elseif ( picked ) then
            mineButton:SetText("Pridat do pratel");
            mineButton:SetScript("OnClick", function() Send("F;"..picked.key); end);
            mineButton:Enable();
        else
            mineButton:SetText("Pridat do pratel");
            mineButton:SetScript("OnClick", function() end);
            mineButton:Disable();
        end
    else
        mineButton:Enable();
        if ( L.lobby > 0 ) then
            mineButton:SetText("Odejit z lobby");
            mineButton:SetScript("OnClick", function() Send("L"); end);
        else
            mineButton:SetText("Zalozit lobby");
            mineButton:SetScript("OnClick", function() Send("N"); end);
        end
    end

    for i = 1, ROWS do
        local r, e = rows[i], items[i];
        rows[i].key = e and activeTab == TAB_ONLINE and e.key or nil;
        if ( not e ) then
            r:Hide();
        elseif ( e.header ) then
            r:SetBackdropColor(0, 0, 0, 0);
            r:SetBackdropBorderColor(0, 0, 0, 0);
            r.a:SetText(e.header);
            r.a:SetTextColor(GOLD[1], GOLD[2], GOLD[3]);
            r.b:SetText("");
            r.c:SetText("");
            SetButton(r.buttons[1]);
            SetButton(r.buttons[2]);
            r:Show();
        else
            HDG.SlotColors(r, picked == e);
            r.a:SetText(e.a);
            if ( e.friend ) then
                r.a:SetTextColor(GOLD[1], GOLD[2], GOLD[3]);
            else
                r.a:SetTextColor(1, 1, 1);
            end
            r.b:SetText(e.b or "");
            r.c:SetText(e.c or "");
            local c = e.color or STATE_COLOR[1];
            r.c:SetTextColor(c[1], c[2], c[3]);
            SetButton(r.buttons[1], e.actions and e.actions[1]);
            SetButton(r.buttons[2], e.actions and e.actions[2]);
            r:Show();
        end
    end
    if ( #items > ROWS ) then
        moreText:SetText("a dalsich "..( #items - ROWS )..( activeTab == TAB_MINE and "" or ", zpresni hledani" ));
    elseif ( activeTab == TAB_ONLINE and #items > 0 and not picked ) then
        moreText:SetText("Kliknutim vyber hrace; tlacitkem vlevo dole ho pridas do pratel.");
    else
        moreText:SetText("");
    end
    emptyText:SetText(#items == 0 and empty or "");

    UpdateAsk();
end

-- ---- data ze serveru ------------------------------------------------------------------

local incoming;
local noticeFor = 0;

local dataFrame = CreateFrame("Frame", "HdLobbyDataFrame");
dataFrame:RegisterEvent("HD_GLUE_DATA");
dataFrame:SetScript("OnEvent", function(self, event, line)
    local f = Split(line or "");
    local kind = f[1];
    if ( kind == "LV" ) then
        HdLobby.supported = true;
    elseif ( kind == "LB" ) then
        incoming = { lobby = 0, leader = "", amLeader = false, playing = 0,
                     members = {}, invites = {}, requests = {}, lobbies = {}, online = {} };
    elseif ( not incoming ) then
        return;
    elseif ( kind == "LS" ) then
        incoming.lobby = tonumber(f[2]) or 0;
        incoming.leader = f[3] or "";
        incoming.amLeader = f[4] == "1";
        incoming.playing = tonumber(f[5]) or 0;
    elseif ( kind == "LM" ) then
        table.insert(incoming.members, { name = f[2] or "?", hero = f[3], class = tonumber(f[4]) or 0, state = tonumber(f[5]) or 0 });
    elseif ( kind == "LI" ) then
        table.insert(incoming.invites, { id = tonumber(f[2]) or 0, leader = f[3] or "?", count = f[4] or "?" });
    elseif ( kind == "LQ" ) then
        table.insert(incoming.requests, { name = f[2] or "?", hero = f[3], class = tonumber(f[4]) or 0 });
    elseif ( kind == "LL" ) then
        table.insert(incoming.lobbies, { id = tonumber(f[2]) or 0, leader = f[3] or "?", count = f[4] or "?", mark = tonumber(f[5]) or 0 });
    elseif ( kind == "LO" ) then
        table.insert(incoming.online, { name = f[2] or "?", hero = f[3], class = tonumber(f[4]) or 0,
                                        lobby = tonumber(f[5]) or 0, state = tonumber(f[6]) or 0, invited = f[7] == "1",
                                        friend = f[8] == "1" });
    elseif ( kind == "LN" ) then
        noticeText:SetText(f[2] or "");
        noticeFor = 8;
    elseif ( kind == "LE" ) then
        waiting = false;
        for k, v in pairs(incoming) do
            HdLobby[k] = v;
        end
        incoming = nil;
        Redraw();
    end
end);

-- ---- dotazovani -----------------------------------------------------------------------
-- Ramec je dite obrazovky vyberu postavy: bezi jen, kdyz je menu videt.

local sinceSend = POLL_SECONDS;
local sentHero;

local poll = CreateFrame("Frame", "HdLobbyPoll", root);
poll:SetScript("OnUpdate", function(self, elapsed)
    elapsed = elapsed or 0.02;
    if ( noticeFor > 0 ) then
        noticeFor = noticeFor - elapsed;
        if ( noticeFor <= 0 ) then noticeText:SetText(""); end
    end
    if ( panel:IsShown() and string.lower(search:GetText() or "") ~= shownNeedle ) then
        Redraw();
    end
    if ( not HdLobby.supported ) then
        return;
    end
    sinceSend = sinceSend + elapsed;
    if ( waiting ) then
        -- Odpoved nedosla (spojeni se mezitim zmenilo): zeptat se znovu az po delsi dobe.
        waitingFor = waitingFor + elapsed;
        if ( waitingFor < POLL_RETRY_SECONDS ) then return; end
        waiting = false;
    end
    if ( sinceSend < POLL_SECONDS ) then
        return;
    end
    sinceSend = 0;
    -- Vybrany hrdina se ukazuje ostatnim v lobby a v seznamu online.
    local index = CharacterSelect and CharacterSelect.selectedIndex or 0;
    local hero = index > 0 and index <= GetNumCharacters() and GetCharacterInfo(index) or nil;
    if ( hero and hero ~= sentHero ) then
        sentHero = hero;
        Send("H;"..hero);
    else
        Send("S");
    end
end);

function HdLobby_Toggle()
    if ( panel:IsShown() ) then
        panel:Hide();
        return;
    end
    if ( not HdLobby.supported ) then
        noticeText:SetText("Server lobby neumi (starsi verze).");
        noticeFor = 8;
    end
    Redraw();
    panel:Show();
end

-- Po navratu ze hry nebo novem prihlaseni: okno zavrene, hrdina se ohlasi znovu.
local HdLobby_OrigOnShow = CharacterSelect_OnShow;
function CharacterSelect_OnShow()
    HdLobby_OrigOnShow();
    panel:Hide();
    sentHero = nil;
    waiting = false;
    sinceSend = POLL_SECONDS;
end
