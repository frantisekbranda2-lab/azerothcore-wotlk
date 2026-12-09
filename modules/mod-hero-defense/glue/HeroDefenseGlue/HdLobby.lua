-- Hero Defense: lobby v menu (changelog 45, protokol v src/hd_lobby.h).
-- Lobby je skupina uctu s vlastni instanci hry. Okno Lobby (tlacitko v menu) ma tri sloupce:
-- moje lobby (clenove: ucet a hrdina, zadosti o vstup), hraci online (hledani, Pozvat) a lobby
-- na serveru (Pozadat o vstup). Pozvanka a zadost o vstup vyskoci jako dotaz i mimo okno.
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
local MEMBER_ROWS, REQUEST_ROWS, ONLINE_ROWS, LOBBY_ROWS = 7, 3, 9, 10;
local COL_W = 280;
local root = CharacterSelectUI;

local CLASS_BY_ID = { [1] = "WARRIOR", [3] = "HUNTER", [7] = "SHAMAN", [8] = "MAGE", [9] = "WARLOCK" };
local STATE_TEXT = { [0] = "odpojen", [1] = "v menu", [2] = "ve hre" };
local STATE_COLOR = { [0] = { 0.5, 0.5, 0.5 }, [1] = { 1, 1, 1 }, [2] = { 0.4, 1, 0.4 } };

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

local panel = HDG.Panel("HdLobbyPanel", root, 3 * COL_W + 60, 520);
panel:SetPoint("CENTER", root, "CENTER", 0, 0);
panel:SetFrameStrata("DIALOG");
panel:EnableMouse(true);
panel:Hide();
Opaque(panel);
HDG.Header(panel, "Lobby", 220);

local function ColumnX(col)
    return 20 + (col - 1) * (COL_W + 10);
end

local function ColumnTitle(col, text)
    local t = HDG.Text(panel, "GlueFontNormal", "TOPLEFT", panel, "TOPLEFT", ColumnX(col) + 4, -40);
    t:SetText(text);
    return t;
end

-- Radek seznamu: text vlevo (dva radky), az dve mala tlacitka vpravo.
local function Row(name, col, y, buttons)
    local r = HDG.Slot(name, panel, COL_W, 34);
    r:SetPoint("TOPLEFT", panel, "TOPLEFT", ColumnX(col), y);
    r.text = HDG.Text(r, "GlueFontHighlightSmall", "TOPLEFT", r, "TOPLEFT", 8, -5);
    r.sub = HDG.Text(r, "GlueFontDisableSmall", "BOTTOMLEFT", r, "BOTTOMLEFT", 8, 5);
    r.buttons = {};
    local right = -4;
    for i = 1, buttons or 0 do
        local b = HDG.Button(name.."B"..i, r, "", 76, 24);
        b:SetPoint("RIGHT", r, "RIGHT", right, 0);
        right = right - 80;
        r.buttons[i] = b;
    end
    r:Hide();
    return r;
end

local function SetButton(b, text, onClick)
    if ( text ) then
        b:SetText(text);
        b:SetScript("OnClick", onClick);
        b:Show();
    else
        b:Hide();
    end
end

local function HeroText(e)
    local file = CLASS_BY_ID[e.class or 0];
    local cinfo = file and HDG.CLASS[file];
    if ( not e.hero or e.hero == "" ) then
        return "hrdina nevybran";
    end
    return e.hero..( cinfo and "  -  "..cinfo.name or "" );
end

-- Sloupec 1: moje lobby.
local mineTitle = ColumnTitle(1, "Moje lobby");
local mineInfo = HDG.Text(panel, "GlueFontHighlightSmall", "TOPLEFT", panel, "TOPLEFT", ColumnX(1) + 4, -60);
mineInfo:SetWidth(COL_W - 8);
mineInfo:SetJustifyH("LEFT");
local memberRows = {};
for i = 1, MEMBER_ROWS do
    memberRows[i] = Row("HdLobbyMember"..i, 1, -84 - (i - 1) * 36, 1);
end
local memberMore = HDG.Text(panel, "GlueFontDisableSmall", "TOPLEFT", panel, "TOPLEFT", ColumnX(1) + 4, -84 - MEMBER_ROWS * 36);
local requestTitle = HDG.Text(panel, "GlueFontNormalSmall", "TOPLEFT", panel, "TOPLEFT", ColumnX(1) + 4, -354);
requestTitle:SetText("Zadosti o vstup");
local requestRows = {};
for i = 1, REQUEST_ROWS do
    requestRows[i] = Row("HdLobbyRequest"..i, 1, -370 - (i - 1) * 36, 2);
end
local mineButton = HDG.Button("HdLobbyMineButton", panel, "Zalozit lobby", 180, 34);
mineButton:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", ColumnX(1), 16);

-- Sloupec 2: hraci online.
local onlineTitle = ColumnTitle(2, "Hraci online");
local search = CreateFrame("EditBox", "HdLobbySearch", panel);
search:SetWidth(COL_W);
search:SetHeight(28);
search:SetPoint("TOPLEFT", panel, "TOPLEFT", ColumnX(2), -58);
search:SetBackdrop(HDG.SLOT_BACKDROP);
HDG.SlotColors(search, false);
search:SetFontObject(GlueEditBoxFont);
search:SetTextInsets(10, 10, 0, 0);
search:SetMaxLetters(24);
search:SetAutoFocus(false);
search:SetScript("OnEscapePressed", function(self) self:SetText(""); self:ClearFocus(); end);
search:SetScript("OnEnterPressed", function(self) self:ClearFocus(); end);
local searchHint = HDG.Text(search, "GlueFontDisableSmall", "LEFT", search, "LEFT", 10, 0);
searchHint:SetText("Hledat ucet nebo hrdinu");
local onlineRows = {};
for i = 1, ONLINE_ROWS do
    onlineRows[i] = Row("HdLobbyOnline"..i, 2, -92 - (i - 1) * 36, 1);
end
local onlineMore = HDG.Text(panel, "GlueFontDisableSmall", "TOPLEFT", panel, "TOPLEFT", ColumnX(2) + 4, -92 - ONLINE_ROWS * 36 - 2);

-- Sloupec 3: lobby na serveru.
local lobbiesTitle = ColumnTitle(3, "Lobby na serveru");
local lobbyRows = {};
for i = 1, LOBBY_ROWS do
    lobbyRows[i] = Row("HdLobbyList"..i, 3, -60 - (i - 1) * 36, 1);
end
local lobbiesMore = HDG.Text(panel, "GlueFontDisableSmall", "TOPLEFT", panel, "TOPLEFT", ColumnX(3) + 4, -60 - LOBBY_ROWS * 36 - 2);

local noticeText = HDG.Text(panel, "GlueFontNormalSmall", "BOTTOM", panel, "BOTTOM", 0, 26);
noticeText:SetWidth(COL_W + 60);
local closeButton = HDG.Button("HdLobbyClose", panel, "Zavrit", 150, 34);
closeButton:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -20, 16);
closeButton:SetScript("OnClick", function() panel:Hide(); end);

-- ---- dotaz (pozvanka, zadost o vstup) ---------------------------------------------------

local ask = HDG.Panel("HdLobbyAsk", root, 440, 190);
ask:SetPoint("CENTER", root, "CENTER", 0, 60);
ask:SetFrameStrata("FULLSCREEN_DIALOG");
ask:EnableMouse(true);
ask:Hide();
Opaque(ask);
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

local function Matches(e, needle)
    if ( needle == "" ) then return true; end
    return string.find(string.lower(e.name), needle, 1, true) or string.find(string.lower(e.hero or ""), needle, 1, true);
end

local shownNeedle;

local function Redraw()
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

    -- Moje lobby.
    if ( L.lobby > 0 ) then
        mineInfo:SetText("Vede "..L.leader..". Do hry vstoupi kazdy clen tlacitkem Hrat"..( L.playing > 0 and "; ve hre uz je "..L.playing.."." or "." ));
        mineButton:SetText("Odejit z lobby");
        mineButton:SetScript("OnClick", function() Send("L"); end);
    else
        mineInfo:SetText("Nejsi v zadnem lobby. Zaloz ho, pozvi hrace, nebo pozadej o vstup do ciziho.");
        mineButton:SetText("Zalozit lobby");
        mineButton:SetScript("OnClick", function() Send("N"); end);
    end
    for i = 1, MEMBER_ROWS do
        local r, e = memberRows[i], L.members[i];
        if ( e ) then
            r.text:SetText(e.name..( e.name == L.leader and "  (vede)" or "" ));
            local c = STATE_COLOR[e.state] or STATE_COLOR[1];
            r.sub:SetText(HeroText(e).."  -  "..( STATE_TEXT[e.state] or "" ));
            r.sub:SetTextColor(c[1], c[2], c[3]);
            if ( L.amLeader and e.name ~= L.leader ) then
                SetButton(r.buttons[1], "Vyradit", function() Send("K;"..e.name); end);
            else
                SetButton(r.buttons[1]);
            end
            r:Show();
        else
            r:Hide();
        end
    end
    memberMore:SetText(#L.members > MEMBER_ROWS and "a dalsich "..( #L.members - MEMBER_ROWS ) or "");
    if ( L.amLeader and #L.requests > 0 ) then requestTitle:Show(); else requestTitle:Hide(); end
    for i = 1, REQUEST_ROWS do
        local r, e = requestRows[i], L.amLeader and L.requests[i];
        if ( e ) then
            r.text:SetText(e.name);
            r.sub:SetText(HeroText(e));
            SetButton(r.buttons[1], "Zamitnout", function() Send("X;"..e.name); end);
            SetButton(r.buttons[2], "Prijmout", function() Send("Y;"..e.name); end);
            r:Show();
        else
            r:Hide();
        end
    end

    -- Hraci online, s hledanim.
    local needle = string.lower(search:GetText() or "");
    shownNeedle = needle;
    if ( needle == "" ) then searchHint:Show(); else searchHint:Hide(); end
    local shown, found = 0, 0;
    for _, e in ipairs(L.online) do
        if ( Matches(e, needle) ) then
            found = found + 1;
            if ( shown < ONLINE_ROWS ) then
                shown = shown + 1;
                local r = onlineRows[shown];
                r.text:SetText(e.name);
                local c = STATE_COLOR[e.state] or STATE_COLOR[1];
                r.sub:SetText(HeroText(e).."  -  "..( STATE_TEXT[e.state] or "" ));
                r.sub:SetTextColor(c[1], c[2], c[3]);
                if ( L.lobby > 0 and e.lobby == L.lobby ) then
                    SetButton(r.buttons[1]);
                elseif ( e.invited ) then
                    SetButton(r.buttons[1], "Pozvan", function() end);
                    r.buttons[1]:Disable();
                else
                    r.buttons[1]:Enable();
                    SetButton(r.buttons[1], "Pozvat", function() Send("I;"..e.name); end);
                end
                r:Show();
            end
        end
    end
    for i = shown + 1, ONLINE_ROWS do
        onlineRows[i]:Hide();
    end
    onlineTitle:SetText("Hraci online ("..#L.online..")");
    if ( found > shown ) then
        onlineMore:SetText("a dalsich "..( found - shown )..", zpresni hledani");
    elseif ( found == 0 ) then
        onlineMore:SetText(#L.online == 0 and "Nikdo dalsi neni online." or "Hledani nic nenaslo.");
    else
        onlineMore:SetText("");
    end

    -- Lobby na serveru.
    local n = 0;
    for _, e in ipairs(L.lobbies) do
        if ( n < LOBBY_ROWS ) then
            n = n + 1;
            local r = lobbyRows[n];
            r.text:SetText("Lobby hrace "..e.leader);
            r.sub:SetText("Hracu: "..e.count..( e.id == L.lobby and "  -  moje" or "" ));
            r.sub:SetTextColor(1, 1, 1);
            r.buttons[1]:Enable();
            if ( e.id == L.lobby ) then
                SetButton(r.buttons[1]);
            elseif ( e.mark == 2 ) then
                SetButton(r.buttons[1], "Vstoupit", function() Send("A;"..e.id); end);
            elseif ( e.mark == 1 ) then
                SetButton(r.buttons[1], "Zadano", function() end);
                r.buttons[1]:Disable();
            else
                SetButton(r.buttons[1], "Pozadat", function() Send("J;"..e.id); end);
            end
            r:Show();
        end
    end
    for i = n + 1, LOBBY_ROWS do
        lobbyRows[i]:Hide();
    end
    lobbiesTitle:SetText("Lobby na serveru ("..#L.lobbies..")");
    if ( #L.lobbies > LOBBY_ROWS ) then
        lobbiesMore:SetText("a dalsich "..( #L.lobbies - LOBBY_ROWS ));
    else
        lobbiesMore:SetText(#L.lobbies == 0 and "Zadne lobby zatim neni." or "");
    end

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
                                        lobby = tonumber(f[5]) or 0, state = tonumber(f[6]) or 0, invited = f[7] == "1" });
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
