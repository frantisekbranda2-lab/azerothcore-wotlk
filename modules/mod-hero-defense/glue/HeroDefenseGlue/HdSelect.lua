-- Hero Defense: hlavni menu (obrazovka vyberu postavy, po prihlaseni). Tri sloupce (changelog 64):
-- vlevo Hrdina (okno s 3D modelem vybraneho hrdiny, jeho statistiky a seznam hrdinu), uprostred
-- Lobby a vpravo Hraci online (oboji HdLobby.lua). Zebricek, Encyklopedie, Feedback, Nastaveni
-- a Odhlasit jsou mala tlacitka vpravo nahore.

HdSelect = {};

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

local heading = HDG.Title(root, 34, "TOPLEFT", root, "TOPLEFT", 24, -22);
heading:SetText("Argent Stand");

-- ---- horni lista ----------------------------------------------------------------------
-- Vedlejsi veci menu: mala tlacitka vpravo nahore, zprava doleva.

local NAV_W, NAV_H, NAV_GAP = 124, 30, 8;
local navCount = 0;
local function NavButton(name, text)
    local b = HDG.Button(name, root, text, NAV_W, NAV_H);
    b:SetPoint("TOPRIGHT", root, "TOPRIGHT", -20 - navCount * (NAV_W + NAV_GAP), -26);
    navCount = navCount + 1;
    return b;
end
-- Odhlasit vpravo, pred nim Nastaveni, Feedback (HdFeedback.lua), Encyklopedie (HdWiki.lua), Zebricek.
local quitButton = NavButton("HdMenuQuit", "Odhlasit");
local optionsButton = NavButton("HdMenuOptions", "Nastaveni");
local feedbackButton = NavButton("HdMenuFeedback", "Feedback");
local wikiButton = NavButton("HdMenuWiki", "Encyklopedie");
local boardButton = NavButton("HdMenuBoard", "Zebricek");

-- ---- hrdina vlevo ---------------------------------------------------------------------
-- Panel ma nahore okno bez vyplne: do nej klient kresli 3D model vybraneho hrdiny. Model kresli
-- do obdelniku ramce CharacterSelect (ModelFFX, klient ui_script/glue_scene.rs: pane.rect), proto
-- se ten ramec zmensi na okno v panelu a CharacterSelectUI (rodic vsech panelu) se ukotvi na celou
-- obrazovku zvlast.

local PANEL_TOP, PANEL_H = -84, 664;
local HERO_W, MODEL_H = 300, 210;
HdSelect.PANEL_TOP, HdSelect.PANEL_H = PANEL_TOP, PANEL_H;

local heroes = CreateFrame("Frame", "HdHeroPanel", root);
heroes:SetWidth(HERO_W);
heroes:SetHeight(PANEL_H);
heroes:SetPoint("TOPLEFT", root, "TOPLEFT", 20, PANEL_TOP);
heroes:SetBackdrop(HDG.EDGE_BACKDROP);
heroes:SetBackdropBorderColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
local heroesFill = heroes:CreateTexture(nil, "BACKGROUND");
heroesFill:SetTexture(HDG.WHITE);
heroesFill:SetPoint("TOPLEFT", heroes, "TOPLEFT", 0, -(MODEL_H + 2));
heroesFill:SetPoint("BOTTOMRIGHT", heroes, "BOTTOMRIGHT", 0, 0);
heroesFill:SetGradientAlpha("VERTICAL", 0.02, 0.018, 0.016, 0.92, 0.065, 0.055, 0.035, 0.92);
-- Okno modelu: jen lehky stin, at hrdina vynikne pred obrazkem pozadi.
local modelShade = heroes:CreateTexture(nil, "BACKGROUND");
modelShade:SetTexture(HDG.WHITE);
modelShade:SetVertexColor(0, 0, 0, 0.35);
modelShade:SetPoint("TOPLEFT", heroes, "TOPLEFT", 2, -2);
modelShade:SetPoint("BOTTOMRIGHT", heroes, "TOPRIGHT", -2, -(MODEL_H + 2));
local modelLine = heroes:CreateTexture(nil, "ARTWORK");
modelLine:SetTexture(HDG.WHITE);
modelLine:SetVertexColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
modelLine:SetHeight(2);
modelLine:SetPoint("TOPLEFT", heroes, "TOPLEFT", 0, -(MODEL_H + 2));
modelLine:SetPoint("TOPRIGHT", heroes, "TOPRIGHT", 0, -(MODEL_H + 2));
HDG.Header(heroes, "1 - Hrdina", 220);
HdSelect.heroPanel = heroes;

local function LayoutModelPane()
    if ( not CharacterSelect ) then return; end
    root:ClearAllPoints();
    root:SetAllPoints(GlueParent);
    CharacterSelect:ClearAllPoints();
    CharacterSelect:SetPoint("TOPLEFT", GlueParent, "TOPLEFT", 22, PANEL_TOP - 2);
    CharacterSelect:SetWidth(HERO_W - 4);
    CharacterSelect:SetHeight(MODEL_H);
    -- Sipky otaceni modelu do rohu jeho okna.
    if ( CharacterSelectRotateRight and CharacterSelectRotateLeft ) then
        CharacterSelectRotateRight:ClearAllPoints();
        CharacterSelectRotateRight:SetPoint("BOTTOMRIGHT", heroes, "TOPRIGHT", -6, -(MODEL_H - 2));
        CharacterSelectRotateLeft:ClearAllPoints();
        CharacterSelectRotateLeft:SetPoint("RIGHT", CharacterSelectRotateRight, "LEFT", -2, 0);
    end
end

local heroIcon = heroes:CreateTexture(nil, "ARTWORK");
heroIcon:SetTexture(HDG.CLASS_ICONS);
heroIcon:SetWidth(34);
heroIcon:SetHeight(34);
heroIcon:SetPoint("TOPLEFT", heroes, "TOPLEFT", 16, -(MODEL_H + 12));
local heroName = HDG.Title(heroes, 20, "TOPLEFT", heroIcon, "TOPRIGHT", 10, 2);
local heroClass = HDG.Text(heroes, "GlueFontHighlightSmall", "BOTTOMLEFT", heroIcon, "BOTTOMRIGHT", 10, 0);
-- Statistiky vybraneho hrdiny: dva radky textu (drive sest policek v panelu vpravo).
local statLine1 = HDG.Text(heroes, "GlueFontHighlightSmall", "TOPLEFT", heroes, "TOPLEFT", 16, -(MODEL_H + 54));
local statLine2 = HDG.Text(heroes, "GlueFontHighlightSmall", "TOPLEFT", heroes, "TOPLEFT", 16, -(MODEL_H + 70));
HDG.Divider(heroes, HERO_W - 32, "TOP", heroes, "TOP", 0, -(MODEL_H + 74));

local SLOT_TOP = MODEL_H + 100;
local slots = {};
for i = 1, MAX_HEROES do
    local s = CreateFrame("Button", "HdHeroSlot"..i, heroes);
    s:SetWidth(HERO_W - 32);
    s:SetHeight(28);
    s:SetPoint("TOP", heroes, "TOP", 0, -SLOT_TOP - (i - 1) * 30);
    s:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(s, false);
    s:SetID(i);
    s.icon = s:CreateTexture(nil, "ARTWORK");
    s.icon:SetTexture(HDG.CLASS_ICONS);
    s.icon:SetWidth(20);
    s.icon:SetHeight(20);
    s.icon:SetPoint("LEFT", s, "LEFT", 6, 0);
    s.name = HDG.Text(s, "GlueFontNormalSmall", "LEFT", s.icon, "RIGHT", 8, 0);
    s.info = HDG.Text(s, "GlueFontHighlightSmall", "RIGHT", s, "RIGHT", -8, 0);
    s:SetScript("OnClick", function(self) HdSelect_Pick(self:GetID()); end);
    slots[i] = s;
end

local newHero = HDG.Button("HdHeroNew", heroes, "Novy hrdina", 168, 34);
newHero:SetPoint("BOTTOMLEFT", heroes, "BOTTOMLEFT", 16, 14);
local delete = HDG.Button("HdHeroDelete", heroes, "Smazat", 92, 34);
delete:SetPoint("BOTTOMRIGHT", heroes, "BOTTOMRIGHT", -16, 14);

-- ---- panel s hlaskou (nastaveni, ktere se nepodarilo otevrit) ------------------------------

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

-- Ma ucet vybraneho hrdinu (da se vstoupit do hry)?
function HdSelect.HasHero()
    local selected = CharacterSelect.selectedIndex or 0;
    return selected > 0 and selected <= GetNumCharacters();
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
            s.info:SetText((cinfo and cinfo.name or class or "").." - level "..(level or 1));
            if ( cinfo ) then s.info:SetTextColor(cinfo.r, cinfo.g, cinfo.b); else s.info:SetTextColor(1, 1, 1); end
            HDG.SlotColors(s, i == selected);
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
        heroClass:SetText((cinfo and cinfo.name or class or "").." - level "..(level or 1));
        if ( cinfo ) then heroClass:SetTextColor(cinfo.r, cinfo.g, cinfo.b); else heroClass:SetTextColor(1, 1, 1); end
        delete:Enable();
        -- Statistiky ze serveru; hrdina bez odehrane hry ma nuly.
        local s = HdSelect.stats[name] or {};
        statLine1:SetText("Her: "..(s.games or 0).."   Vyher: "..(s.wins or 0).."   Nejvyssi vlna: "..(s.wave or 0));
        statLine2:SetText("Zabiti bossu: "..(s.bosses or 0).."   Zabiti celkem: "..(s.kills or 0));
    else
        heroIcon:Hide();
        heroName:SetText("Zadny hrdina");
        heroClass:SetText("Zaloz noveho tlacitkem dole.");
        heroClass:SetTextColor(1, 1, 1);
        delete:Disable();
        statLine1:SetText("");
        statLine2:SetText("");
    end
    -- Hlavni tlacitko lobby zavisi na tom, jestli je vybrany hrdina.
    if ( HdLobby_Refresh ) then HdLobby_Refresh(); end
end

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
    LayoutModelPane();
end

local HdSelect_OrigOnShow = CharacterSelect_OnShow;
function CharacterSelect_OnShow()
    HdSelect_OrigOnShow();
    HdSelect_Restyle();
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
