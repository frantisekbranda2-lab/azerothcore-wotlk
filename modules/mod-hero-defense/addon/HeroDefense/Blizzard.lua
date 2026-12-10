-- Hero Defense: okna WoW ve vzhledu UI Hero Defense (Skin.lua).
--
-- Kazdemu oknu se schova puvodni grafika (ram backdropu, obrazkovy podklad, banner nadpisu, kulaty
-- portret) a misto ni se nakresli panel jako nase okna: na celou plochu okna (okna s backdropem),
-- na pevnou oblast (okna 384 x 512 s pruhlednymi okraji: kniha kouzel, obchod, rozhovor) nebo na
-- oblast podle obsahu (batoh, loot, nastaveni rozhrani; prepocitava se). Nadpis jde na stitek,
-- krizek do rohu, tlacitka sablony UIPanelButtonTemplate a zalozky dostanou nas styl, ovladaci
-- prvky (zaskrtavatka, posuvniky, rolovaci listy, rozbalovaci pole) take (SkinControls.lua). Sloty
-- predmetu zustavaji z WoW. Logika oken je porad z WoW.
-- Okna nactena az na pozadani (klavesy, makra) se predelaji pri ADDON_LOADED.

-- Grafika oken, ktera se schova (cesta textury obsahuje nektery z textu).
local ART = {
    "DialogFrame\\UI%-DialogBox", "Tooltips\\UI%-Tooltip", "ContainerFrame\\UI%-Bag", "Spellbook\\UI%-Spellbook",
    "Spellbook\\Spellbook%-Icon", "MerchantFrame\\UI%-", "LootFrame\\UI%-LootPanel", "TargetingFrame\\TargetDead",
    "QuestFrame\\UI%-Quest", "OptionsFrame\\UIOptionsFrame", "KeyBindingFrame\\", "MacroFrame\\",
    "PaperDollInfoFrame\\", "HelpFrame\\", "BankFrame\\", "MoneyFrame\\UI%-MoneyFrame", "TradeFrame\\UI%-TradeFrame%-[TB]o",
    "ReadyCheckFrame",
}

local function IsArt(path)
    if not path then return false end
    for _, p in pairs(ART) do
        if string.find(path, p) then return true end
    end
    return false
end

-- Schova grafiku okna (jeho vlastni textury; deti zustanou). Alfa 0: kod WoW textury jinak
-- znovu ukazuje (portret, zalozky obchodu).
local function HideArt(f, extra)
    if f.SetBackdrop and f.GetBackdrop and f:GetBackdrop() then f:SetBackdrop(nil) end
    local regions = { f:GetRegions() }
    for _, r in pairs(regions) do
        if r:GetObjectType() == "Texture" then
            local n = r:GetName() or ""
            if IsArt(r:GetTexture()) or string.find(n, "Portrait") or (extra and extra[n]) then
                r:SetAlpha(0)
            end
        end
    end
end

-- Tlacitka a zalozky v okne (i hloubeji): sablona UIPanelButtonTemplate, krizek, zalozky.
local function SkinButtons(f, skipClose, lists)
    local kids = { f:GetChildren() }
    for _, c in pairs(kids) do
        local t = c:GetObjectType()
        if t == "Button" then
            local n = c:GetName()
            local mid = n and getglobal(n .. "Middle")
            local midTex = mid and mid.GetTexture and mid:GetTexture() or ""
            local nt = c.GetNormalTexture and c:GetNormalTexture()
            local path = nt and nt:GetTexture() or ""
            if string.find(midTex, "Tab") or string.find(path, "Tab") then
                HeroDefense_SkinTab(c)
            elseif string.find(path, "UI%-Panel%-Button") or string.find(path, "UI%-DialogBox%-Button") then
                HeroDefense_SkinButton(c)
            elseif string.find(path, "UI%-Panel%-MinimizeButton") and c ~= skipClose and not c.hdButton then
                HeroDefense_SkinClose(c)
            elseif lists and not c.hdTint then
                -- Radek seznamu kategorii nastaveni: modre zvyrazneni WoW do zlata.
                local h = c.GetHighlightTexture and c:GetHighlightTexture()
                local hp = h and h:GetTexture()
                if type(hp) == "string" and string.find(hp, "Highlight") then
                    c.hdTint = true
                    h:SetVertexColor(0.85, 0.6, 0.25)
                end
            end
        end
        SkinButtons(c, skipClose, lists)
    end
end

-- Vnitrni ramecky (skupiny v nastaveni: backdrop s ramem tooltipu) jako tmave vnitrni panely.
-- Ve 3.3.5a maji seznamy kategorii nastaveni ram tooltipu jako vlastni textury (ne backdrop).
local function TooltipRing(c)
    local bd = c.GetBackdrop and c:GetBackdrop()
    if type(bd) == "table" and bd.edgeFile and string.find(bd.edgeFile, "Tooltip") then return true end
    local regions = { c:GetRegions() }
    for _, r in pairs(regions) do
        if r:GetObjectType() == "Texture" then
            local p = r:GetTexture()
            if type(p) == "string" and string.find(p, "UI%-Tooltip%-Border") then return true end
        end
    end
    return false
end

local function SkinBoxes(f)
    local kids = { f:GetChildren() }
    for _, c in pairs(kids) do
        if not c.hdSkin and not c.hdBlizzard and TooltipRing(c) then
            HideArt(c)
            HeroDefense_Skin(c, { shadow = false, glow = false })
        end
        SkinBoxes(c)
    end
end

-- Oblast panelu: textura bez obrazku, na kterou se skin kotvi.
local function Area(f, l, t, r, b)
    local a = f:CreateTexture(nil, "BACKGROUND")
    a:SetPoint("TOPLEFT", f, "TOPLEFT", l, -t)
    a:SetPoint("BOTTOMRIGHT", f, "BOTTOMRIGHT", -r, b)
    return a
end

local fits = {}     -- okna s oblasti podle obsahu
local windows = {}  -- predelana okna: dokud jsou videt, doplnuji se prvky vznikle pozdeji

-- Oblast podle obsahu: obdelnik pres vybrane deti (i skryte, maji polohu) + okraj.
local function Fit(e)
    local f = e.f
    local fl, ft = f:GetLeft(), f:GetTop()
    if not fl then return end
    local l, r, t, b
    for _, name in pairs(e.parts()) do
        local c = getglobal(name)
        if c and c:GetLeft() and (c:IsShown() or e.hidden) then
            l = math.min(l or c:GetLeft(), c:GetLeft())
            r = math.max(r or c:GetRight(), c:GetRight())
            t = math.max(t or c:GetTop(), c:GetTop())
            b = math.min(b or c:GetBottom(), c:GetBottom())
        end
    end
    if not l then return end
    local p = e.pad
    local x1, y1 = l - fl - p[1], t - ft + p[3]
    local x2, y2 = r - fl + p[2], b - ft - p[4]
    local key = math.floor(x1) .. "," .. math.floor(y1) .. "," .. math.floor(x2) .. "," .. math.floor(y2)
    if key == e.key then return end
    e.key = key
    e.area:ClearAllPoints()
    e.area:SetPoint("TOPLEFT", f, "TOPLEFT", x1, y1)
    e.area:SetPoint("BOTTOMRIGHT", f, "TOPLEFT", x2, y2)
end

-- Predela okno. spec: insets {l, t, r, b} pevne oblasti, nebo parts (funkce vracejici jmena deti)
-- a pad {l, r, t, b} pro oblast podle obsahu; title = nadpis (jmeno FontStringu nebo funkce);
-- close = jmeno krizku (presune se do rohu oblasti); hide = dalsi textury ke schovani podle jmena;
-- sweep = dalsi deti, kterym se schova grafika; glow = false bez zare.
local function SkinWindow(name, spec)
    local f = getglobal(name)
    if not f or f.hdBlizzard then return end
    f.hdBlizzard = true
    spec = spec or {}
    HideArt(f, spec.hide)
    if spec.sweep then
        for _, s in pairs(spec.sweep) do
            local c = getglobal(s)
            if c then HideArt(c, spec.hide) end
        end
    end
    local area
    if spec.parts then
        area = Area(f, 0, 0, 0, 0)
        local e = { f = f, area = area, parts = spec.parts, pad = spec.pad or { 12, 12, 12, 12 }, hidden = spec.hidden }
        table.insert(fits, e)
        Fit(e)
        -- Prepocet oblasti hned (Frames.lua pred otevrenim batohu, jinak az do 0,2 s po zobrazeni).
        f.hdFit = function() Fit(e) end
    elseif spec.insets then
        local i = spec.insets
        area = Area(f, i[1], i[2], i[3], i[4])
    end
    f.hdArea = area     -- viditelna oblast okna (Frames.lua podle ni rozmistuje batoh)
    HeroDefense_Skin(f, { rel = area, glow = spec.glow, shadow = spec.shadow })
    local title = spec.title
    if type(title) == "function" then title = title(f) elseif type(title) == "string" then title = getglobal(title) end
    if title then HeroDefense_SkinTitle(f, title, area) end
    local close = spec.close and getglobal(spec.close)
    if close then
        HeroDefense_SkinClose(close)
        if spec.moveClose ~= false then
            close:ClearAllPoints()
            close:SetPoint("TOPRIGHT", area or f, "TOPRIGHT", -6, -6)
        end
    end
    SkinButtons(f, close, spec.lists)
    SkinBoxes(f)
    HeroDefense_SkinControls(f)
    table.insert(windows, { f = f, close = close, lists = spec.lists })
end

-- Plovouci nabidka nebo bublina: jen panel bez zare (ram a podklad tooltipu pryc).
local function Flat(name)
    local f = getglobal(name)
    if not f or f.hdBlizzard then return end
    f.hdBlizzard = true
    HideArt(f)
    HeroDefense_Skin(f, { glow = false })
end

-- Nadpis pod bannerem dialogu (FontString kotveny k texture <jmeno>Header).
local function HeaderTitle(f)
    local header = getglobal(f:GetName() .. "Header")
    local regions = { f:GetRegions() }
    for _, r in pairs(regions) do
        if r:GetObjectType() == "FontString" then
            local _, rel = r:GetPoint(1)
            if rel and rel == header then return r end
        end
    end
end

-- Okna 384 x 512 (kniha kouzel, obchod, rozhovor): viditelna cast podkladu.
local PANEL = { 12, 12, 32, 76 }

local function Range(prefix, n)
    local t = {}
    for i = 1, n do table.insert(t, prefix .. i) end
    return t
end

-- Dialogy s backdropem: cele okno, nadpis z banneru.
local function Dialog(name, extra)
    local spec = { title = HeaderTitle }
    if extra then for k, v in pairs(extra) do spec[k] = v end end
    SkinWindow(name, spec)
end

-- Napisy puvodnich oken cesky: nabidka Esc, batoh, tlacitka spodni listy, kniha kouzel.
local MENU_TEXT = {
    GameMenuButtonOptions = "Obraz", GameMenuButtonSoundOptions = "Zvuk", GameMenuButtonUIOptions = "Rozhrani",
    GameMenuButtonKeybindings = "Klavesy", GameMenuButtonMacros = "Makra", GameMenuButtonLogout = "Odhlasit",
    GameMenuButtonQuit = "Ukoncit hru", GameMenuButtonContinue = "Zpet do hry", GameMenuButtonHelp = "Napoveda",
}
local function Czech()
    for name, text in pairs(MENU_TEXT) do
        local b = getglobal(name)
        if b and b.SetText then b:SetText(text) end
    end
    -- Nabidka Esc podle napisu (nazvy tlacitek se mezi klienty lisi) a jeji nadpis.
    local byText = { Video = "Obraz", Sound = "Zvuk", Interface = "Rozhrani", ["Key Bindings"] = "Klavesy",
                     Macros = "Makra", Logout = "Odhlasit", ["Log Out"] = "Odhlasit", ["Exit Game"] = "Ukoncit hru",
                     ["Return to Game"] = "Zpet do hry", Help = "Napoveda" }
    local function MenuTexts()
        for _, c in pairs({ GameMenuFrame:GetChildren() }) do
            local t = c.GetText and c:GetText()
            if t and byText[t] then c:SetText(byText[t]) end
        end
        for _, r in pairs({ GameMenuFrame:GetRegions() }) do
            if r:GetObjectType() == "FontString" then
                local t = r:GetText()
                if t == "Options" or t == "Main Menu" or t == "Game Menu" then r:SetText("Menu hry") end
            end
        end
    end
    if GameMenuFrame then
        MenuTexts()
        -- Nektere napisy klient doplni az pri otevreni nabidky: znovu po kazdem zobrazeni.
        if not GameMenuFrame.hdTexts then
            GameMenuFrame.hdTexts = true
            local origShow = GameMenuFrame:GetScript("OnShow")
            GameMenuFrame:SetScript("OnShow", function(a1, a2, a3)
                if origShow then origShow(a1, a2, a3) end
                MenuTexts()
            end)
        end
    end
    BACKPACK_TOOLTIP = "Batoh"
    if CharacterMicroButton then
        CharacterMicroButton.tooltipText = "Postava"
        CharacterMicroButton.newbieText = "Vybava a hodnoty hrdiny."
    end
    if SpellbookMicroButton then
        SpellbookMicroButton.tooltipText = "Kniha kouzel"
        SpellbookMicroButton.newbieText = "Kouzla hrdiny a jednotky tve rasy. Kouzlo pretahni do listy."
    end
    if MainMenuMicroButton then
        MainMenuMicroButton.tooltipText = "Menu hry (Esc)"
        MainMenuMicroButton.newbieText = "Nastaveni obrazu, zvuku a klaves, odhlaseni."
    end
    if SpellBookPrevPageButton then
        for _, r in pairs({ SpellBookPrevPageButton:GetRegions() }) do
            if r:GetObjectType() == "FontString" then r:SetText("Zpet") end
        end
    end
    if SpellBookNextPageButton then
        for _, r in pairs({ SpellBookNextPageButton:GetRegions() }) do
            if r:GetObjectType() == "FontString" then r:SetText("Dalsi") end
        end
    end
    PAGE_NUMBER = "Strana %d"
    SPELLBOOK = "Kniha kouzel"
    SPELL_PASSIVE = "Pasivni"
    -- Kniha kouzel ma jedinou zalozku: jeji ousko pod oknem ("Spellbook") je zbytecne (backlog 38).
    for i = 1, 3 do
        local t = getglobal("SpellBookFrameTabButton" .. i)
        if t then
            t:Hide()
            t.Show = function() end
        end
    end
    -- Podklad policek knihy (hnedy ctverec) pryc: prazdne policko je prazdne.
    for i = 1, 12 do
        local bg = getglobal("SpellButton" .. i .. "Background")
        if bg then bg:SetAlpha(0) end
    end
end
-- Batoh se jmenuje podle klienta ("Backpack"): po kazdem otevreni cesky.
if ContainerFrame_GenerateFrame then
    local origGenerate = ContainerFrame_GenerateFrame
    ContainerFrame_GenerateFrame = function(frame, size, id)
        origGenerate(frame, size, id)
        local name = frame and id == 0 and getglobal(frame:GetName() .. "Name")
        if name then name:SetText("Batoh") end
    end
end

local function SkinAll()
    Czech()
    -- Menu (Esc) a nastaveni. Ve 3.3.5a: grafika, zvuk, rozhrani, chat; pod nimi nazvy z 1.12.
    Dialog("GameMenuFrame")
    Dialog("VideoOptionsFrame", { lists = true })
    Dialog("AudioOptionsFrame", { lists = true })
    Dialog("InterfaceOptionsFrame", { lists = true })
    Dialog("ChatConfigFrame", { lists = true })
    Dialog("ColorPickerFrame")
    Dialog("OpacityFrame")
    Dialog("BasicScriptErrors")
    Dialog("AddFriendFrame")
    Dialog("OptionsFrame")
    Dialog("SoundOptionsFrame")
    SkinWindow("UIOptionsFrame", {
        title = "UIOptionsFrameTitle",
        hide = { UIOptionsBlackground = true },     -- ztmaveni cele obrazovky pod oknem
        parts = function()
            local t = { "UIOptionsFrameOkay", "UIOptionsFrameCancel", "UIOptionsFrameDefaults" }
            if BasicOptions and BasicOptions:IsShown() then table.insert(t, "BasicOptions") end
            if AdvancedOptions and AdvancedOptions:IsShown() then table.insert(t, "AdvancedOptions") end
            return t
        end,
        pad = { 16, 16, 30, 14 },
        hidden = true,
    })
    -- Potvrzovaci dialogy.
    for i = 1, 4 do
        SkinWindow("StaticPopup" .. i, { glow = false })
    end
    -- Tooltipy.
    for _, t in pairs({ "GameTooltip", "ItemRefTooltip", "ShoppingTooltip1", "ShoppingTooltip2", "ShoppingTooltip3",
                        "ItemRefShoppingTooltip1", "ItemRefShoppingTooltip2", "ItemRefShoppingTooltip3",
                        "WorldMapTooltip", "SmallTextTooltip", "ConsolidatedBuffsTooltip", "PartyMemberBuffTooltip",
                        "FriendsTooltip" }) do
        Flat(t)
    end
    -- Rozbalovaci nabidky (prave tlacitko, pole v nastaveni) a nabidky chatu.
    for i = 1, 3 do
        Flat("DropDownList" .. i .. "Backdrop")
        Flat("DropDownList" .. i .. "MenuBackdrop")
    end
    for _, t in pairs({ "ChatMenu", "EmoteMenu", "LanguageMenu", "VoiceMacroMenu", "AutoCompleteBox" }) do
        Flat(t)
    end
    -- Hod o korist (bossove): bez zlateho draka a rohu.
    for i = 1, 4 do
        SkinWindow("GroupLootFrame" .. i, { glow = false })
    end
    -- Deleni hromadky a vyber minci: maly panel pres obrazek s policky.
    SkinWindow("StackSplitFrame", { insets = { 6, 6, 6, 8 }, glow = false })
    SkinWindow("CoinPickupFrame", { insets = { 6, 6, 6, 8 }, glow = false })
    -- Kontrola pripravenosti (vede ji vudce skupiny).
    SkinWindow("ReadyCheckListenerFrame", { insets = { 40, 4, 4, 4 }, glow = false })
    -- Batohy.
    for i = 1, 12 do
        local n = "ContainerFrame" .. i
        if getglobal(n) then
            SkinWindow(n, {
                title = n .. "Name",
                close = n .. "CloseButton",
                parts = function()
                    local t = Range(n .. "Item", 36)
                    table.insert(t, n .. "MoneyFrame")
                    return t
                end,
                pad = { 10, 10, 30, 8 },
            })
        end
    end
    -- Kniha kouzel, obchod, rozhovor s NPC.
    SkinWindow("SpellBookFrame", { insets = PANEL, title = "SpellBookTitleText", close = "SpellBookCloseButton" })
    SkinWindow("MerchantFrame", { insets = PANEL, title = "MerchantNameText", close = "MerchantFrameCloseButton" })
    SkinWindow("GossipFrame", {
        insets = PANEL, title = "GossipFrameNpcNameText", close = "GossipFrameCloseButton",
        sweep = { "GossipFrameGreetingPanel" },
    })
    -- Obchod mezi hraci a nahled vybaveni (Ctrl + klik na predmet).
    SkinWindow("TradeFrame", { insets = PANEL, close = "TradeFrameCloseButton" })
    SkinWindow("DressUpFrame", { insets = PANEL, title = "DressUpFrameTitleText", close = "DressUpFrameCloseButton" })
    -- Loot: oblast podle tlacitek predmetu a krizku (krizek zustava, je v rohu podkladu).
    SkinWindow("LootFrame", {
        close = "LootCloseButton", moveClose = false,
        parts = function()
            local t = Range("LootButton", 4)
            table.insert(t, "LootCloseButton")
            table.insert(t, "LootFrameUpButton")
            table.insert(t, "LootFrameDownButton")
            return t
        end,
        pad = { 10, 6, 6, 8 },
        hidden = true,
    })
end

-- Text rozhovoru je psany na pergamen (tmave pismo); na tmavem panelu ho zesvetlime. Volby jsou
-- tlacitka s pismem QuestFontLeft (cerne). Tlacitko 3.3.5a nema SetTextColor (1.12 ho melo), volby
-- proto zustavaly cerne na tmavem panelu: dostanou vlastni pismo stejne velikosti, zlate a pod mysi
-- bile.
local gossipFont, gossipFontHi
local function GossipColors()
    if GossipGreetingText then GossipGreetingText:SetTextColor(0.9, 0.86, 0.76) end
    if not gossipFont and CreateFont and QuestFontLeft then
        gossipFont = CreateFont("HeroDefenseGossipFont")
        gossipFont:SetFontObject(QuestFontLeft)
        gossipFont:SetTextColor(1, 0.82, 0)
        gossipFontHi = CreateFont("HeroDefenseGossipFontHighlight")
        gossipFontHi:SetFontObject(QuestFontLeft)
        gossipFontHi:SetTextColor(1, 1, 1)
    end
    for i = 1, 32 do
        local b = getglobal("GossipTitleButton" .. i)
        if not b then break end
        if gossipFont and b.SetNormalFontObject then
            b:SetNormalFontObject(gossipFont)
            b:SetHighlightFontObject(gossipFontHi)
        elseif b.SetTextColor then
            b:SetTextColor(1, 0.82, 0)
        end
    end
end
if GossipFrameUpdate then
    local orig = GossipFrameUpdate
    GossipFrameUpdate = function(a1, a2, a3)
        orig(a1, a2, a3)
        GossipColors()
    end
end

SkinAll()

-- Okna nactena na pozadani (klavesy, makra): obecne, oblast podle vsech viditelnych deti.
local function LoadOnDemand(frame, titleName, closeName)
    SkinWindow(frame, {
        title = titleName, close = closeName,
        parts = function()
            local t = {}
            local f = getglobal(frame)
            local kids = { f:GetChildren() }
            for _, c in pairs(kids) do
                local n = c:GetName()
                if n and n ~= closeName and c:IsShown() then table.insert(t, n) end
            end
            return t
        end,
        pad = { 14, 14, 30, 14 },
    })
end

local events = CreateFrame("Frame", "HeroDefenseBlizzardEvents")
events:RegisterEvent("ADDON_LOADED")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:SetScript("OnEvent", function()
    SkinAll()
    if KeyBindingFrame then LoadOnDemand("KeyBindingFrame", "KeyBindingFrameHeaderText", "KeyBindingFrameCloseButton") end
    if MacroFrame then LoadOnDemand("MacroFrame", "MacroFrameTitle", "MacroFrameCloseButton") end
end)

-- Oblasti podle obsahu se prepocitaji (batoh meni velikost, nastaveni zalozky).
local elapsed, sweep = 0, 0
events:SetScript("OnUpdate", function()
    elapsed = elapsed + arg1
    if elapsed < 0.2 then return end
    sweep = sweep + elapsed
    elapsed = 0
    for _, e in pairs(fits) do
        if e.f:IsVisible() then Fit(e) end
    end
    -- Prvky, ktere okno vyrobi az po otevreni (zaskrtavatka nastaveni chatu, panely doplnku):
    -- viditelna okna se jednou za vterinu projdou znovu, hotove prvky se preskoci.
    if sweep < 1 then return end
    sweep = 0
    for _, w in pairs(windows) do
        if w.f:IsVisible() then
            SkinButtons(w.f, w.close, w.lists)
            SkinBoxes(w.f)
            HeroDefense_SkinControls(w.f)
        end
    end
end)

-- Cisla na listach (zivoty, mana, XP v liste zkusenosti): zapnuta vsem (Nastaveni rozhrani "Status Bar
-- Text", CVar statusBarText). Jen jednou na ucet (HeroDefenseDB.statusText), kdo je pak vypne, ma je
-- vypnute.
local statusText = CreateFrame("Frame")
statusText:RegisterEvent("PLAYER_ENTERING_WORLD")
statusText:SetScript("OnEvent", function()
    if not HeroDefenseDB then HeroDefenseDB = {} end
    if not HeroDefenseDB.statusText then
        HeroDefenseDB.statusText = 1
        SetCVar("statusBarText", "1", "STATUS_BAR_TEXT")
    end
end)

-- Smazani predmetu: u vzacnejsich (Rare a lepsi) WoW chce napsat "DELETE" (dialog DELETE_GOOD_ITEM).
-- V Hero Defense staci bezne potvrzeni Ano / Ne jako u ostatnich predmetu (DELETE_ITEM).
if StaticPopupDialogs and StaticPopupDialogs["DELETE_ITEM"] then
    StaticPopupDialogs["DELETE_GOOD_ITEM"] = StaticPopupDialogs["DELETE_ITEM"]
end

-- Hraci jedne hry jsou spolu v parte nebo raidu (server, kvuli hodu o loot bosse). Ramecky party
-- WoW by vlevo nahore lezly pres ramecek hrdiny: schovane natrvalo (ostatni hrdinove jsou ve
-- Statistikach a na minimape).
for i = 1, 4 do
    local f = getglobal("PartyMemberFrame" .. i)
    if f then
        f:UnregisterAllEvents()
        f:Hide()
        f.Show = function() end
    end
end

-- Jazyk hry (Lang.lua): tlacitko na listku pod nabidkou Esc. Prepnuti prepise vsechny napisy hned.
if HeroDefense_Lang and GameMenuFrame then
    local strip = CreateFrame("Frame", "HdLangStrip", GameMenuFrame)
    strip:SetWidth(GameMenuFrame:GetWidth() > 0 and GameMenuFrame:GetWidth() or 195)
    strip:SetHeight(46)
    strip:SetPoint("TOP", GameMenuFrame, "BOTTOM", 0, -4)
    HeroDefense_Skin(strip)
    local b = CreateFrame("Button", "HdLangButton", strip, "UIPanelButtonTemplate")
    b:SetWidth(150)
    b:SetHeight(24)
    b:SetPoint("CENTER", strip, "CENTER", 0, 0)
    HeroDefense_SkinButton(b)
    b:SetText(HeroDefense_Lang.Label())
    b:SetScript("OnClick", function()
        PlaySound("igMainMenuOptionCheckBoxOn")
        HeroDefense_Lang.Toggle()
    end)
    HeroDefense_Lang.OnChange(function() b:SetText(HeroDefense_Lang.Label()) end)
end
