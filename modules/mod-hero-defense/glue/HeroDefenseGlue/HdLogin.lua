-- Hero Defense: prihlasovaci obrazovka. Pozadi je obrazek (core/tools/ui/login.png, na dlazdice ho
-- rozreze gen_login.js do addonu: Interface\AddOns\HeroDefense\Login\Bg<radek><sloupec>), pres
-- celou obrazovku bez deformace (presah se orizne). V obrazku je namalovane logo, pole jmena a hesla
-- s popisky a tlacitko "Prihlasit se": skutecna pole a tlacitko Login jsou pruhledna a sedi presne
-- na namalovanych mistech (SPOTS, v pixelech obrazku). Pryc jsou odkazy WoW (spravce uctu, komunita,
-- podminky, filmy, titulky) a logo. Vpravo menu: LAN hra a Konec. LAN panel nastavi adresu serveru
-- (realmList), stejne jako tlacitko Realmlist nasi Benilly, ktere se schova.

-- ---- pozadi ---------------------------------------------------------------------------

local BG_W, BG_H, TILE = 1536, 864, 512;
local BG_DIR = "Interface\\AddOns\\HeroDefense\\Login\\Bg";
-- Namalovane prvky v obrazku: levy horni a pravy dolni roh v pixelech.
local SPOTS = {
    name  = { 650, 397, 887, 429 },
    pass  = { 650, 463, 887, 494 },
    login = { 647, 525, 890, 564 },
};

local bg = CreateFrame("Frame", "HdLoginBackground", AccountLoginUI);
bg:SetAllPoints(AccountLoginUI);
bg:SetFrameLevel(AccountLoginUI:GetFrameLevel());
local black = bg:CreateTexture(nil, "BACKGROUND");
black:SetTexture(HDG.WHITE);
black:SetVertexColor(0, 0, 0, 1);
black:SetAllPoints(bg);
local tiles = {};
-- Obrazek je v addonu: kdyz se nenacte (addon neni zkopirovany, foceni klienta bez slozky hrace),
-- zustane puvodni scena a pole a tlacitko dostanou bezny styl menu.
local painted = true;
for r = 1, 2 do
    for c = 1, 3 do
        local t = bg:CreateTexture(nil, "BORDER");
        if ( not t:SetTexture(BG_DIR..r..c) ) then painted = false; end
        table.insert(tiles, { t = t, r = r, c = c });
    end
end
if ( not painted ) then bg:Hide(); end

-- Pole a tlacitko na namalovane misto.
local function Place(f, spot, scale, ox, oy)
    if ( not f ) then return; end
    f:ClearAllPoints();
    f:SetPoint("TOPLEFT", bg, "TOPLEFT", ox + spot[1] * scale, -(oy + spot[2] * scale));
    f:SetWidth((spot[3] - spot[1]) * scale);
    f:SetHeight((spot[4] - spot[2]) * scale);
end

local lastW, lastH;
local function Layout()
    local l, r, t, b = bg:GetLeft(), bg:GetRight(), bg:GetTop(), bg:GetBottom();
    if ( not l ) then return; end
    local W, H = r - l, t - b;
    if ( W == lastW and H == lastH ) then return; end
    lastW, lastH = W, H;
    -- Vyplnit obrazovku (cover): mensi meritko by nechalo pruhy, vetsi orizne okraje.
    local scale = math.max(W / BG_W, H / BG_H);
    local ox, oy = (W - BG_W * scale) / 2, (H - BG_H * scale) / 2;
    for _, e in pairs(tiles) do
        e.t:ClearAllPoints();
        e.t:SetPoint("TOPLEFT", bg, "TOPLEFT", ox + (e.c - 1) * TILE * scale, -(oy + (e.r - 1) * TILE * scale));
        e.t:SetWidth(TILE * scale);
        e.t:SetHeight(TILE * scale);
    end
    Place(AccountLoginAccountEdit, SPOTS.name, scale, ox, oy);
    Place(AccountLoginPasswordEdit, SPOTS.pass, scale, ox, oy);
    Place(AccountLoginLoginButton, SPOTS.login, scale, ox, oy);
    -- Zaskrtavatka (jmeno, pod nim heslo) az pod namalovany text "Zapomenute heslo?" (konci 42 px
    -- obrazku pod tlacitkem).
    if ( AccountLoginSaveAccountNameText ) then
        AccountLoginSaveAccountNameText:ClearAllPoints();
        AccountLoginSaveAccountNameText:SetPoint("TOP", AccountLoginLoginButton, "BOTTOM", 10, -42 * scale);
    end
end
bg:SetScript("OnUpdate", Layout);
bg:SetScript("OnShow", function() lastW = nil; Layout(); end);

-- Popisek pole ("Account Name", "Password"): v obrazku je namalovany cesky.
local function IsLabel(r)
    local t = r:GetText();
    return t and ( t == ACCOUNT_NAME or t == PASSWORD or string.find(t, "Account") or string.find(t, "Password") );
end

-- Pruhledne pole: ram (backdrop) a popisek pryc, text a kurzor pole zustavaji (jsou to taky
-- regiony pole, proto se neschovava vse).
local function Transparent(e)
    if ( not e or e.hdPainted ) then return; end
    e.hdPainted = true;
    e:SetBackdrop(nil);
    local regions = { e:GetRegions() };
    for _, r in pairs(regions) do
        if ( r:GetObjectType() == "Texture" ) then
            r:SetAlpha(0);
        elseif ( r:GetObjectType() == "FontString" and IsLabel(r) ) then
            r:SetAlpha(0);
        end
    end
    local name = e:GetName();
    for _, suffix in pairs({ "Label", "Fill" }) do
        local r = name and getglobal(name..suffix);
        if ( r ) then r:SetAlpha(0); end
    end
    if ( e.SetTextInsets ) then e:SetTextInsets(10, 10, 0, 0); end
end

-- Pruhledne tlacitko Login (napis je v obrazku), pod mysi se lehce rozsviti.
local function PaintedButton(b)
    if ( not b or b.hdPainted ) then return; end
    b.hdPainted = true;
    for _, get in pairs({ "GetNormalTexture", "GetPushedTexture", "GetDisabledTexture" }) do
        local t = b[get] and b[get](b);
        if ( t ) then t:SetTexture(nil); t:SetAlpha(0); end
    end
    local glow = b:GetName() and getglobal(b:GetName().."Glow");
    if ( glow ) then glow:SetAlpha(0); end
    b:SetText("");
    b:SetHighlightTexture(HDG.WHITE);
    local h = b:GetHighlightTexture();
    if ( h ) then
        h:SetVertexColor(1, 0.85, 0.5, 0.15);
        h:SetBlendMode("ADD");
    end
end

-- ---- menu vpravo ----------------------------------------------------------------------

local menu = HDG.Panel("HdLoginMenu", AccountLoginUI, 220, 216);
menu:SetPoint("BOTTOMRIGHT", AccountLoginUI, "BOTTOMRIGHT", -24, 40);
HDG.Header(menu, "Menu", 200);
local lanButton = HDG.Button("HdLoginLanButton", menu, "LAN hra", 170, 38);
lanButton:SetPoint("TOP", menu, "TOP", 0, -36);
local optionsButton = HDG.Button("HdLoginOptionsButton", menu, "Nastaveni", 170, 38);
optionsButton:SetPoint("TOP", lanButton, "BOTTOM", 0, -8);
optionsButton:SetScript("OnClick", function()
    PlaySound("gsTitleOptions");
    if ( OptionsSelectFrame ) then OptionsSelectFrame:Show(); end
end);
local quitButton = HDG.Button("HdLoginQuitButton", menu, "Konec", 170, 38);
quitButton:SetPoint("BOTTOM", menu, "BOTTOM", 0, 22);
HDG.Divider(menu, 180, "BOTTOM", quitButton, "TOP", 0, 2);
quitButton:SetScript("OnClick", function() AccountLogin_Exit(); end);

-- ---- LAN panel ------------------------------------------------------------------------

local lan = HDG.Panel("HdLanPanel", AccountLoginUI, 420, 290);
lan:SetPoint("CENTER", AccountLoginUI, "CENTER", 0, 40);
lan:SetFrameStrata("DIALOG");
lan:Hide();
HDG.Dim(lan);
HDG.Header(lan, "LAN hra", 260);

local lanText = HDG.Text(lan, "GlueFontHighlightSmall", "TOPLEFT", lan, "TOPLEFT", 28, -40);
lanText:SetWidth(364);
lanText:SetJustifyH("LEFT");
lanText:SetText("Adresa pocitace se serverem Argent Stand v mistni siti.");

local addr = CreateFrame("EditBox", "HdLanAddress", lan);
addr:SetWidth(240);
addr:SetHeight(32);
addr:SetPoint("TOPLEFT", lanText, "BOTTOMLEFT", 0, -12);
addr:SetBackdrop(HDG.SLOT_BACKDROP);
HDG.SlotColors(addr, false);
addr:SetFontObject(GlueEditBoxFont);
addr:SetTextInsets(10, 10, 0, 0);
addr:SetMaxLetters(64);
addr:SetAutoFocus(false);

local connect = HDG.Button("HdLanConnect", lan, "Pripojit", 110, 36);
connect:SetPoint("LEFT", addr, "RIGHT", 10, 0);

HDG.Divider(lan, 360, "TOP", addr, "BOTTOM", 60, -4);     -- linka 20 px pod polem, text dalsi casti 40 px

local hostText = HDG.Text(lan, "GlueFontHighlightSmall", "TOPLEFT", addr, "BOTTOMLEFT", 0, -40);
hostText:SetWidth(364);
hostText:SetJustifyH("LEFT");
hostText:SetText("Hru na tomto PC zalozis zastupcem HD Server. Pak se pripoj sem:");
local local_ = HDG.Button("HdLanLocal", lan, "Tento PC", 150, 36);
local_:SetPoint("TOPLEFT", hostText, "BOTTOMLEFT", 0, -8);

local back = HDG.Button("HdLanBack", lan, "Zpet", 110, 36);
back:SetPoint("BOTTOMRIGHT", lan, "BOTTOMRIGHT", -24, 20);

local function Realmlist()
    return BENILLA_REALMLIST or ( GetCVar and GetCVar("realmList") ) or "";
end

local function SetRealm(address)
    if ( address and address ~= "" ) then
        ConsoleExec("realmList "..address);
    end
    lan:Hide();
    AccountLogin_FocusAccountName();
end

connect:SetScript("OnClick", function() SetRealm(HdLanAddress:GetText()); end);
addr:SetScript("OnEnterPressed", function(self) SetRealm(self:GetText()); end);
addr:SetScript("OnEscapePressed", function() lan:Hide(); end);
local_:SetScript("OnClick", function() SetRealm("127.0.0.1"); end);
back:SetScript("OnClick", function() lan:Hide(); end);

lanButton:SetScript("OnClick", function()
    HdLanAddress:SetText(Realmlist());
    lan:Show();
    HdLanAddress:SetFocus();
end);

-- ---- zapamatovat jmeno a heslo ---------------------------------------------------------
-- Heslo se uklada do CVaru hdSavedPassword (klient ho zapise do benilla-config/config.toml jako
-- citelny text) pres HeroDefense_GetCVar/SetCVar (glue nema GetCVar/SetCVar; CVary registruje
-- klient). Zaskrtnuti hesla zapne i zapamatovani jmena uctu. Starsi klient bez techto funkci:
-- zaskrtavatko se schova.

local function HdGet(name) return HeroDefense_GetCVar and HeroDefense_GetCVar(name) or ""; end
local function HdSet(name, value) if ( HeroDefense_SetCVar ) then HeroDefense_SetCVar(name, value); end end

local savePass = CreateFrame("CheckButton", "HdLoginSavePassword", AccountLoginUI);
savePass:SetWidth(20);
savePass:SetHeight(20);
-- Pod zaskrtavatkem jmena (to je na 3.3.5a hned pod tlacitkem Login).
savePass:SetPoint("TOPLEFT", AccountLoginSaveAccountName, "BOTTOMLEFT", 0, -2);
savePass:SetNormalTexture("Interface\\Buttons\\UI-CheckBox-Up");
savePass:SetPushedTexture("Interface\\Buttons\\UI-CheckBox-Down");
savePass:SetHighlightTexture("Interface\\Buttons\\UI-CheckBox-Highlight");
savePass:SetCheckedTexture("Interface\\Buttons\\UI-CheckBox-Check");
local savePassText = savePass:CreateFontString(nil, "ARTWORK", "GlueFontNormalSmall");
savePassText:SetPoint("LEFT", savePass, "LEFT", 24, 0);
savePassText:SetTextColor(1, 0.78, 0);
savePassText:SetText("Zapamatuj si heslo");
if ( not HeroDefense_SetCVar ) then savePass:Hide(); end
savePass:SetChecked(HdGet("hdSavePassword") == "1");
savePass:SetScript("OnClick", function(self)
    if ( self:GetChecked() ) then
        HdSet("hdSavePassword", "1");
        AccountLoginSaveAccountName:SetChecked(1);
    else
        HdSet("hdSavePassword", "0");
        HdSet("hdSavedPassword", "");
    end
end);

-- "Remember Account Name" cesky.
local function NameCheckLabel()
    if ( AccountLoginSaveAccountNameText ) then
        AccountLoginSaveAccountNameText:SetText("Zapamatuj si jmeno");
        return;
    end
    local regions = { AccountLoginSaveAccountName:GetRegions() };
    for _, r in pairs(regions) do
        if ( r:GetObjectType() == "FontString" ) then r:SetText("Zapamatuj si jmeno"); end
    end
end
NameCheckLabel();

-- Pred prihlasenim (puvodni funkce heslo z pole smaze): ulozit nebo smazat heslo.
local HdLogin_OrigLogin = AccountLogin_Login;
function AccountLogin_Login()
    if ( savePass:GetChecked() ) then
        HdSet("hdSavedPassword", AccountLoginPasswordEdit:GetText());
        AccountLoginSaveAccountName:SetChecked(1);
    else
        HdSet("hdSavedPassword", "");
    end
    HdLogin_OrigLogin();
end

-- ---- opona pri samocinnem prihlaseni ----------------------------------------------------
-- Klient v prohlizeci dostane jmeno a heslo od stranky a k hernimu serveru se prihlasi sam (CVar
-- hdAutoLogin 1, klient hero_defense.rs). Hrac uz se jednou prihlasil na strance, tak tuhle
-- obrazovku ani okna "Pripojuji" nevidi: pres vse lezi opona s obrazkem menu, dokud se neukaze
-- vyber hrdiny. Opona spadne i pri chybe (okno s tlacitkem OK: spatne heslo, server nebezi), aby
-- hrac videl hlasku a mohl se prihlasit rucne, a pro jistotu po 45 s bez vysledku.

if ( HdGet("hdAutoLogin") == "1" ) then
    local CURTAIN_BG = "Interface\\AddOns\\HeroDefense\\Login\\Menu";
    local curtain = CreateFrame("Frame", "HdLoginCurtain", GlueParent);
    curtain:SetFrameStrata("TOOLTIP");
    curtain:SetFrameLevel(100);
    curtain:EnableMouse(true);
    local cBlack = curtain:CreateTexture(nil, "BACKGROUND");
    cBlack:SetTexture(HDG.WHITE);
    cBlack:SetVertexColor(0, 0, 0, 1);
    cBlack:SetAllPoints(curtain);
    local cTiles = {};
    for r = 1, 2 do
        for c = 1, 3 do
            local t = curtain:CreateTexture(nil, "BORDER");
            t:SetTexture(CURTAIN_BG..r..c);
            table.insert(cTiles, { t = t, r = r, c = c });
        end
    end
    local cShade = curtain:CreateTexture(nil, "ARTWORK");
    cShade:SetTexture(HDG.WHITE);
    cShade:SetVertexColor(0, 0, 0, 0.5);
    cShade:SetAllPoints(curtain);
    local cTitle = HDG.Title(curtain, 40, "TOP", curtain, "TOP", 0, -30);
    cTitle:SetText("Argent Stand");
    local cText = HDG.Title(curtain, 22, "CENTER", curtain, "CENTER", 0, 0);
    cText:SetText("Nacitam...");

    local cW, cH, cBar;
    local function CurtainLayout()
        local bar = HDG.SideBar();
        if ( bar ~= cBar ) then
            cBar = bar;
            curtain:ClearAllPoints();
            curtain:SetPoint("TOPLEFT", GlueParent, "TOPLEFT", -bar, 0);
            curtain:SetPoint("BOTTOMRIGHT", GlueParent, "BOTTOMRIGHT", bar, 0);
        end
        local l, r, t, b = curtain:GetLeft(), curtain:GetRight(), curtain:GetTop(), curtain:GetBottom();
        if ( not l ) then return; end
        local W, H = r - l, t - b;
        if ( W == cW and H == cH ) then return; end
        cW, cH = W, H;
        local scale = math.max(W / BG_W, H / BG_H);
        local ox, oy = (W - BG_W * scale) / 2, (H - BG_H * scale) / 2;
        for _, e in pairs(cTiles) do
            e.t:ClearAllPoints();
            e.t:SetPoint("TOPLEFT", curtain, "TOPLEFT", ox + (e.c - 1) * TILE * scale, -(oy + (e.r - 1) * TILE * scale));
            e.t:SetWidth(TILE * scale);
            e.t:SetHeight(TILE * scale);
        end
    end

    local waited = 0;
    curtain:SetScript("OnUpdate", function(self, elapsed)
        CurtainLayout();
        waited = waited + ( elapsed or arg1 or 0 );
        local failed = GlueDialog and GlueDialog:IsVisible() and GlueDialog.which ~= "CANCEL";
        if ( ( CharacterSelect and CharacterSelect:IsVisible() ) or failed or waited > 45 ) then
            self:SetScript("OnUpdate", nil);
            self:Hide();
        end
    end);
end

-- ---- schovani puvodnich prvku ----------------------------------------------------------

local function HdLogin_Restyle()
    if ( painted ) then
        PaintedButton(AccountLoginLoginButton);
        Transparent(AccountLoginAccountEdit);
        Transparent(AccountLoginPasswordEdit);
        lastW = nil;
        Layout();
    else
        HDG.StyleButton(AccountLoginLoginButton);
        HDG.StyleEdit(AccountLoginAccountEdit);
        HDG.StyleEdit(AccountLoginPasswordEdit);
    end
    -- Vlastni obrazky a texty puvodni obrazovky (logo Blizzardu, copyright, verze, hodnoceni):
    -- vsechny regiony AccountLoginUI, nase jsou na ramci pozadi.
    local own = { AccountLoginUI:GetRegions() };
    for _, r in pairs(own) do
        r:SetAlpha(0);
    end
    HDG.Hide("AccountLoginLogo", "AccountLoginManageAccountButton", "AccountLoginCommunityButton",
             "AccountLoginTOSButton", "AccountLoginCinematicsButton", "AccountLoginCreditsButton",
             "AccountLoginExitButton", "BenillaRealmlistButton", "BenillaRealmlistText",
             "AccountLoginShowLauncher", "OptionsButton", "AccountLoginUpgradeAccountButton");
end

local HdLogin_OrigOnShow = AccountLogin_OnShow;
function AccountLogin_OnShow(self)
    HdLogin_OrigOnShow(self or AccountLogin);
    HdLogin_Restyle();
    -- Ulozene heslo zpet do pole (puvodni OnShow ho maze).
    if ( HdGet("hdSavePassword") == "1" ) then
        savePass:SetChecked(1);
        local saved = HdGet("hdSavedPassword") or "";
        if ( saved ~= "" ) then
            AccountLoginPasswordEdit:SetText(saved);
            AccountLoginPasswordEdit:SetFocus();
        end
    end
    -- Z hlavniho menu "LAN hra": rovnou panel LAN (HdSelect.lua).
    if ( HDG.openLan ) then
        HDG.openLan = nil;
        HdLanAddress:SetText(Realmlist());
        lan:Show();
        HdLanAddress:SetFocus();
    end
end
HdLogin_Restyle();
