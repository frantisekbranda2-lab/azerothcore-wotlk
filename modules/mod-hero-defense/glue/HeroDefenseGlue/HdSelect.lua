-- Hero Defense: hlavni menu a vyber hrdiny (obrazovka vyberu postavy, po prihlaseni).
-- Uprostred zustava 3D model vybraneho hrdiny. Vlevo bud menu (Lobby, Hrdinove,
-- Permanentni talenty, Zebricek, Nastaveni, Odhlasit), nebo seznam hrdinu. Vpravo vybrany
-- hrdina a statistiky. Statistiky a permanentni talenty zatim neposila server, ukazuji "-".

HdSelect = { mode = "menu" };

local MAX_HEROES = 10;
local root = CharacterSelectUI;

-- Class podle zobrazeneho nazvu. Klient 3.3.5a vraci puvodni nazvy (Warrior...), klient 1.12 vracel
-- nase (Melee, Ranged, Spell, DoT, Shaman); ukazuji se nase.
local CLASS_BY_NAME = { Warrior = "WARRIOR", Hunter = "HUNTER", Mage = "MAGE", Warlock = "WARLOCK", Shaman = "SHAMAN" };
for file, info in pairs(HDG.CLASS) do
    CLASS_BY_NAME[info.name] = file;
end

-- ---- pozadi ---------------------------------------------------------------------------
-- Obrazek (core/tools/ui/menu.png, dlazdice Menu<radek><sloupec> z gen_login.js ... Menu) pres cele
-- okno bez deformace (presah se orizne), lehce ztmaveny kvuli citelnosti panelu. Lezi POD 3D
-- panelem vyberu postavy (CharacterSelect, ModelFFX): ramec na GlueParent ve vrstve BACKGROUND,
-- videt jen spolu s CharacterSelect. CVar hdMenuBackdrop 1 rekne klientovi, at na vyberu postavy
-- schova krajinu sceny (portrait/glue_booth.rs hd_bare_select_scene) a necha jen hrdinu, ktery tak
-- stoji pred obrazkem. Bez dlazdic (addon neni zkopirovany) zustane puvodni scena.

local BG_W, BG_H, TILE = 1536, 864, 512;
local BG_DIR = "Interface\\AddOns\\HeroDefense\\Login\\Menu";

local bg = CreateFrame("Frame", "HdMenuBackground", GlueParent);
bg:SetAllPoints(GlueParent);
bg:SetFrameStrata("BACKGROUND");
bg:SetFrameLevel(0);
bg:Hide();
local bgTiles = {};
local bgPainted = true;
for r = 1, 2 do
    for c = 1, 3 do
        local t = bg:CreateTexture(nil, "BACKGROUND");
        if ( not t:SetTexture(BG_DIR..r..c) ) then bgPainted = false; end
        table.insert(bgTiles, { t = t, r = r, c = c });
    end
end
local bgShade = bg:CreateTexture(nil, "BORDER");
bgShade:SetTexture(HDG.WHITE);
bgShade:SetVertexColor(0, 0, 0, 0.5);   -- ztmaveni: obrazek je pestry, hrdina a panely musi vyniknout
bgShade:SetAllPoints(bg);
if ( HeroDefense_SetCVar ) then
    HeroDefense_SetCVar("hdMenuBackdrop", bgPainted and "1" or "0");
end
-- Obrazek jen s vyberem a tvorbou postavy (ramec je mimo ne, na GlueParent).
local bgWatch = CreateFrame("Frame", "HdMenuBackgroundWatch", GlueParent);
bgWatch:SetScript("OnUpdate", function()
    if ( bgPainted and ( ( CharacterSelect and CharacterSelect:IsVisible() ) or
                         ( CharacterCreate and CharacterCreate:IsVisible() ) ) ) then
        if ( not bg:IsShown() ) then bg:Show(); end
    elseif ( bg:IsShown() ) then
        bg:Hide();
    end
end);

local bgW, bgH, bgBar;
local function LayoutBackground()
    -- Pres cele okno, i pres pruhy vedle GlueParent (okno sirsi nez 16:9, HdCommon.lua).
    local bar = HDG.SideBar();
    if ( bar ~= bgBar ) then
        bgBar = bar;
        bg:ClearAllPoints();
        bg:SetPoint("TOPLEFT", GlueParent, "TOPLEFT", -bar, 0);
        bg:SetPoint("BOTTOMRIGHT", GlueParent, "BOTTOMRIGHT", bar, 0);
    end
    local l, r, t, b = bg:GetLeft(), bg:GetRight(), bg:GetTop(), bg:GetBottom();
    if ( not l ) then return; end
    local W, H = r - l, t - b;
    if ( W == bgW and H == bgH ) then return; end
    bgW, bgH = W, H;
    local scale = math.max(W / BG_W, H / BG_H);
    local ox, oy = (W - BG_W * scale) / 2, (H - BG_H * scale) / 2;
    for _, e in pairs(bgTiles) do
        e.t:ClearAllPoints();
        e.t:SetPoint("TOPLEFT", bg, "TOPLEFT", ox + (e.c - 1) * TILE * scale, -(oy + (e.r - 1) * TILE * scale));
        e.t:SetWidth(TILE * scale);
        e.t:SetHeight(TILE * scale);
    end
end
bg:SetScript("OnUpdate", LayoutBackground);
bg:SetScript("OnShow", function() bgW = nil; bgBar = nil; LayoutBackground(); end);

local heading = HDG.Title(root, 40, "TOP", root, "TOP", 0, -30);
heading:SetText("Argent Stand");

-- ---- menu vlevo -----------------------------------------------------------------------

local menu = HDG.Panel("HdMainMenu", root, 280, 560);
menu:SetPoint("TOPLEFT", root, "TOPLEFT", 20, -80);
HDG.Header(menu, "Menu", 220);

local function MenuButton(name, text, y, big)
    local b = HDG.Button(name, menu, text, 220, big and 52 or 40, big);
    b:SetPoint("TOP", menu, "TOP", 0, y);
    return b;
end

-- Hrat je jen jednou, velke tlacitko u vybraneho hrdiny vpravo.
-- Lobby (HdLobby.lua, changelog 45): spoluhraci pro spolecnou hru; tlacitka pod nim o 46 niz.
local lobbyButton = MenuButton("HdMenuLobby", "Lobby", -40);
local heroesButton = MenuButton("HdMenuHeroes", "Hrdinove", -86);
-- LAN hra (zakomentovano, changelog 42; tlacitka pod ni se posunula o 46 nahoru). Na prihlasovaci
-- obrazovce zustava (HdLogin.lua): prihlaseny hrac uz na serveru je, adresu menit nepotrebuje.
-- local lanButton = MenuButton("HdMenuLan", "LAN hra", -86);
-- Permanentni talenty server zatim neumi: tlacitko je sede a rika to rovnou (drive otevrelo okno,
-- ktere jen oznamilo, ze nic neni).
local talentsButton = MenuButton("HdMenuTalents", "Talenty (pripravujeme)", -132);
talentsButton:Disable();
-- Dokud talenty nejsou, tlacitko v menu neni videt vubec (changelog 63); tlacitka pod nim o 46 vys.
talentsButton:Hide();
local boardButton = MenuButton("HdMenuBoard", "Zebricek", -132);
local optionsButton = MenuButton("HdMenuOptions", "Nastaveni", -178);
-- Encyklopedie (HdWiki.lua, changelog 50) az pod ostatnimi, at se tlacitka nad ni neposouvaji.
local wikiButton = MenuButton("HdMenuWiki", "Encyklopedie", -224);
-- Feedback z beta testovani (HdFeedback.lua, changelog 58), take az pod ostatnimi.
local feedbackButton = MenuButton("HdMenuFeedback", "Feedback", -270);
local quitButton = HDG.Button("HdMenuQuit", menu, "Odhlasit", 220, 40);
quitButton:SetPoint("BOTTOM", menu, "BOTTOM", 0, 22);
HDG.Divider(menu, 240, "BOTTOM", quitButton, "TOP", 0, 2);

-- ---- seznam hrdinu (misto menu) -------------------------------------------------------

local heroes = HDG.Panel("HdHeroList", root, 280, 560);
heroes:SetPoint("TOPLEFT", root, "TOPLEFT", 20, -80);
heroes:Hide();
HDG.Header(heroes, "Hrdinove", 220);

local slots = {};
for i = 1, MAX_HEROES do
    local s = CreateFrame("Button", "HdHeroSlot"..i, heroes);
    s:SetWidth(240);
    s:SetHeight(40);
    s:SetPoint("TOP", heroes, "TOP", 0, -34 - (i - 1) * 42);
    s:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(s, false);
    s:SetID(i);
    s.icon = s:CreateTexture(nil, "ARTWORK");
    s.icon:SetTexture(HDG.CLASS_ICONS);
    s.icon:SetWidth(28);
    s.icon:SetHeight(28);
    s.icon:SetPoint("LEFT", s, "LEFT", 7, 0);
    s.name = HDG.Text(s, "GlueFontNormal", "TOPLEFT", s.icon, "TOPRIGHT", 8, 0);
    s.info = HDG.Text(s, "GlueFontHighlightSmall", "BOTTOMLEFT", s.icon, "BOTTOMRIGHT", 8, 0);
    s:SetScript("OnClick", function(self) HdSelect_Pick(self:GetID()); end);
    s:SetScript("OnDoubleClick", function(self) HdSelect_Pick(self:GetID()); CharacterSelect_EnterWorld(); end);
    slots[i] = s;
end

local newHero = HDG.Button("HdHeroNew", heroes, "Novy hrdina", 220, 40);
newHero:SetPoint("BOTTOM", heroes, "BOTTOM", 0, 66);
-- Smazat je tady u seznamu, male a vedle Zpet: drive stalo hned pod velkym Hrat.
local delete = HDG.Button("HdHeroDelete", heroes, "Smazat", 106, 40);
delete:SetPoint("BOTTOMLEFT", heroes, "BOTTOMLEFT", 30, 22);
local backButton = HDG.Button("HdHeroBack", heroes, "Zpet", 106, 40);
backButton:SetPoint("BOTTOMRIGHT", heroes, "BOTTOMRIGHT", -30, 22);

-- ---- vybrany hrdina vpravo ------------------------------------------------------------

local info = HDG.Panel("HdHeroInfo", root, 320, 560);
info:SetPoint("TOPRIGHT", root, "TOPRIGHT", -20, -80);
HDG.Header(info, "Vybrany hrdina", 240);

local heroIcon = info:CreateTexture(nil, "ARTWORK");
heroIcon:SetTexture(HDG.CLASS_ICONS);
heroIcon:SetWidth(44);
heroIcon:SetHeight(44);
heroIcon:SetPoint("TOPLEFT", info, "TOPLEFT", 26, -40);
local heroName = HDG.Title(info, 26, "TOPLEFT", heroIcon, "TOPRIGHT", 10, 2);
local heroClass = HDG.Text(info, "GlueFontHighlight", "BOTTOMLEFT", heroIcon, "BOTTOMRIGHT", 10, 0);

HDG.Divider(info, 270, "TOP", info, "TOP", 0, -94);

local STATS = { "Odehrane hry", "Vyhry", "Zabiti bossu", "Nejvyssi vlna", "Zabiti celkem", "Level" };
local statValues = {};
for i = 1, table.getn(STATS) do
    local cell = HDG.Slot(nil, info, 132, 50);
    local col = math.fmod(i - 1, 2);
    local row = floor((i - 1) / 2);
    cell:SetPoint("TOPLEFT", info, "TOPLEFT", 22 + col * 140, -130 - row * 56);
    local label = HDG.Text(cell, "GlueFontNormalSmall", "TOPLEFT", cell, "TOPLEFT", 10, -8);
    label:SetText(STATS[i]);
    statValues[i] = HDG.Text(cell, "GlueFontHighlight", "BOTTOMLEFT", cell, "BOTTOMLEFT", 10, 8);
    statValues[i]:SetText("-");
end
-- Co udela Hrat (HdLobby.lua sem pise stav lobby): citelne a hned nad tlacitkem.
local statNote = HDG.Text(info, "GlueFontHighlightSmall", "BOTTOM", info, "BOTTOM", 0, 124);
statNote:SetWidth(270);
statNote:SetText("Hrat spusti hru s vybranym hrdinou.");
HdSelect.statNote = statNote;   -- se serverem, ktery umi lobby, tu HdLobby.lua ukazuje stav lobby

local enter = HDG.Button("HdHeroEnter", info, "Hrat", 250, 58, true);
enter:SetPoint("BOTTOM", info, "BOTTOM", 0, 30);
HDG.Divider(info, 270, "BOTTOM", enter, "TOP", 0, 4);

-- ---- panel "pripravujeme" (talenty, zebricek, nastaveni) ------------------------------

local soon = HDG.Panel("HdSoonPanel", root, 440, 230);
soon:SetPoint("CENTER", root, "CENTER", 0, 0);
soon:SetFrameStrata("DIALOG");
soon:Hide();
HDG.Dim(soon, function() soon:Hide(); end);
local _, soonTitle = HDG.Header(soon, "", 280);
local soonText = HDG.Text(soon, "GlueFontHighlight", "TOP", soon, "TOP", 0, -56);
soonText:SetWidth(380);
local soonClose = HDG.Button("HdSoonClose", soon, "Zavrit", 150, 38);
soonClose:SetPoint("BOTTOM", soon, "BOTTOM", 0, 22);
soonClose:SetScript("OnClick", function() soon:Hide(); end);

local function ShowSoon(title, text)
    soonTitle:SetText(title);
    soonText:SetText(text);
    soon:Show();
end

-- ---- zebricek -------------------------------------------------------------------------

local BOARD_ROWS = 10;
local board = HDG.Panel("HdBoardPanel", root, 560, 470);
board:SetPoint("CENTER", root, "CENTER", 0, 10);
board:SetFrameStrata("DIALOG");
board:Hide();
HDG.Dim(board, function() board:Hide(); end);
HDG.Header(board, "Zebricek", 260);

-- Sloupce: poradi, hrdina, class, her, vyher, nejvyssi vlna.
local BOARD_COLS = { { "#", 30 }, { "Hrdina", 150 }, { "Trida", 90 }, { "Her", 60 }, { "Vyher", 70 }, { "Nejvyssi vlna", 100 } };
local x = 30;
for i = 1, table.getn(BOARD_COLS) do
    local h = HDG.Text(board, "GlueFontNormalSmall", "TOPLEFT", board, "TOPLEFT", x, -40);
    h:SetText(BOARD_COLS[i][1]);
    x = x + BOARD_COLS[i][2];
end
HDG.Divider(board, 500, "TOP", board, "TOP", 0, -52);

local boardRows = {};
for r = 1, BOARD_ROWS do
    local row = {};
    -- Podklad radku: sviti u hrdinu tohoto uctu.
    row.mine = board:CreateTexture(nil, "ARTWORK");
    row.mine:SetTexture(HDG.WHITE);
    row.mine:SetVertexColor(1, 0.82, 0, 0.16);
    row.mine:SetPoint("TOPLEFT", board, "TOPLEFT", 22, -79 - (r - 1) * 28);
    row.mine:SetWidth(516);
    row.mine:SetHeight(24);
    row.mine:Hide();
    local cx = 30;
    for i = 1, table.getn(BOARD_COLS) do
        row[i] = HDG.Text(board, "GlueFontHighlightSmall", "TOPLEFT", board, "TOPLEFT", cx, -84 - (r - 1) * 28);
        cx = cx + BOARD_COLS[i][2];
    end
    boardRows[r] = row;
end
local boardEmpty = HDG.Text(board, "GlueFontDisable", "TOP", board, "TOP", 0, -120);
boardEmpty:SetText("Zatim se nehrala zadna hra.");
local boardClose = HDG.Button("HdBoardClose", board, "Zavrit", 150, 38);
boardClose:SetPoint("BOTTOM", board, "BOTTOM", 0, 20);
boardClose:SetScript("OnClick", function() board:Hide(); end);

-- Class podle id (zebricek posila id): nasich 5 class.
local CLASS_BY_ID = { [1] = "WARRIOR", [3] = "HUNTER", [7] = "SHAMAN", [8] = "MAGE", [9] = "WARLOCK" };

local function UpdateBoard()
    local list = HdSelect.board or {};
    local n = table.getn(list);
    local mine = {};
    for i = 1, GetNumCharacters() do
        mine[GetCharacterInfo(i) or ""] = true;
    end
    for r = 1, BOARD_ROWS do
        local row = boardRows[r];
        local e = list[r];
        if ( e and mine[e.name] ) then row.mine:Show(); else row.mine:Hide(); end
        for i = 1, table.getn(BOARD_COLS) do
            row[i]:SetText("");
        end
        if ( e ) then
            local file = CLASS_BY_ID[e.class];
            local cinfo = file and HDG.CLASS[file];
            row[1]:SetText(e.rank);
            row[2]:SetText(e.name);
            row[3]:SetText(cinfo and cinfo.name or "?");
            if ( cinfo ) then
                row[2]:SetTextColor(cinfo.r, cinfo.g, cinfo.b);
                row[3]:SetTextColor(cinfo.r, cinfo.g, cinfo.b);
            end
            row[4]:SetText(e.games);
            row[5]:SetText(e.wins);
            row[6]:SetText(e.wave);
        end
    end
    if ( n == 0 ) then boardEmpty:Show(); else boardEmpty:Hide(); end
end

-- ---- data ze serveru (statistiky hrdinu, zebricek) ------------------------------------
-- Server je posle hned za seznamem postav (hd_hooks.cpp, HdCharEnum), klient jako udalost
-- HD_GLUE_DATA. Radky: B zacatek, H;jmeno;... hrdina, R;poradi;... zebricek, E konec.

HdSelect.stats = {};
HdSelect.board = {};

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

local dataFrame = CreateFrame("Frame", "HdGlueDataFrame");
dataFrame:RegisterEvent("HD_GLUE_DATA");
dataFrame:SetScript("OnEvent", function(self, event, line)
    local f = Split(line or "");
    if ( f[1] == "B" ) then
        HdSelect.stats = {};
        HdSelect.board = {};
    elseif ( f[1] == "H" and f[2] ) then
        HdSelect.stats[f[2]] = {
            games = f[3], wins = f[4], bosses = f[5], wave = f[6], kills = f[7],
        };
    elseif ( f[1] == "R" ) then
        table.insert(HdSelect.board, {
            rank = f[2], name = f[3] or "?", class = tonumber(f[4]) or 0,
            games = f[5], wins = f[6], wave = f[7],
        });
    elseif ( f[1] == "E" ) then
        HdSelect_Update();
        UpdateBoard();
    end
end);

-- ---- logika ---------------------------------------------------------------------------

function HdSelect_SetMode(mode)
    HdSelect.mode = mode;
    if ( mode == "heroes" ) then
        menu:Hide();
        heroes:Show();
    else
        heroes:Hide();
        menu:Show();
    end
end

function HdSelect_Pick(index)
    if ( index > GetNumCharacters() ) then
        return;
    end
    CharacterSelect.selectedIndex = index;
    CharacterSelect_SelectCharacter(index);
    HdSelect_Update();
end

local function ClassOf(className)
    local file = CLASS_BY_NAME[className or ""];
    return file, file and HDG.CLASS[file];
end

function HdSelect_Update()
    local count = GetNumCharacters();
    local selected = CharacterSelect.selectedIndex or 0;
    for i = 1, MAX_HEROES do
        local s = slots[i];
        if ( i <= count ) then
            local name, race, class, level = GetCharacterInfo(i);
            local file, cinfo = ClassOf(class);
            local c = HDG.CLASS_TCOORDS[file or "WARRIOR"];
            s.icon:SetTexCoord(c[1], c[2], c[3], c[4]);
            s.name:SetText(name);
            s.info:SetText((cinfo and cinfo.name or class or "").."  -  level "..(level or 1));
            if ( cinfo ) then s.info:SetTextColor(cinfo.r, cinfo.g, cinfo.b); else s.info:SetTextColor(1, 1, 1); end
            if ( i == selected ) then
                HDG.SlotColors(s, true);
            else
                HDG.SlotColors(s, false);
            end
            s:Show();
        else
            s:Hide();
        end
    end
    if ( count < MAX_HEROES ) then newHero:Enable(); else newHero:Disable(); end

    if ( count > 0 and selected > 0 ) then
        local name, race, class, level = GetCharacterInfo(selected);
        local file, cinfo = ClassOf(class);
        local c = HDG.CLASS_TCOORDS[file or "WARRIOR"];
        heroIcon:SetTexCoord(c[1], c[2], c[3], c[4]);
        heroIcon:Show();
        heroName:SetText(name);
        heroClass:SetText(cinfo and cinfo.name or class);
        if ( cinfo ) then heroClass:SetTextColor(cinfo.r, cinfo.g, cinfo.b); else heroClass:SetTextColor(1, 1, 1); end
        enter:Enable();
        delete:Enable();
        -- Statistiky ze serveru; hrdina bez odehrane hry ma nuly.
        local s = HdSelect.stats[name] or {};
        local values = { s.games or 0, s.wins or 0, s.bosses or 0, s.wave or 0, s.kills or 0, level or 1 };
        for i = 1, table.getn(values) do
            statValues[i]:SetText(values[i]);
        end
    else
        heroIcon:Hide();
        heroName:SetText("Zadny hrdina");
        heroClass:SetText("Zaloz noveho v Hrdinove.");
        heroClass:SetTextColor(1, 1, 1);
        enter:Disable();
        delete:Disable();
        for i = 1, table.getn(statValues) do
            statValues[i]:SetText("-");
        end
    end
end

enter:SetScript("OnClick", function() CharacterSelect_EnterWorld(); end);
delete:SetScript("OnClick", function() CharacterSelect_Delete(); end);
wikiButton:SetScript("OnClick", function()
    soon:Hide();
    board:Hide();
    if ( HdWiki_Toggle ) then HdWiki_Toggle(); end
end);
feedbackButton:SetScript("OnClick", function()
    soon:Hide();
    board:Hide();
    if ( HdFeedback_Toggle ) then HdFeedback_Toggle(); end
end);
lobbyButton:SetScript("OnClick", function()
    soon:Hide();
    board:Hide();
    if ( HdLobby_Toggle ) then HdLobby_Toggle(); end
end);
heroesButton:SetScript("OnClick", function() HdSelect_SetMode("heroes"); end);
backButton:SetScript("OnClick", function() HdSelect_SetMode("menu"); end);
newHero:SetScript("OnClick", function()
    PlaySound("gsCharacterSelectionCreateNew");
    SetGlueScreen("charcreate");
end);
-- LAN hra (zakomentovano, changelog 42):
-- lanButton:SetScript("OnClick", function()
--     -- LAN: odhlasit a na prihlaseni otevrit panel LAN hry (HdLogin.lua).
--     HDG.openLan = 1;
--     CharacterSelect_Exit();
-- end);
talentsButton:SetScript("OnClick", function()
    ShowSoon("Permanentni talenty", "Body ziskas za zabiti bosse a dokoncenou hru. Strom talentu a jejich sprava prijdou s daty ze serveru.");
end);
boardButton:SetScript("OnClick", function()
    soon:Hide();
    UpdateBoard();
    board:Show();
end);
optionsButton:SetScript("OnClick", function()
    -- Standardni nastaveni hry (obraz, zvuk), stejne okno jako Nastaveni na prihlasovaci obrazovce.
    soon:Hide();
    PlaySound("gsTitleOptions");
    if ( OptionsSelectFrame ) then
        OptionsSelectFrame:Show();
    else
        ShowSoon("Nastaveni", "Nastaveni se v menu nepodarilo otevrit. Grafika a zvuk jdou nastavit ve hre (Esc).");
    end
end);
-- Odhlasit. Klient v prohlizeci (prihlasil se sam uctem ze stranky, CVar hdAutoLogin): QuitGame,
-- ktery tam odhlasi stranku a vrati hrace na jeji prihlaseni (klient hero_defense.rs,
-- web/index.html). Klient na Windows: odpojit od serveru a zpet na prihlasovaci obrazovku, kde je
-- i Konec.
quitButton:SetScript("OnClick", function()
    if ( HeroDefense_GetCVar and HeroDefense_GetCVar("hdAutoLogin") == "1" ) then
        QuitGame();
    elseif ( CharacterSelect_Exit ) then
        CharacterSelect_Exit();
    else
        DisconnectFromServer();
        SetGlueScreen("login");
    end
end);

-- ---- napojeni na puvodni obrazovku ----------------------------------------------------

local function HdSelect_Restyle()
    HDG.Hide("CharacterSelectCharacterFrame", "CharSelectEnterWorldButton", "CharacterSelectDeleteButton",
             "CharSelectChangeRealmButton", "CharacterSelectAddonsButton", "CharacterSelectBackButton",
             "CharacterSelectLogo", "CharSelectRealmName", "CharSelectCreateCharacterButton",
             "CharSelectCharacterName", "CharacterSelectUpgradeAccountButton", "CharacterSelectRealmSplitButton");
    if ( HeroDefense_SkinArrows ) then HeroDefense_SkinArrows("CharacterSelectRotateLeft", "CharacterSelectRotateRight"); end
end

local HdSelect_OrigOnShow = CharacterSelect_OnShow;
function CharacterSelect_OnShow()
    HdSelect_OrigOnShow();
    HdSelect_Restyle();
    HdSelect_SetMode("menu");
    soon:Hide();
    board:Hide();
    HdSelect_Update();
end

local HdSelect_OrigUpdateList = UpdateCharacterList;
function UpdateCharacterList()
    HdSelect_OrigUpdateList();
    HdSelect_Restyle();
    HdSelect_Update();
end

-- Ucet bez hrdiny, ktery v teto relaci jeste nevybral realm: puvodni klient ukaze pruvodce vyberem
-- realmu (RealmWizard, anglicky a v puvodnim vzhledu). Hero Defense ma realm jediny, proto se vybere
-- sam: SetPreferredInfo(1) je totez, co v pruvodci udela tlacitko Suggest Realm, a obrazovka vyberu
-- postavy na jeho SUGGEST_REALM odpovi pripojenim. Bez realmu v seznamu otevre klient seznam realmu.
local HdSelect_OrigSetGlueScreen = SetGlueScreen;
function SetGlueScreen(name)
    if ( name == "realmwizard" ) then
        SetPreferredInfo(1);
        return;
    end
    HdSelect_OrigSetGlueScreen(name);
end

HdSelect_Restyle();
