-- Hero Defense: vzhled UI ve stylu karet Azeroth Survivors (benilla-app hero_defense/cards.rs).
-- Tmavy panel s ostrymi rohy a jemnym prechodem shora dolu, zare v barve akcentu nahore,
-- tenky zlaty ram a mekky stin; nadpis na stitku nad horni hranou; tlacitka jako male
-- panely (pod mysi se rozsviti). Textury vyrabi core/tools/ui/gen_skin.js (addon/HeroDefense/Skin).
-- Vse se kresli z 9 dilu (rohy, hrany, stred), takze se nic nedeformuje pri zadne velikosti.
-- Nacita se prvni (.toc): ostatni soubory volaji HeroDefense_Skin, HeroDefense_SkinTitle,
-- HeroDefense_SkinButton a HeroDefense_SkinClose.

local DIR = "Interface\\AddOns\\HeroDefense\\Skin\\"

local GOLD = { 1, 0.82, 0 }
-- Tlumene barvy: ram matne zlaty, telo skoro neutralni tmave (jen nadech akcentu), zare slaba.
local RING = { 0.55, 0.45, 0.27, 0.9 }
local RING_HOVER = { 0.85, 0.7, 0.4, 1 }
local RING_OFF = { 0.3, 0.29, 0.27, 0.9 }
local GLOW_ALPHA = 0.07

-- Barvy tela panelu: nahore jen nadech barvy akcentu, dole skoro cerna (jako licni strana karty).
local function BodyColors(accent)
    local a = accent or GOLD
    return { 0.05 + a[1] * 0.03, 0.045 + a[2] * 0.03, 0.04 + a[3] * 0.03, 0.9 },
        { 0.02, 0.018, 0.016, 0.9 }
end

local BUTTON_TOP, BUTTON_BOTTOM = { 0.13, 0.1, 0.055, 0.95 }, { 0.05, 0.04, 0.025, 0.95 }
local HOVER_TOP, HOVER_BOTTOM = { 0.22, 0.17, 0.085, 0.97 }, { 0.09, 0.07, 0.035, 0.97 }
local OFF_TOP, OFF_BOTTOM = { 0.08, 0.08, 0.075, 0.9 }, { 0.04, 0.04, 0.04, 0.9 }
local TAB_TOP, TAB_BOTTOM = { 0.14, 0.11, 0.06, 0.96 }, { 0.06, 0.05, 0.03, 0.96 }

local PIECES = { "tl", "t", "tr", "l", "c", "r", "bl", "b", "br" }

-- 9 dilu textury tex (texSize px, rez cut px) na f ve vrstve layer; rohy velke draw px, o outset
-- px vne obdelniku rel (vychozi f).
local function Slice(f, layer, tex, texSize, cut, draw, outset, rel)
    rel = rel or f
    outset = outset or 0
    local c = cut / texSize
    local p = {}
    local function T(l, r, t, b)
        local x = f:CreateTexture(nil, layer)
        x:SetTexture(DIR .. tex)
        x:SetTexCoord(l, r, t, b)
        return x
    end
    p.tl = T(0, c, 0, c)
    p.tr = T(1 - c, 1, 0, c)
    p.bl = T(0, c, 1 - c, 1)
    p.br = T(1 - c, 1, 1 - c, 1)
    for _, k in pairs({ "tl", "tr", "bl", "br" }) do
        p[k]:SetWidth(draw)
        p[k]:SetHeight(draw)
    end
    p.tl:SetPoint("TOPLEFT", rel, "TOPLEFT", -outset, outset)
    p.tr:SetPoint("TOPRIGHT", rel, "TOPRIGHT", outset, outset)
    p.bl:SetPoint("BOTTOMLEFT", rel, "BOTTOMLEFT", -outset, -outset)
    p.br:SetPoint("BOTTOMRIGHT", rel, "BOTTOMRIGHT", outset, -outset)
    p.t = T(c, 1 - c, 0, c)
    p.t:SetPoint("TOPLEFT", p.tl, "TOPRIGHT")
    p.t:SetPoint("BOTTOMRIGHT", p.tr, "BOTTOMLEFT")
    p.b = T(c, 1 - c, 1 - c, 1)
    p.b:SetPoint("TOPLEFT", p.bl, "TOPRIGHT")
    p.b:SetPoint("BOTTOMRIGHT", p.br, "BOTTOMLEFT")
    p.l = T(0, c, c, 1 - c)
    p.l:SetPoint("TOPLEFT", p.tl, "BOTTOMLEFT")
    p.l:SetPoint("BOTTOMRIGHT", p.bl, "TOPRIGHT")
    p.r = T(1 - c, 1, c, 1 - c)
    p.r:SetPoint("TOPLEFT", p.tr, "BOTTOMLEFT")
    p.r:SetPoint("BOTTOMRIGHT", p.br, "TOPRIGHT")
    p.c = T(c, 1 - c, c, 1 - c)
    p.c:SetPoint("TOPLEFT", p.tl, "BOTTOMRIGHT")
    p.c:SetPoint("BOTTOMRIGHT", p.br, "TOPLEFT")
    return p
end

local function Color(p, c)
    for _, k in pairs(PIECES) do
        p[k]:SetVertexColor(c[1], c[2], c[3], c[4] or 1)
    end
end

-- Svisly prechod: horni rada barva top, dolni bottom, prostredni rada plynule mezi nimi.
local function Gradient(p, top, bottom)
    for _, k in pairs({ "tl", "t", "tr" }) do
        p[k]:SetVertexColor(top[1], top[2], top[3], top[4])
    end
    for _, k in pairs({ "bl", "b", "br" }) do
        p[k]:SetVertexColor(bottom[1], bottom[2], bottom[3], bottom[4])
    end
    for _, k in pairs({ "l", "c", "r" }) do
        p[k]:SetGradientAlpha("VERTICAL", bottom[1], bottom[2], bottom[3], bottom[4], top[1], top[2], top[3], top[4])
    end
end

local glows = {}    -- zare panelu (vyska podle vysky panelu)
local tabs = {}     -- stitky nadpisu (sirka podle textu)
local buttons = {}  -- tlacitka (stav: normalni, pod mysi, vypnute)

local function GlowHeight(f)
    return math.max(24, math.min((f:GetHeight() or 0) * 0.7, 120))
end

-- Panel: opts.accent = barva {r, g, b} (zare a nadech tela, vychozi zlata), opts.shadow = false bez
-- stinu, opts.glow = false bez zare, opts.rel = oblast (textura nebo ramec), na kterou se panel
-- kresli misto celeho f (okna WoW maji v ramu pruhledne okraje).
function HeroDefense_Skin(f, opts)
    opts = opts or {}
    local rel = opts.rel or f
    if f.SetBackdrop then f:SetBackdrop(nil) end
    local skin = {}
    if opts.shadow ~= false then
        skin.shadow = Slice(f, "BACKGROUND", "Shadow.tga", 64, 28, 28, 16, rel)
        Color(skin.shadow, { 0, 0, 0, 0.55 })
    end
    skin.body = Slice(f, "BACKGROUND", "Body.tga", 32, 12, 12, 0, rel)
    local top, bottom = BodyColors(opts.accent)
    Gradient(skin.body, top, bottom)
    if opts.glow ~= false then
        local a = opts.accent or GOLD
        local g = f:CreateTexture(nil, "BORDER")
        g:SetTexture(DIR .. "Glow.tga")
        g:SetBlendMode("ADD")
        g:SetVertexColor(a[1], a[2] * 0.85, a[3] * 0.6, GLOW_ALPHA)
        g:SetPoint("TOPLEFT", rel, "TOPLEFT", 4, -2)
        g:SetPoint("TOPRIGHT", rel, "TOPRIGHT", -4, -2)
        g:SetHeight(GlowHeight(rel))
        skin.glow = g
        table.insert(glows, { f = rel, g = g })
    end
    skin.ring = Slice(f, "BORDER", "Ring.tga", 32, 12, 12, 0, rel)
    Color(skin.ring, opts.ring or RING)
    f.hdSkin = skin
    return skin
end

-- Nadpis na stitku pres horni hranu panelu (13 px nad ni). Sirka podle textu. rel = oblast panelu
-- (jako opts.rel u HeroDefense_Skin), vychozi f.
HD_SKIN_HEADER = 13
function HeroDefense_SkinTitle(f, title, rel)
    local holder = f:CreateTexture(nil, "ARTWORK")
    holder:SetWidth(120)
    holder:SetHeight(24)
    holder:SetPoint("TOP", rel or f, "TOP", 0, HD_SKIN_HEADER)
    local body = Slice(f, "ARTWORK", "Body.tga", 32, 12, 9, 0, holder)
    Gradient(body, TAB_TOP, TAB_BOTTOM)
    local ring = Slice(f, "ARTWORK", "Ring.tga", 32, 12, 9, 0, holder)
    Color(ring, RING)
    title:SetFontObject(GameFontNormal)
    -- Nadpis nad zahlavi: ve 3.3.5a je nadpis obchodu (MerchantNameText) ve vrstve BORDER, zahlavi
    -- (ARTWORK) ho prekrylo a okno obchodu melo prazdny nadpis (zkouska 29. 11. 2026).
    title:SetDrawLayer("OVERLAY")
    title:ClearAllPoints()
    title:SetPoint("CENTER", holder, "CENTER", 0, 0)
    table.insert(tabs, { holder = holder, title = title })
end

-- Tlacitko (UIPanelButtonTemplate): misto textur sablony maly panel, pod mysi se rozsviti.
function HeroDefense_SkinButton(b)
    if b.hdButton then return end
    for _, get in pairs({ "GetNormalTexture", "GetPushedTexture", "GetDisabledTexture", "GetHighlightTexture" }) do
        local t = b[get] and b[get](b)
        if t then
            t:SetTexture(nil)
            t:SetAlpha(0)
        end
    end
    local n = b:GetName()
    if n then
        for _, s in pairs({ "Left", "Middle", "Right" }) do
            local t = getglobal(n .. s)
            if t then t:Hide() end
        end
    end
    b.hdButton = {
        body = Slice(b, "BACKGROUND", "Body.tga", 32, 12, 7, 0),
        ring = Slice(b, "BORDER", "Ring.tga", 32, 12, 7, 0),
    }
    b.hdState = nil
    table.insert(buttons, b)
end

-- Zalozka okna WoW (PanelTemplates): vybrana zalozka je vypnute tlacitko, kresli se rozsvicena.
function HeroDefense_SkinTab(b)
    local n = b:GetName()
    if n then
        for _, s in pairs({ "Left", "Middle", "Right", "LeftDisabled", "MiddleDisabled", "RightDisabled" }) do
            local t = getglobal(n .. s)
            if t then t:SetAlpha(0) end
        end
    end
    HeroDefense_SkinButton(b)
    b.hdTab = true
end

-- Zaviraci krizek (UIPanelCloseButton): male ctvercove tlacitko s X.
function HeroDefense_SkinClose(b)
    HeroDefense_SkinButton(b)
    b:SetWidth(20)
    b:SetHeight(20)
    local x = b:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    x:SetPoint("CENTER", b, "CENTER", 0, 1)
    x:SetText("x")
    b.hdX = x
end

local function Paint(b, state)
    local s = b.hdButton
    if state == "off" and b.hdTab then
        Gradient(s.body, HOVER_TOP, HOVER_BOTTOM)
        Color(s.ring, RING_HOVER)
    elseif state == "off" then
        Gradient(s.body, OFF_TOP, OFF_BOTTOM)
        Color(s.ring, RING_OFF)
    elseif state == "hover" then
        Gradient(s.body, HOVER_TOP, HOVER_BOTTOM)
        Color(s.ring, RING_HOVER)
    else
        Gradient(s.body, BUTTON_TOP, BUTTON_BOTTOM)
        Color(s.ring, RING)
    end
    if b.hdX then
        if state == "hover" then b.hdX:SetTextColor(1, 1, 1) else b.hdX:SetTextColor(GOLD[1], GOLD[2], GOLD[3]) end
    end
    b.hdState = state
end

-- Mys nad tlacitkem. Kdyz klient vi, ktery ramec mys prave ma (GetMouseFocus), rozsviti se tlacitko jen
-- tehdy, kdyz kliknuti opravdu dostane: tlacitko prekryte jinym ramcem driv svitilo a nereagovalo
-- (changelog 108).
local function Over(f)
    local l, r, t, bt = f:GetLeft(), f:GetRight(), f:GetTop(), f:GetBottom()
    if not l then return false end
    local x, y = GetCursorPosition()
    local s = f:GetEffectiveScale()
    x, y = x / s, y / s
    if not (x >= l and x <= r and y >= bt and y <= t) then return false end
    local focus = GetMouseFocus and GetMouseFocus()
    return not focus or focus == f
end

-- Stav tlacitek kazdy snimek (tlacitkum se pozdeji nastavuji vlastni OnEnter/OnLeave, proto ne
-- pres skripty), stitky a zare jednou za 0,2 s.
local driver = CreateFrame("Frame", "HeroDefenseSkinDriver", UIParent)
local slow = 0
driver:SetScript("OnUpdate", function()
    for _, b in pairs(buttons) do
        if b:IsVisible() then
            local state
            if b.IsEnabled and not b:IsEnabled() then
                state = "off"
            elseif Over(b) then
                state = "hover"
            else
                state = "on"
            end
            if state ~= b.hdState then Paint(b, state) end
        end
    end
    slow = slow + arg1
    if slow < 0.2 then return end
    slow = 0
    for _, t in pairs(tabs) do
        local w = math.max(90, (t.title:GetStringWidth() or 0) + 40)
        if math.abs(w - (t.holder:GetWidth() or 0)) > 0.5 then t.holder:SetWidth(w) end
    end
    for _, g in pairs(glows) do
        local h = GlowHeight(g.f)
        if math.abs(h - (g.g:GetHeight() or 0)) > 0.5 then g.g:SetHeight(h) end
    end
end)

-- Posuvnik seznamu, ktery se posouva po radcich (encyklopedie): uzky pruh u praveho okraje owner,
-- jezdec ukazuje, kde v seznamu jsme a kolik ho je; klik nebo tazeni v pruhu seznam posune
-- (bar.onJump(prvni radek)). bar.Set(prvni radek, radku na obrazovce, radku celkem) po kazdem
-- prekresleni; seznam, ktery se vejde cely, posuvnik nema.
function HeroDefense_ScrollBar(owner)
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
