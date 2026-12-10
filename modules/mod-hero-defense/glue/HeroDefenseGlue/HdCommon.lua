-- Hero Defense: spolecne prvky menu (glue). Vzhled jako UI ve hre (addon Skin.lua, styl karet
-- Azeroth Survivors): tmave panely s ostrymi rohy, jemnym prechodem a tenkym matne zlatym ramem,
-- nadpis na stitku pres horni hranu, tlacitka jako male panely (pod mysi se rozsviti). Vse jen
-- z bile textury WHITE8X8 (ram = backdrop s hranou 2 px), bez souboru addonu. Nadpisy pismem Morpheus.
-- Lua 5.1 klienta 3.3.5a (handlery dostavaji self, event, ...). Fonty bez ceske diakritiky.

HDG = {};

-- Klient 1.12 mel pro menu vlastni funkce na CVary "hd*" (menu tam GetCVar/SetCVar nemelo). Menu
-- 3.3.5a je ma, jmena zustavaji kvuli skriptum.
if ( not HeroDefense_GetCVar and GetCVar ) then
    function HeroDefense_GetCVar(name) return GetCVar(name); end
    function HeroDefense_SetCVar(name, value) SetCVar(name, value); end
end
if ( not getglobal ) then
    function getglobal(name) return _G[name]; end
end

-- ---- velikost okna ---------------------------------------------------------------------
-- GlueParent si pruhy po stranach (okno sirsi nez 16:9) spocita jen jednou pri nacteni
-- (GlueParent_OnLoad). Okno ale velikost meni i za behu (prohlizec, tazeni za roh, cela obrazovka):
-- bez prepoctu by menu zustalo roztazene nebo zuzene a panely by se prekryly. Proto se pruhy
-- pocitaji znovu pri kazde zmene. HDG.SideBar() je sirka jednoho pruhu vedle GlueParent; pozadi menu
-- se pres pruhy roztahne.
function HDG.SideBar()
    local w, h = GetScreenWidth(), GetScreenHeight();
    if ( not w or not h or h <= 0 ) then return 0; end
    return math.max(0, (w - h * 16 / 9) / 2);
end
local screenW, screenH;
local screenWatch = CreateFrame("Frame", "HdgScreenWatch", GlueParent);
screenWatch:SetScript("OnUpdate", function()
    local w, h = GetScreenWidth(), GetScreenHeight();
    if ( w == screenW and h == screenH ) then return; end
    screenW, screenH = w, h;
    local bar = HDG.SideBar();
    GlueParent:ClearAllPoints();
    GlueParent:SetPoint("TOPLEFT", bar, 0);
    GlueParent:SetPoint("BOTTOMRIGHT", -bar, 0);
end);

HDG.TITLE_FONT = "Fonts\\MORPHEUS.TTF";
HDG.DIVIDER_HEIGHT = 1;

-- Barvy class (nasich 5 class podle puvodniho souboru class; Shaman od changelogu 123).
HDG.CLASS = {
    WARRIOR = { name = "Melee",  r = 0.78, g = 0.61, b = 0.43, role = "Role: tank, poskozeni zblizka",
                text = "Boj nablizko, stit nebo dve zbrane. Drzi nepratele na miste a brani vychod z areny." },
    HUNTER  = { name = "Ranged", r = 0.67, g = 0.83, b = 0.45, role = "Role: poskozeni na dalku",
                text = "Luk a puska bez munice. Strili z bezpecne vzdalenosti, znacky a zpomaleni." },
    MAGE    = { name = "Spell",  r = 0.25, g = 0.78, b = 0.92, role = "Role: burst, plosne poskozeni",
                text = "Kouzla s okamzitym poskozenim a plosne utoky. Kontroluje davy nepratel." },
    WARLOCK = { name = "DoT",    r = 0.53, g = 0.53, b = 0.93, role = "Role: poskozeni v case",
                text = "Kletby a poskozeni v case. Oznaci cele vlny a necha je dohorivat." },
    -- Role kratka, at se vejde na kartu (delsi "poskozeni zblizka nebo podpora" pretekala, backlog 12).
    SHAMAN  = { name = "Shaman", r = 0.0,  g = 0.44, b = 0.87, role = "Role: boj zblizka, podpora",
                text = "Dve sekery, nebo hul a totemy. Bojuje zblizka (Enhancement), nebo leci a posiluje jednotky (Restoration)." },
};
-- Poradi jako seznam class v klientu (benilla chr_classes.rs HD_CLASS_NAMES): index = SetSelectedClass.
HDG.CLASS_ORDER = { "WARRIOR", "HUNTER", "MAGE", "WARLOCK", "SHAMAN" };

-- Ikony class z puvodni textury tvorby postavy.
HDG.CLASS_ICONS = "Interface\\Glues\\CharacterCreate\\UI-CharacterCreate-Classes";
HDG.CLASS_TCOORDS = {
    WARRIOR = { 0, 0.25, 0, 0.25 },
    MAGE    = { 0.25, 0.49609375, 0, 0.25 },
    HUNTER  = { 0, 0.25, 0.25, 0.5 },
    SHAMAN  = { 0.25, 0.49609375, 0.25, 0.5 },
    WARLOCK = { 0.7421875, 0.98828125, 0.25, 0.5 },
};

-- Barvy jako Skin.lua addonu.
HDG.WHITE = "Interface\\Buttons\\WHITE8X8";
HDG.RING = { 0.55, 0.45, 0.27 };
HDG.RING_HOVER = { 0.85, 0.7, 0.4 };
HDG.RING_OFF = { 0.3, 0.29, 0.27 };

-- Ostry ram 2 px (hrana backdropu z bile textury, barvi ji SetBackdropBorderColor).
HDG.EDGE_BACKDROP = {
    edgeFile = "Interface\\Buttons\\WHITE8X8",
    tile = false, edgeSize = 2,
    insets = { left = 2, right = 2, top = 2, bottom = 2 },
};
-- Slot (polozka seznamu, karta class, statistika): tmava vypln a tenky ram.
HDG.SLOT_BACKDROP = {
    bgFile = "Interface\\Buttons\\WHITE8X8",
    edgeFile = "Interface\\Buttons\\WHITE8X8",
    tile = false, edgeSize = 2,
    insets = { left = 2, right = 2, top = 2, bottom = 2 },
};
-- Barvy slotu: normalni a vybrany.
HDG.SLOT_BG = { 0.05, 0.045, 0.04, 0.85 };
HDG.SLOT_BG_ON = { 0.16, 0.12, 0.06, 0.95 };

-- Svisly prechod textury (nahore top, dole bottom).
local function Gradient(t, top, bottom)
    t:SetGradientAlpha("VERTICAL", bottom[1], bottom[2], bottom[3], bottom[4], top[1], top[2], top[3], top[4]);
end

-- Panel: tmavy prechod shora dolu (nahore nadech zlate), ostry matne zlaty ram.
function HDG.Panel(name, parent, width, height)
    local f = CreateFrame("Frame", name, parent);
    f:SetWidth(width);
    f:SetHeight(height);
    local fill = f:CreateTexture(nil, "BACKGROUND");
    fill:SetTexture(HDG.WHITE);
    fill:SetAllPoints(f);
    Gradient(fill, { 0.08, 0.07, 0.04, 0.92 }, { 0.02, 0.018, 0.016, 0.92 });
    f:SetBackdrop(HDG.EDGE_BACKDROP);
    f:SetBackdropBorderColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
    return f;
end

function HDG.Slot(name, parent, width, height)
    local f = CreateFrame("Frame", name, parent);
    f:SetWidth(width);
    f:SetHeight(height);
    f:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(f, false);
    return f;
end

-- Barvy slotu podle vyberu (karta class, hrdina v seznamu).
function HDG.SlotColors(f, on)
    local bg = on and HDG.SLOT_BG_ON or HDG.SLOT_BG;
    local ring = on and HDG.RING_HOVER or HDG.RING;
    f:SetBackdropColor(bg[1], bg[2], bg[3], bg[4]);
    f:SetBackdropBorderColor(ring[1], ring[2], ring[3]);
end

-- Text: font glue (zlaty GlueFontNormal, bily GlueFontHighlight...).
function HDG.Text(parent, font, point, rel, relPoint, x, y)
    local t = parent:CreateFontString(nil, "OVERLAY", font or "GlueFontNormal");
    t:SetPoint(point, rel, relPoint, x or 0, y or 0);
    return t;
end

-- Nadpis pismem Morpheus, zlaty s obrysem.
function HDG.Title(parent, size, point, rel, relPoint, x, y)
    local t = HDG.Text(parent, "GlueFontNormal", point, rel, relPoint, x, y);
    t:SetFont(HDG.TITLE_FONT, size or 20, "OUTLINE");
    t:SetTextColor(1, 0.82, 0);
    t:SetShadowColor(0, 0, 0, 1);
    t:SetShadowOffset(2, -2);
    return t;
end

-- Oddelovac sekci: tenka matne zlata linka (1 px). Posuny volani pochazeji ze stare textury
-- oddelovace (32 px vysoka, cara uprostred): linka proto lezi 16 px pod hornim kotvenim a 16 px nad
-- spodnim. Drive se pricitalo +14 vsem, takze cary kotvene vrskem byly o 30 px vys (pod "Jiny vzhled"
-- v tlacitku, u vybraneho hrdiny pres nazev class; backlog 11).
function HDG.Divider(parent, width, point, rel, relPoint, x, y)
    local t = parent:CreateTexture(nil, "ARTWORK");
    t:SetTexture(HDG.WHITE);
    t:SetVertexColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.6);
    t:SetWidth(width);
    t:SetHeight(HDG.DIVIDER_HEIGHT);
    local dy = 0;
    if ( string.find(point, "TOP") ) then
        dy = -16;
    elseif ( string.find(point, "BOTTOM") ) then
        dy = 16;
    end
    t:SetPoint(point, rel, relPoint, x or 0, (y or 0) + dy);
    return t;
end

-- Hlavicka panelu: stitek s nadpisem pres horni hranu (13 px nad ni), sirka podle textu.
local tabs = {};
function HDG.Header(parent, text, width)
    local h = CreateFrame("Frame", nil, parent);
    h:SetHeight(24);
    h:SetWidth(120);
    h:SetPoint("TOP", parent, "TOP", 0, 13);
    local fill = h:CreateTexture(nil, "BACKGROUND");
    fill:SetTexture(HDG.WHITE);
    fill:SetAllPoints(h);
    Gradient(fill, { 0.14, 0.11, 0.06, 0.96 }, { 0.06, 0.05, 0.03, 0.96 });
    h:SetBackdrop(HDG.EDGE_BACKDROP);
    h:SetBackdropBorderColor(HDG.RING[1], HDG.RING[2], HDG.RING[3], 0.9);
    local t = HDG.Text(h, "GlueFontNormal", "CENTER", h, "CENTER", 0, 0);
    t:SetText(text);
    table.insert(tabs, { h = h, t = t });
    return h, t;
end

-- Tlacitko: maly panel jako tlacitka ve hre (puvodni cervene textury pryc). big = vetsi pismo.
local buttons = {};
local BUTTON = { { 0.13, 0.1, 0.055, 0.95 }, { 0.05, 0.04, 0.025, 0.95 } };
local HOVER = { { 0.22, 0.17, 0.085, 0.97 }, { 0.09, 0.07, 0.035, 0.97 } };
local OFF = { { 0.08, 0.08, 0.075, 0.9 }, { 0.04, 0.04, 0.04, 0.9 } };

local function Paint(b, state)
    local c, ring = BUTTON, HDG.RING;
    if ( state == "hover" ) then c, ring = HOVER, HDG.RING_HOVER;
    elseif ( state == "off" ) then c, ring = OFF, HDG.RING_OFF; end
    Gradient(b.hdFill, c[1], c[2]);
    b:SetBackdropBorderColor(ring[1], ring[2], ring[3], 1);
    b.hdState = state;
end

-- Prestylovat existujici glue tlacitko (nase i puvodni, napr. Login).
function HDG.StyleButton(b)
    if ( not b or b.hdFill ) then return; end
    for _, get in pairs({ "GetNormalTexture", "GetPushedTexture", "GetDisabledTexture", "GetHighlightTexture" }) do
        local t = b[get] and b[get](b);
        if ( t ) then t:SetTexture(nil); t:SetAlpha(0); end
    end
    -- Glow sablony (GlueButtonTemplate ma pulzujici zari) pryc.
    local name = b:GetName();
    local glow = name and getglobal(name.."Glow");
    if ( glow ) then glow:SetAlpha(0); end
    local fill = b:CreateTexture(nil, "BACKGROUND");
    fill:SetTexture(HDG.WHITE);
    fill:SetAllPoints(b);
    b.hdFill = fill;
    b:SetBackdrop(HDG.EDGE_BACKDROP);
    -- Stejne pismo na vsech tlacitkach (male glue tlacitko ma mensi).
    if ( b.SetNormalFontObject ) then
        b:SetNormalFontObject(GlueFontNormal);
        b:SetHighlightFontObject(GlueFontHighlight);
    end
    Paint(b, "on");
    table.insert(buttons, b);
end

function HDG.Button(name, parent, text, width, height, big)
    local b = CreateFrame("Button", name, parent, big and "GlueButtonTemplate" or "GlueButtonSmallTemplate");
    if ( width ) then b:SetWidth(width); end
    if ( height ) then b:SetHeight(height); end
    HDG.StyleButton(b);
    b:SetText(text);
    return b;
end

-- Prestylovat editacni pole glue: puvodni textury ramu pryc, tmava vypln a tenky ram.
function HDG.StyleEdit(e)
    if ( not e or e.hdEdit ) then return; end
    e.hdEdit = true;
    local regions = { e:GetRegions() };
    for _, r in pairs(regions) do
        if ( r:GetObjectType() == "Texture" ) then r:SetAlpha(0); end
    end
    e:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(e, false);
end

local function Over(f)
    local l, r, t, bt = f:GetLeft(), f:GetRight(), f:GetTop(), f:GetBottom();
    if ( not l ) then return false; end
    local x, y = GetCursorPosition();
    local s = f:GetEffectiveScale();
    x, y = x / s, y / s;
    return x >= l and x <= r and y >= bt and y <= t;
end

-- Stav tlacitek (pod mysi, vypnute) a sirka stitku nadpisu.
local driver = CreateFrame("Frame", "HdgSkinDriver", GlueParent);
driver:SetScript("OnUpdate", function()
    for _, b in pairs(buttons) do
        if ( b:IsVisible() ) then
            local state = "on";
            if ( b.IsEnabled and not b:IsEnabled() ) then state = "off";
            elseif ( Over(b) ) then state = "hover"; end
            if ( state ~= b.hdState ) then Paint(b, state); end
        end
    end
    for _, e in pairs(tabs) do
        if ( e.h:IsVisible() ) then
            local w = math.max(90, (e.t:GetStringWidth() or 0) + 40);
            if ( math.abs(w - e.h:GetWidth()) > 0.5 ) then e.h:SetWidth(w); end
        end
    end
end);

function HDG.Hide(...)
    for i = 1, select("#", ...) do
        local f = getglobal((select(i, ...)));
        if ( f ) then f:Hide(); end
    end
end

-- Info o class podle souboru class ("WARRIOR"...).
function HDG.ClassInfo(file)
    return HDG.CLASS[strupper(file or "")];
end

-- Ztmaveni pod aktivnim oknem: okno menu (panel ve vrstve DIALOG) dostane pod sebe pres celou
-- obrazovku lehce pruhlednou cernou plochu, aby vystoupilo z pozadi. Plocha lezi o vrstvu niz
-- nez okno, je videt jen s nim (hlida ji OnUpdate, okna si skripty OnShow nastavuji sama)
-- a nepousti kliknuti na menu pod sebou; s onOutside kliknuti mimo okno zavola tuto funkci
-- (zavreni okna). Volat az po SetFrameStrata okna.
local DIM_ALPHA = 0.7;
local DIM_STRATA = { DIALOG = "HIGH", FULLSCREEN_DIALOG = "FULLSCREEN" };
local dims = {};
function HDG.Dim(f, onOutside)
    local d = CreateFrame("Button", nil, f:GetParent());
    d:SetFrameStrata(DIM_STRATA[f:GetFrameStrata()] or "HIGH");
    d:SetAllPoints(GlueParent);
    d:EnableMouse(true);
    local t = d:CreateTexture(nil, "BACKGROUND");
    t:SetTexture(HDG.WHITE);
    t:SetVertexColor(0, 0, 0, DIM_ALPHA);
    t:SetAllPoints(d);
    -- Primo pod oknem plna cerna: panely jsou pruhledne a menu pod nimi je plne textu (changelog 64).
    local back = d:CreateTexture(nil, "ARTWORK");
    back:SetTexture(HDG.WHITE);
    back:SetVertexColor(0, 0, 0, 1);
    back:SetAllPoints(f);
    if ( onOutside ) then d:SetScript("OnClick", onOutside); end
    d:Hide();
    table.insert(dims, { f = f, d = d });
    return d;
end

local dimDriver = CreateFrame("Frame", "HdgDimDriver", GlueParent);
dimDriver:SetScript("OnUpdate", function()
    for _, e in pairs(dims) do
        if ( e.f:IsVisible() ) then
            if ( not e.d:IsShown() ) then e.d:Show(); end
        elseif ( e.d:IsShown() ) then
            e.d:Hide();
        end
    end
end);

-- Posuvnik seznamu, ktery se posouva po radcich (encyklopedie): uzky pruh u praveho okraje owner,
-- jezdec ukazuje, kde v seznamu jsme a kolik ho je; klik nebo tazeni v pruhu seznam posune
-- (bar.onJump(prvni radek)). bar.Set(prvni radek, radku na obrazovce, radku celkem) po kazdem
-- prekresleni; seznam, ktery se vejde cely, posuvnik nema.
function HDG.ScrollBar(owner)
    local bar = CreateFrame("Frame", nil, owner)
    bar:SetWidth(8)
    bar:SetPoint("TOPRIGHT", owner, "TOPRIGHT", -4, -4)
    bar:SetPoint("BOTTOMRIGHT", owner, "BOTTOMRIGHT", -4, 4)
    bar:SetFrameLevel(owner:GetFrameLevel() + 4)
    bar:EnableMouse(true)
    local track = bar:CreateTexture(nil, "BACKGROUND")
    track:SetTexture("Interface\\Buttons\\WHITE8X8")
    track:SetVertexColor(1, 1, 1, 0.07)
    track:SetAllPoints(bar)
    local thumb = bar:CreateTexture(nil, "ARTWORK")
    thumb:SetTexture("Interface\\Buttons\\WHITE8X8")
    thumb:SetVertexColor(0.55, 0.45, 0.27, 1)
    thumb:SetWidth(8)
    bar.rows, bar.total = 0, 0
    function bar.Set(offset, rows, total)
        bar.rows, bar.total = rows, total
        if total <= rows then
            bar:Hide()
            return
        end
        bar:Show()
        local h = bar:GetHeight()
        if not h or h <= 0 then h = owner:GetHeight() - 8 end
        local th = math.max(18, h * rows / total)
        thumb:SetHeight(th)
        thumb:ClearAllPoints()
        thumb:SetPoint("TOPLEFT", bar, "TOPLEFT", 0, -(h - th) * offset / (total - rows))
    end
    local function Jump()
        local top, bottom = bar:GetTop(), bar:GetBottom()
        if not top or not bottom or top <= bottom or bar.total <= bar.rows or not bar.onJump then
            return
        end
        local _, y = GetCursorPosition()
        y = y / bar:GetEffectiveScale()
        local frac = (top - y) / (top - bottom)
        if frac < 0 then frac = 0 elseif frac > 1 then frac = 1 end
        bar.onJump(math.floor(frac * (bar.total - bar.rows) + 0.5))
    end
    bar:SetScript("OnMouseDown", function() bar.drag = true; Jump() end)
    bar:SetScript("OnMouseUp", function() bar.drag = nil end)
    bar:SetScript("OnHide", function() bar.drag = nil end)
    bar:SetScript("OnUpdate", function()
        if not bar.drag then return end
        if IsMouseButtonDown and not IsMouseButtonDown("LeftButton") then
            bar.drag = nil
            return
        end
        Jump()
    end)
    bar:Hide()
    return bar
end
