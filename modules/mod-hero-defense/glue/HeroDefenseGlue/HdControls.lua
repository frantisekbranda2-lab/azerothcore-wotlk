-- Argent Stand: ovladaci prvky oken WoW v nasem vzhledu. Zaskrtavatka, posuvniky, rolovaci listy,
-- rozbalovaci pole, textova pole a male sipky dostanou plochy tmavy podklad s matne zlatym ramem
-- (jako tlacitka a panely) misto obrazku z WoW. Logika prvku zustava z WoW, meni se jen kresba.
--
-- HeroDefense_SkinControls(okno) projde okno i s detmi a predela vse, co pozna podle textur sablon
-- WoW; jde volat opakovane (prvky vznikle pozdeji se doplni).
--
-- STEJNY SOUBOR je v addonu: addon/HeroDefense/SkinControls.lua (menu nema pristup ke kodu
-- addonu). Zmeny delat v obou. V menu ho vola HdOptions.lua. Kresli jen plnymi plochami, zadny
-- obrazek nepotrebuje (zaskrtnuti je zlaty ctverecek, sipka trojuhelnik z prouzku).

local WHITE = "Interface\\Buttons\\WHITE8X8"
local EDGE = { 0.55, 0.45, 0.27, 0.9 }
local EDGE_HI = { 0.85, 0.7, 0.4, 1 }
local FILL = { 0.03, 0.028, 0.025, 0.95 }
local GOLD = { 1, 0.82, 0, 1 }
local GREY = { 0.5, 0.5, 0.5, 1 }

local function Path(t)
    local p = t and t.GetTexture and t:GetTexture()
    if type(p) == "string" then return p end
    return ""
end

local function Solid(f, layer, c)
    local t = f:CreateTexture(nil, layer)
    t:SetTexture(WHITE)
    t:SetVertexColor(c[1], c[2], c[3], c[4])
    return t
end

-- Plocha s ramem 1 px: okraj (l, t, r, b) od hran f dovnitr, zaporny ven. Vraci ram a vypln.
local function Plate(f, l, t, r, b)
    local edge = Solid(f, "BACKGROUND", EDGE)
    edge:SetPoint("TOPLEFT", f, "TOPLEFT", l, -t)
    edge:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -r, b)
    local fill = Solid(f, "BORDER", FILL)
    fill:SetPoint("TOPLEFT", edge, "TOPLEFT", 1, -1)
    fill:SetPoint("BOTTOMRIGHT", edge, "BOTTOMRIGHT", -1, 1)
    return edge, fill
end

-- Obrazky stavu tlacitka pryc.
local function Clear(b)
    for _, get in pairs({ "GetNormalTexture", "GetPushedTexture", "GetDisabledTexture", "GetHighlightTexture" }) do
        local t = b[get] and b[get](b)
        if t then
            t:SetTexture(nil)
            t:SetAlpha(0)
        end
    end
end

-- Rozsviceni pod mysi pres oblast rel.
local function Highlight(b, rel)
    b:SetHighlightTexture(WHITE)
    local h = b:GetHighlightTexture()
    if not h then return end
    h:SetAlpha(1)
    h:SetVertexColor(1, 0.85, 0.5, 0.15)
    h:SetBlendMode("ADD")
    h:ClearAllPoints()
    h:SetPoint("TOPLEFT", rel, "TOPLEFT", 0, 0)
    h:SetPoint("BOTTOMRIGHT", rel, "BOTTOMRIGHT", 0, 0)
end

-- Sipka slozena z plnych prouzku (zadny obrazek): trojuhelnik spickou ve smeru turn.
local function Arrow(b, turn, size)
    local rows = math.floor(size / 2)
    for i = 0, rows - 1 do
        local a = Solid(b, "OVERLAY", EDGE_HI)
        local len = (rows - i) * 2
        local off = i - (rows - 1) / 2
        if turn == "up" or turn == "down" then
            a:SetWidth(len)
            a:SetHeight(1.5)
            a:SetPoint("CENTER", b, "CENTER", 0, turn == "up" and off or -off)
        else
            a:SetWidth(1.5)
            a:SetHeight(len)
            a:SetPoint("CENTER", b, "CENTER", turn == "right" and off or -off, 0)
        end
    end
end

local function SkinCheck(c)
    Clear(c)
    local edge = Solid(c, "BACKGROUND", EDGE)
    edge:SetWidth(16)
    edge:SetHeight(16)
    edge:SetPoint("CENTER", c, "CENTER", 0, 0)
    local fill = Solid(c, "BORDER", FILL)
    fill:SetPoint("TOPLEFT", edge, "TOPLEFT", 1, -1)
    fill:SetPoint("BOTTOMRIGHT", edge, "BOTTOMRIGHT", -1, 1)
    local function Mark(set, get, color)
        if not c[set] then return end
        c[set](c, WHITE)
        local t = c[get] and c[get](c)
        if not t then return end
        t:SetAlpha(1)
        t:SetVertexColor(color[1], color[2], color[3], 1)
        t:ClearAllPoints()
        t:SetPoint("CENTER", edge, "CENTER", 0, 0)
        t:SetWidth(8)
        t:SetHeight(8)
    end
    Mark("SetCheckedTexture", "GetCheckedTexture", GOLD)
    Mark("SetDisabledCheckedTexture", "GetDisabledCheckedTexture", GREY)
    Highlight(c, edge)
end

local function Vertical(s)
    return s.GetOrientation and s:GetOrientation() == "VERTICAL"
end

-- Posuvnik: tenka draha a zlaty jezdec.
local function SkinSlider(s)
    if s.SetBackdrop then s:SetBackdrop(nil) end
    local edge = Solid(s, "BACKGROUND", EDGE)
    local fill = Solid(s, "BORDER", FILL)
    if Vertical(s) then
        edge:SetWidth(6)
        edge:SetPoint("TOP", s, "TOP", 0, 0)
        edge:SetPoint("BOTTOM", s, "BOTTOM", 0, 0)
    else
        edge:SetHeight(6)
        edge:SetPoint("LEFT", s, "LEFT", 0, 0)
        edge:SetPoint("RIGHT", s, "RIGHT", 0, 0)
    end
    fill:SetPoint("TOPLEFT", edge, "TOPLEFT", 1, -1)
    fill:SetPoint("BOTTOMRIGHT", edge, "BOTTOMRIGHT", -1, 1)
    s:SetThumbTexture(WHITE)
    local th = s:GetThumbTexture()
    if th then
        th:SetAlpha(1)
        th:SetVertexColor(EDGE_HI[1], EDGE_HI[2], EDGE_HI[3], 1)
        if Vertical(s) then
            th:SetWidth(16)
            th:SetHeight(8)
        else
            th:SetWidth(8)
            th:SetHeight(16)
        end
    end
end

local function ArrowButton(b, turn, size)
    if not b or b.hdControl then return end
    b.hdControl = true
    Clear(b)
    local edge = Plate(b, 1, 1, 1, 1)
    Arrow(b, turn, size)
    Highlight(b, edge)
end

-- Rolovaci lista: tmava draha, jezdec v barve ramu, tlacitka se sipkou.
local function SkinScrollBar(s, name)
    local track = Solid(s, "BACKGROUND", { 0, 0, 0, 0.35 })
    track:SetWidth(8)
    track:SetPoint("TOP", s, "TOP", 0, 0)
    track:SetPoint("BOTTOM", s, "BOTTOM", 0, 0)
    s:SetThumbTexture(WHITE)
    local th = s:GetThumbTexture()
    if th then
        th:SetAlpha(1)
        th:SetVertexColor(EDGE[1], EDGE[2], EDGE[3], 1)
        th:SetWidth(8)
        th:SetHeight(22)
    end
    if name then
        ArrowButton(getglobal(name .. "ScrollUpButton"), "up", 10)
        ArrowButton(getglobal(name .. "ScrollDownButton"), "down", 10)
    end
end

-- Rozbalovaci pole (UIDropDownMenuTemplate): viditelny ramecek je uvnitr ramce s okraji.
local function SkinDropDown(d, name)
    for _, s in pairs({ "Left", "Middle", "Right" }) do
        local t = getglobal(name .. s)
        if t then t:SetAlpha(0) end
    end
    Plate(d, 17, 3, 17, 7)
    local b = getglobal(name .. "Button")
    if b and not b.hdControl then
        b.hdControl = true
        Clear(b)
        Arrow(b, "down", 12)
        Highlight(b, b)
    end
end

-- Textove pole (InputBoxTemplate).
local function SkinEdit(e, name)
    for _, s in pairs({ "Left", "Middle", "Mid", "Right" }) do
        local t = getglobal(name .. s)
        if t then t:SetAlpha(0) end
    end
    Plate(e, -5, 0, 0, 0)
end

-- Sipky otaceni hrdiny (vyber a tvorba hrdiny): puvodni zlute kulate -> nase ctvercove.
function HeroDefense_SkinArrows(left, right)
    local l, r = getglobal(left), getglobal(right)
    if not l or not r then return end
    ArrowButton(l, "left", 12)
    ArrowButton(r, "right", 12)
    -- Puvodni tlacitka jsou velka s malym obrazkem uprostred: nase jsou mensi ctverce vedle sebe.
    for _, b in pairs({ l, r }) do
        b:SetWidth(30)
        b:SetHeight(30)
    end
    local parent = l:GetParent()
    l:ClearAllPoints()
    l:SetPoint("BOTTOMRIGHT", parent, "BOTTOM", -3, 12)
    r:ClearAllPoints()
    r:SetPoint("BOTTOMLEFT", parent, "BOTTOM", 3, 12)
end

function HeroDefense_SkinControls(f)
    local kids = { f:GetChildren() }
    for _, c in pairs(kids) do
        if not c.hdControl then
            local t = c:GetObjectType()
            local n = c:GetName()
            if t == "CheckButton" then
                if string.find(Path(c.GetNormalTexture and c:GetNormalTexture()), "CheckBox") then
                    c.hdControl = true
                    SkinCheck(c)
                end
            elseif t == "Slider" then
                local thumb = Path(c.GetThumbTexture and c:GetThumbTexture())
                if (n and getglobal(n .. "ScrollUpButton")) or string.find(thumb, "ScrollBar") then
                    c.hdControl = true
                    SkinScrollBar(c, n)
                elseif string.find(thumb, "SliderBar") then
                    c.hdControl = true
                    SkinSlider(c)
                end
            elseif t == "EditBox" then
                if n and string.find(Path(getglobal(n .. "Left")), "Common%-Input") then
                    c.hdControl = true
                    SkinEdit(c, n)
                end
            elseif t == "Button" then
                local _, _, turn = string.find(Path(c.GetNormalTexture and c:GetNormalTexture()), "Arrow%-(%a+)%-Up$")
                if turn then ArrowButton(c, string.lower(turn), 10) end
            elseif t == "Frame" then
                if n and string.find(Path(getglobal(n .. "Left")), "LabelFrame") then
                    c.hdControl = true
                    SkinDropDown(c, n)
                end
            end
        end
        HeroDefense_SkinControls(c)
    end
end
