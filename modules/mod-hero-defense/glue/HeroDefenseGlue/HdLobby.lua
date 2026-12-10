-- Hero Defense: lobby v menu (changelog 45; protokol v src/hd_lobby.h). Od changelogu 64 neni lobby
-- okno, ale prostredni a pravy sloupec hlavniho menu (levy sloupec Hrdina je v HdSelect.lua):
--
--   uprostred "2 - Lobby": bez lobby dve velka tlacitka (Zalozit lobby, Hrat sam) a seznam lobby
--   na serveru (Pozadat o vstup); v lobby jeho clenove (ucet, hrdina, stav), zadosti o vstup
--   a dole Opustit lobby a hlavni tlacitko.
--   vpravo "Hraci online": prichozi pozvanky, hledani, hraci (pratele prvni) s tlacitkem Pozvat;
--   kliknutim se hrac vybere a tlacitko dole ho prida do pratel nebo z nich odebere.
--
-- Hlavni tlacitko: vedouci jim hru spousti (vstoupi do sveta). Clen ceka; kdyz menu uvidi, ze
-- vedouci presel z menu do hry, vstoupi za nim samo (server kazdeho clena posadi do instance
-- lobby). Kdo prijde pozdeji nebo se vrati ze hry, vstoupi tlacitkem Vstoupit do hry.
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
local ROWS = 13;            -- radku v prostrednim panelu
local PLAYER_ROWS = 17;     -- radku v seznamu hracu
local INVITES = 2;          -- pozvanek videt najednou
local root = CharacterSelectUI;
local PANEL_TOP, PANEL_H = HdSelect.PANEL_TOP, HdSelect.PANEL_H;
local SIDE_W = 300;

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

local Redraw;

-- ---- pravy panel: hraci online ----------------------------------------------------------

local players = HDG.Panel("HdPlayersPanel", root, SIDE_W, PANEL_H);
players:SetPoint("TOPRIGHT", root, "TOPRIGHT", -20, PANEL_TOP);
local _, playersTitle = HDG.Header(players, "Hraci online", 220);

-- Pozvanky do ciziho lobby: az dve policka nad seznamem (dalsi prijdou na radu po odpovedi).
local inviteBoxes = {};
for i = 1, INVITES do
    local b = HDG.Slot("HdLobbyInvite"..i, players, SIDE_W - 32, 78);
    b:SetPoint("TOP", players, "TOP", 0, -34 - (i - 1) * 84);
    HDG.SlotColors(b, true);
    b.text = HDG.Text(b, "GlueFontHighlightSmall", "TOPLEFT", b, "TOPLEFT", 10, -9);
    b.text:SetWidth(SIDE_W - 52);
    b.text:SetJustifyH("LEFT");
    b.yes = HDG.Button("HdLobbyInvite"..i.."Yes", b, "Prijmout", 120, 26);
    b.yes:SetPoint("BOTTOMLEFT", b, "BOTTOMLEFT", 8, 8);
    b.no = HDG.Button("HdLobbyInvite"..i.."No", b, "Odmitnout", 120, 26);
    b.no:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -8, 8);
    b:Hide();
    inviteBoxes[i] = b;
end

local search = CreateFrame("EditBox", "HdLobbySearch", players);
search:SetWidth(SIDE_W - 32);
search:SetHeight(28);
search:SetBackdrop(HDG.SLOT_BACKDROP);
HDG.SlotColors(search, false);
search:SetFontObject(GlueEditBoxFont);
search:SetTextInsets(10, 10, 0, 0);
search:SetMaxLetters(24);
search:SetAutoFocus(false);
search:SetScript("OnEscapePressed", function(self) self:SetText(""); self:ClearFocus(); end);
search:SetScript("OnEnterPressed", function(self) self:ClearFocus(); end);
local searchHint = HDG.Text(search, "GlueFontDisableSmall", "LEFT", search, "LEFT", 10, 0);
searchHint:SetText("Hledat hrace");

local selected;     -- ucet vybrany v seznamu hracu
local playerRows = {};
for i = 1, PLAYER_ROWS do
    local r = CreateFrame("Button", "HdPlayerRow"..i, players);
    r:SetWidth(SIDE_W - 32);
    r:SetHeight(28);
    r:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(r, false);
    r:SetScript("OnClick", function(self)
        if ( self.key ) then
            selected = selected ~= self.key and self.key or nil;
            Redraw();
        end
    end);
    r.a = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 8, 0);
    r.c = HDG.Text(r, "GlueFontHighlightSmall", "RIGHT", r, "RIGHT", -78, 0);
    r.button = HDG.Button("HdPlayerRow"..i.."B", r, "", 70, 22);
    r.button:SetPoint("RIGHT", r, "RIGHT", -3, 0);
    r:Hide();
    playerRows[i] = r;
end
local playersEmpty = HDG.Text(players, "GlueFontDisableSmall", "TOP", search, "BOTTOM", 0, -20);
playersEmpty:SetWidth(SIDE_W - 50);
local playersMore = HDG.Text(players, "GlueFontDisableSmall", "BOTTOM", players, "BOTTOM", 0, 54);
playersMore:SetWidth(SIDE_W - 32);
local friendButton = HDG.Button("HdLobbyFriend", players, "Pridat do pratel", SIDE_W - 32, 32);
friendButton:SetPoint("BOTTOM", players, "BOTTOM", 0, 14);

-- ---- prostredni panel: lobby --------------------------------------------------------------

local panel = HDG.Panel("HdLobbyPanel", root, 400, PANEL_H);
panel:ClearAllPoints();
panel:SetPoint("TOPLEFT", HdSelect.heroPanel, "TOPRIGHT", 16, 0);
panel:SetPoint("BOTTOMRIGHT", players, "BOTTOMLEFT", -16, 0);
local _, panelTitle = HDG.Header(panel, "2 - Lobby", 220);

local infoText = HDG.Text(panel, "GlueFontHighlightSmall", "TOPLEFT", panel, "TOPLEFT", 24, -34);
infoText:SetJustifyH("LEFT");

-- Bez lobby: dve velka tlacitka vedle sebe.
local createButton = HDG.Button("HdLobbyCreate", panel, "Zalozit lobby", nil, 56, true);
createButton:SetPoint("TOPLEFT", panel, "TOPLEFT", 20, -62);
createButton:SetPoint("TOPRIGHT", panel, "TOP", -6, -62);
local soloButton = HDG.Button("HdLobbySolo", panel, "Hrat sam", nil, 56, true);
soloButton:SetPoint("TOPLEFT", panel, "TOP", 6, -62);
soloButton:SetPoint("TOPRIGHT", panel, "TOPRIGHT", -20, -62);
local listTitle = HDG.Text(panel, "GlueFontNormal", "TOPLEFT", panel, "TOPLEFT", 24, -134);

-- V lobby: dole Opustit lobby a hlavni tlacitko.
local leaveButton = HDG.Button("HdLobbyLeave", panel, "Opustit lobby", 180, 56);
leaveButton:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", 20, 20);
local playButton = HDG.Button("HdLobbyPlay", panel, "Spustit hru", nil, 56, true);
playButton:SetPoint("BOTTOMLEFT", leaveButton, "BOTTOMRIGHT", 12, 0);
playButton:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -20, 20);

-- Radek seznamu pres sirku panelu: tri sloupce textu a az dve tlacitka vpravo. Tentyz radek
-- slouzi i jako mezititulek nebo poznamka (bez ramecku).
local rows = {};
for i = 1, ROWS do
    local r = CreateFrame("Frame", "HdLobbyRow"..i, panel);
    r:SetHeight(32);
    r:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(r, false);
    r.a = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 10, 0);
    r.b = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 220, 0);
    r.c = HDG.Text(r, "GlueFontHighlightSmall", "LEFT", r, "LEFT", 400, 0);
    r.buttons = {};
    for j = 1, 2 do
        local b = HDG.Button("HdLobbyRow"..i.."B"..j, r, "", 88, 24);
        b:SetPoint("RIGHT", r, "RIGHT", -4 - (j - 1) * 92, 0);
        b:Hide();
        r.buttons[j] = b;
    end
    r:Hide();
    rows[i] = r;
end
local moreText = HDG.Text(panel, "GlueFontDisableSmall", "TOPLEFT", panel, "TOPLEFT", 24, 0);
local emptyText = HDG.Text(panel, "GlueFontDisable", "TOP", panel, "TOP", 0, -210);
emptyText:SetWidth(420);
-- Vysvetleni dole (bez lobby) a hlaska serveru (nad spodnimi tlacitky).
local hintText = HDG.Text(panel, "GlueFontDisableSmall", "BOTTOMLEFT", panel, "BOTTOMLEFT", 24, 22);
hintText:SetJustifyH("LEFT");
hintText:SetText("Lobby je mistnost jedne hry: zalozis ho, pozves hrace ze seznamu vpravo a spustis hru. Hrat sam spusti hru hned, bez spoluhracu.");
local noticeText = HDG.Text(panel, "GlueFontNormalSmall", "BOTTOM", panel, "BOTTOM", 0, 88);
noticeText:SetWidth(520);

local function HeroText(e)
    local file = CLASS_BY_ID[e.class or 0];
    local cinfo = file and HDG.CLASS[file];
    if ( not e.hero or e.hero == "" ) then
        return "hrdina nevybran";
    end
    return e.hero..( cinfo and "  -  "..cinfo.name or "" );
end

local noticeFor = 0;
local function Notice(text)
    noticeText:SetText(text or "");
    noticeFor = 8;
end

local function EnterWorld()
    if ( HdSelect.HasHero() ) then
        CharacterSelect_EnterWorld();
    end
end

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

local function MyAccount(L)
    -- Server neposila, ktery clen jsem ja: jsem ten, kdo neni v seznamu online (ten je bez me).
    local others = {};
    for _, e in ipairs(L.online) do others[e.name] = true; end
    for _, e in ipairs(L.members) do
        if ( not others[e.name] and e.state ~= 0 ) then return e.name; end
    end
end

-- Polozky prostredniho panelu: { a, b, c, color (sloupce c), actions = { vpravo, vlevo od nej },
-- header = mezititulek, note = poznamka sedym pismem }.
local function MemberItems(L)
    local items = {};
    local me = MyAccount(L);
    for _, e in ipairs(L.members) do
        local state, color = StateText(e);
        local tag = "";
        if ( e.name == L.leader ) then tag = "  (vede)"; end
        if ( e.name == me ) then tag = tag.."  (ty)"; end
        table.insert(items, {
            a = e.name..tag, b = HeroText(e), c = state, color = color, gold = e.name == L.leader,
            actions = { L.amLeader and e.name ~= L.leader and { text = "Vyradit", command = "K;"..e.name } or nil },
        });
    end
    table.insert(items, { note = "Volne misto: pozvi hrace ze seznamu vpravo." });
    if ( L.amLeader and #L.requests > 0 ) then
        table.insert(items, { header = "Zadosti o vstup" });
        for _, e in ipairs(L.requests) do
            table.insert(items, {
                a = e.name, b = HeroText(e), c = "",
                actions = { { text = "Zamitnout", command = "X;"..e.name }, { text = "Prijmout", command = "Y;"..e.name } },
            });
        end
    end
    return items;
end

local function LobbyItems(L)
    local items = {};
    for _, e in ipairs(L.lobbies) do
        local action;
        local note = "";
        if ( e.mark == 2 ) then
            note = "mas pozvanku";
            action = { text = "Vstoupit", command = "A;"..e.id };
        elseif ( e.mark == 1 ) then
            note = "ceka na vedouciho";
            action = { text = "Zadano" };
        else
            action = { text = "Pozadat", command = "J;"..e.id };
        end
        table.insert(items, { a = "Lobby hrace "..e.leader, b = "Hracu: "..e.count, c = note, color = GOLD, actions = { action } });
    end
    return items;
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
                color = GOLD;
            elseif ( e.invited ) then
                action = { text = "Pozvan" };
            else
                action = { text = "Pozvat", command = "I;"..e.name };
            end
            table.insert(items, { a = e.name, c = state, color = color, action = action, key = e.name, friend = e.friend });
        end
    end
    return items;
end

-- Na co uz hrac odpovedel; drzi se, dokud to server ve stavu jeste posila.
local answered = {};
local knownAsks = {};

local function DrawInvites(L)
    local seen, fresh = {}, false;
    local shown = 0;
    for _, e in ipairs(L.invites) do
        local key = "I"..e.id;
        seen[key] = true;
        if ( not answered[key] and shown < INVITES ) then
            shown = shown + 1;
            local b = inviteBoxes[shown];
            local id = e.id;
            b.text:SetText(e.leader.." te zve do sveho lobby (hracu: "..e.count..")."..( L.lobby > 0 and " Prijetim opustis sve lobby." or "" ));
            b.yes:SetScript("OnClick", function() answered[key] = true; Send("A;"..id); Redraw(); end);
            b.no:SetScript("OnClick", function() answered[key] = true; Send("D;"..id); Redraw(); end);
            b:Show();
        end
    end
    for i = shown + 1, INVITES do
        inviteBoxes[i]:Hide();
    end
    for _, e in ipairs(L.requests) do
        seen["Q"..e.name] = true;
    end
    for key in pairs(seen) do
        if ( not knownAsks[key] ) then fresh = true; end
    end
    knownAsks = seen;
    for key in pairs(answered) do
        if ( not seen[key] ) then answered[key] = nil; end
    end
    -- Nova pozvanka nebo zadost o vstup se ohlasi zvukem.
    if ( fresh ) then PlaySound("gsTitleOptionOK"); end
    return shown;
end

local shownNeedle;
local watchedLobby, watchedLeaderState;

-- Stav vedouciho; clen, ktery v menu uvidi prechod vedouciho z menu do hry, vstoupi za nim.
local function FollowLeader(L)
    local state;
    for _, e in ipairs(L.members) do
        if ( e.name == L.leader ) then state = e.state; end
    end
    local follow = L.lobby > 0 and not L.amLeader and watchedLobby == L.lobby
                   and watchedLeaderState == 1 and state == 2 and HdSelect.HasHero();
    watchedLobby, watchedLeaderState = L.lobby, state;
    if ( follow ) then
        Notice(L.leader.." spustil hru, vstupujes za nim.");
        EnterWorld();
    end
    return state;
end

Redraw = function()
    local L = HdLobby;
    local hasHero = HdSelect.HasHero();
    local inLobby = L.lobby > 0;

    -- ---- prostredni panel
    -- Sirka panelu plyne z okna; texty pres celou sirku se podle ni zalamuji.
    local left, right = panel:GetLeft(), panel:GetRight();
    local width = left and right and right - left > 100 and right - left or 690;
    infoText:SetWidth(width - 48);
    hintText:SetWidth(width - 48);
    local items, top, limit, empty;
    if ( inLobby ) then
        panelTitle:SetText(( L.amLeader and "2 - Tvoje lobby" or "2 - Lobby hrace "..L.leader ).." ("..#L.members..")");
        createButton:Hide();
        soloButton:Hide();
        listTitle:Hide();
        hintText:Hide();
        leaveButton:Show();
        playButton:Show();
        items, top, limit = MemberItems(L), -62, ROWS;
        local leaderPlays = false;
        for _, e in ipairs(L.members) do
            if ( e.name == L.leader and e.state == 2 ) then leaderPlays = true; end
        end
        if ( not hasHero ) then
            infoText:SetText("Nemas hrdinu: zaloz ho vlevo tlacitkem Novy hrdina.");
            playButton:SetText("Nejdriv vytvor hrdinu");
            playButton:Disable();
        elseif ( L.playing > 0 ) then
            infoText:SetText("Hra tohoto lobby bezi (ve hre: "..L.playing.."). Muzes do ni vstoupit.");
            playButton:SetText("Vstoupit do hry");
            playButton:Enable();
        elseif ( L.amLeader ) then
            infoText:SetText("Vedes lobby. Hru spoustis ty; ostatni clenove do ni vstoupi hned za tebou.");
            playButton:SetText(#L.members > 1 and "Spustit hru (hracu: "..#L.members..")" or "Spustit hru");
            playButton:Enable();
        else
            infoText:SetText("Hru spousti "..L.leader..". Az ji spusti, vstoupis do ni sam. Hrdinu muzes do te doby menit vlevo.");
            playButton:SetText("Ceka se na vedouciho");
            playButton:Disable();
        end
    else
        panelTitle:SetText("2 - Lobby");
        leaveButton:Hide();
        playButton:Hide();
        createButton:Show();
        soloButton:Show();
        listTitle:Show();
        hintText:Show();
        listTitle:SetText("Lobby na serveru ("..#L.lobbies..")");
        items, top, limit = LobbyItems(L), -156, ROWS;
        empty = "Zadne lobby zatim neni. Zaloz vlastni.";
        if ( not L.supported ) then
            infoText:SetText("Server lobby neumi (starsi verze). Hrat sam spusti hru s vybranym hrdinou.");
            empty = "";
        elseif ( not hasHero ) then
            infoText:SetText("Nemas hrdinu: zaloz ho vlevo tlacitkem Novy hrdina.");
        else
            infoText:SetText("Nejsi v zadnem lobby. Zaloz vlastni, pozadej o vstup do ciziho, nebo hraj sam.");
        end
        if ( L.supported ) then createButton:Enable(); else createButton:Disable(); end
        if ( hasHero ) then soloButton:Enable(); else soloButton:Disable(); end
    end

    for i = 1, ROWS do
        local r, e = rows[i], i <= limit and items[i] or nil;
        if ( not e ) then
            r:Hide();
        else
            r:ClearAllPoints();
            r:SetPoint("TOPLEFT", panel, "TOPLEFT", 20, top - (i - 1) * 34);
            r:SetPoint("TOPRIGHT", panel, "TOPRIGHT", -20, top - (i - 1) * 34);
            if ( e.header or e.note ) then
                r:SetBackdropColor(0, 0, 0, 0);
                if ( e.note ) then
                    r:SetBackdropBorderColor(HDG.RING_OFF[1], HDG.RING_OFF[2], HDG.RING_OFF[3], 0.8);
                    r.a:SetTextColor(0.6, 0.58, 0.52);
                else
                    r:SetBackdropBorderColor(0, 0, 0, 0);
                    r.a:SetTextColor(GOLD[1], GOLD[2], GOLD[3]);
                end
                r.a:SetText(e.header or e.note);
                r.b:SetText("");
                r.c:SetText("");
                SetButton(r.buttons[1]);
                SetButton(r.buttons[2]);
            else
                HDG.SlotColors(r, false);
                r.a:SetText(e.a);
                if ( e.gold ) then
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
            end
            r:Show();
        end
    end
    moreText:ClearAllPoints();
    moreText:SetPoint("TOPLEFT", panel, "TOPLEFT", 24, top - limit * 34 - 2);
    moreText:SetText(#items > limit and "a dalsich "..( #items - limit ) or "");
    emptyText:SetText(( not inLobby and #items == 0 ) and empty or "");

    -- ---- pravy panel
    playersTitle:SetText("Hraci online ("..#L.online..")");
    local invites = DrawInvites(L);
    local listTop = -34 - invites * 84;
    search:ClearAllPoints();
    search:SetPoint("TOP", players, "TOP", 0, listTop);
    local needle = string.lower(search:GetText() or "");
    shownNeedle = needle;
    if ( needle == "" ) then searchHint:Show(); else searchHint:Hide(); end
    local list = OnlineItems(L, needle);
    local fit = math.min(PLAYER_ROWS, math.floor(( PANEL_H + listTop - 36 - 74 ) / 30));
    local picked;
    for _, e in ipairs(list) do
        if ( e.key == selected ) then picked = e; end
    end
    if ( not picked ) then selected = nil; end
    for i = 1, PLAYER_ROWS do
        local r, e = playerRows[i], i <= fit and list[i] or nil;
        r.key = e and e.key or nil;
        if ( not e ) then
            r:Hide();
        else
            r:ClearAllPoints();
            r:SetPoint("TOP", players, "TOP", 0, listTop - 36 - (i - 1) * 30);
            HDG.SlotColors(r, picked == e);
            r.a:SetText(e.a);
            if ( e.friend ) then
                r.a:SetTextColor(GOLD[1], GOLD[2], GOLD[3]);
            else
                r.a:SetTextColor(1, 1, 1);
            end
            r.c:SetText(e.c or "");
            r.c:SetTextColor(e.color[1], e.color[2], e.color[3]);
            SetButton(r.button, e.action);
            r:Show();
        end
    end
    if ( #list == 0 ) then
        playersEmpty:SetText(#L.online == 0 and "Nikdo dalsi neni online." or "Hledani nic nenaslo.");
    else
        playersEmpty:SetText("");
    end
    if ( #list > fit ) then
        playersMore:SetText("a dalsich "..( #list - fit )..", zpresni hledani");
    elseif ( #list > 0 and not picked ) then
        playersMore:SetText("Pratele jsou zlate. Kliknutim vyber hrace.");
    else
        playersMore:SetText("");
    end
    if ( picked and picked.friend ) then
        friendButton:SetText("Odebrat z pratel");
        friendButton:SetScript("OnClick", function() Send("U;"..picked.key); end);
        friendButton:Enable();
    else
        friendButton:SetText("Pridat do pratel");
        if ( picked ) then
            friendButton:SetScript("OnClick", function() Send("F;"..picked.key); end);
            friendButton:Enable();
        else
            friendButton:SetScript("OnClick", function() end);
            friendButton:Disable();
        end
    end
end

function HdLobby_Refresh()
    Redraw();
end

createButton:SetScript("OnClick", function() Send("N"); end);
soloButton:SetScript("OnClick", EnterWorld);
playButton:SetScript("OnClick", EnterWorld);
leaveButton:SetScript("OnClick", function() Send("L"); end);

-- ---- data ze serveru ------------------------------------------------------------------

local incoming;

local dataFrame = CreateFrame("Frame", "HdLobbyDataFrame");
dataFrame:RegisterEvent("HD_GLUE_DATA");
dataFrame:SetScript("OnEvent", function(self, event, line)
    local f = Split(line or "");
    local kind = f[1];
    if ( kind == "LV" ) then
        HdLobby.supported = true;
        Redraw();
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
        -- Vlastni lobby v seznamu neni: je cele v panelu nad nim.
        local id = tonumber(f[2]) or 0;
        table.insert(incoming.lobbies, { id = id, leader = f[3] or "?", count = f[4] or "?", mark = tonumber(f[5]) or 0 });
    elseif ( kind == "LO" ) then
        table.insert(incoming.online, { name = f[2] or "?", hero = f[3], class = tonumber(f[4]) or 0,
                                        lobby = tonumber(f[5]) or 0, state = tonumber(f[6]) or 0, invited = f[7] == "1",
                                        friend = f[8] == "1" });
    elseif ( kind == "LN" ) then
        Notice(f[2]);
    elseif ( kind == "LE" ) then
        waiting = false;
        for k, v in pairs(incoming) do
            HdLobby[k] = v;
        end
        incoming = nil;
        FollowLeader(HdLobby);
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
    if ( string.lower(search:GetText() or "") ~= shownNeedle ) then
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

-- Po navratu ze hry nebo novem prihlaseni: hrdina se ohlasi znovu; za vedoucim, ktery ve hre
-- zustal, se uz samo nevstupuje (hlida se jen prechod z menu do hry videny v tomto menu).
local HdLobby_OrigOnShow = CharacterSelect_OnShow;
function CharacterSelect_OnShow()
    HdLobby_OrigOnShow();
    sentHero = nil;
    waiting = false;
    sinceSend = POLL_SECONDS;
    watchedLobby, watchedLeaderState = nil, nil;
    Redraw();
end

Redraw();
