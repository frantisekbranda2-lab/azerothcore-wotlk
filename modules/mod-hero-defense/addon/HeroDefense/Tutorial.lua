-- Argent Stand: tutorial pro nove hrace (changelog 67).
-- Okno se strankami jako kniha: vlevo kratke vysvetleni, vpravo obrazek ze hry se zlate zvyraznenymi
-- misty. Dole listovani (Zpet / Dalsi), Preskocit a zaskrtavatko "Priste uz neukazovat".
--
-- Kdy se ukaze samo: po vstupu do sveta, jakmile server posle prvni stav hry (radek "S;faze;...")
-- a hrac je v lobby. Do rozehrane hry (navrat po odpojeni) se neplete, jen na sebe upozorni v chatu.
-- Jednou za sezeni. Znovu ho otevre prikaz /tutorial a tlacitko Tutorial v Encyklopedii.
--
-- "Priste uz neukazovat" se pamatuje v CVaru hdTutorialOff (Config.wtf, tedy pro tento pocitac nebo
-- prohlizec). Radek CVaru je v tabulce klienta (benilla-app cvars/table.rs): klient v prohlizeci
-- uklada zmenena nastaveni sam par sekund po zmene. SavedVariables (HeroDefenseDB) zapisuje az pri
-- odhlaseni, takze zavreni zalozky prohlizece by zaskrtnuti zahodilo. Starsi klient bez toho radku
-- CVar zaregistrovany addonem neuklada, proto se totez pise i do HeroDefenseDB.tutorialOff.
--
-- Obrazky: Tutorial\PageNN.tga (720 x 600, paleta 256 barev), vyrabi je tools/tutorial/sestav_obrazky.ps1
-- ze screenshotu hry; zvyrazneni a cisla jsou nakreslena primo v nich. Cisla v textu stranky
-- ("(1)", "1 - ...") odkazuji na cisla v obrazku.
--
-- Texty jsou cesky bez diakritiky, kazdy odstavec je jeden radek: do anglictiny se preklada cely
-- odstavec najednou (tools/preklad/en.tsv, klic je presne tento text).

local PIC_W, PIC_H = 480, 400
local TEXT_W = 392
local WIDTH = 20 + TEXT_W + 16 + PIC_W + 20
local HEIGHT = 34 + PIC_H + 52
local MAX_LINES = 10
local DIR = "Interface\\AddOns\\HeroDefense\\Tutorial\\"

local PAGES = {
    { title = "Cil hry", text = {
        "Spolecne branite hrad. Hra ma 30 vln nepratel a ve vlnach 10, 20 a 30 prijde boss.",
        "Kazdy hrac ma vlastni arenu. Nepritel, ktery tvou arenou projde, dojde k hradu a ubere mu HP.",
        "Kdyz hrad prijde o vsechna HP, hra konci prohrou. Vyhrajete, kdyz zabijete posledniho bosse.",
        "Na bosse jdou vsichni hrdinove spolecne.",
    } },
    { title = "Lobby a start hry", text = {
        "Po prihlaseni jsi v lobby. Do hry se pridas tlacitkem Pripojit se, hru pak spusti kdokoli z pripojenych.",
        "Hraje az 8 hracu. Po startu se kazdy presune do sve areny.",
        "Nejdriv si vyberes rasu, ze ktere budes stavet jednotky, a potom startovni kouzlo sveho hrdiny.",
    } },
    { title = "Stavba jednotek", text = {
        "Klikni na jednotku v liste Jednotky a potom na volne pole ve sve arene. Pod ikonou je cena v goldech.",
        "Jednotky bojuji samy a po vlne se vrati na sve misto.",
        "Kliknutim jednotku vyberes: muzes ji vylepsit nebo prodat. Prodej vrati vsechny goldy.",
        "Stavet, vylepsovat a prodavat jde jen mezi vlnami.",
    } },
    { title = "Vlny", text = {
        "Mezi vlnami je cas na stavbu. Odpocet do dalsi vlny vidis pod HP hradu.",
        "Tlacitkem Pripraven das vedet, ze nechces cekat. Kdyz ho stisknou vsichni, vlna zacne hned.",
        "Panel Dalsi vlna ukazuje, co prijde: kdo, kolik jich je, kolik maji HP a jak odolavaji fyzickemu a "
            .. "magickemu poskozeni.",
        "Mapa Areny ukazuje, jak jsou na tom ostatni. Zluta je tvoje arena, cervena znamena prunik k hradu.",
    } },
    { title = "Tvuj hrdina", text = {
        "Tvuj hrdina bojuje spolu s jednotkami. Kouzla sesilas klavesami 1 az 5 nebo kliknutim.",
        "Tlacitko AUTO zapne automaticky boj: hrdina sam utoci a sesila kouzla na nepratele ve sve arene.",
        "Pred vlnou si hrdinu postav. Strelec a kouzelnik patri za jednotky, bojovnik na blizko dopredu.",
        "Kdyz hrdina padne, ozije na konci kola. Jednotky bojuji dal.",
    } },
    { title = "Levely, kouzla a talenty", text = {
        "Za zabite nepratele ziskava hrdina zkusenosti. Za kazdy level si vyberes jednu ze tri karet: nove "
            .. "kouzlo, nebo vylepseni kouzla, ktere uz mas.",
        "Barva karty je vzacnost, od bezne po legendarni. Vzacnejsi karta dava vic.",
        "Kdyz se ti nabidka nelibi, muzes ji prehodit. Vybrat jde i pozdeji.",
        "Za kazdy level mas taky bod talentu. Okno talentu otevres klavesou N.",
    } },
    { title = "Goldy", text = {
        "Goldy dostavas za zabite nepratele a po kazde vlne jako prijem. Kdyz ti zadny nepritel neutece, dostanes "
            .. "odmenu navic.",
        "Tlacitko Investovat trvale zvysi tvuj prijem za vlnu. Cim driv investujes, tim vic se ti vrati.",
        "V kazde arene stoji Cerny trh (1): kazdou vlnu nabizi novou vybavu pro tveho hrdinu.",
        "Vyvolavac elit (2) ti od vlny 11 prida do dalsi vlny silnejsiho nepritele. Da vic goldu a zkusenosti a "
            .. "vzdy z nej padne predmet.",
    } },
    { title = "Predmety", text = {
        "Z nepratel obcas padne predmet. Nad mrtvolou sviti sloup svetla: seber ho, nez zacne dalsi vlna.",
        "Vybavu si nasadis z batohu pravym klikem. Barva nazvu je vzacnost a legendarni predmety meni kouzla "
            .. "tveho hrdiny.",
        "Tooltip predmetu ukaze vedle i kus, ktery mas prave na sobe.",
        "Co nepotrebujes, dej do spolecne banky. Vezme si to spoluhrac, kteremu se to hodi.",
    } },
    { title = "Kde co najdes", gap = 6, tail = true, text = {
        "1 - Tvuj hrdina: zdravi a mana",
        "2 - Kamera: pohled shora a Ocicko (volna kamera)",
        "3 - Hrad, vlna, Pauza a Statistiky hracu",
        "4 - Goldy a investice",
        "5 - Mapa aren",
        "6 - Poskozeni hrdiny a jednotek",
        "7 - Chat, Feedback a seznam hracu",
        "8 - Jednotky, ktere muzes stavet",
        "9 - Kouzla a tlacitka oken. Zleva: Postava, Kniha kouzel, Talenty, Encyklopedie, Menu, Batoh a Banka.",
        "Vic se doctes v Encyklopedii. Tutorial otevres znovu prikazem /tutorial.",
    } },
}

local page = 1

local function DB()
    if not HeroDefenseDB then HeroDefenseDB = {} end
    return HeroDefenseDB
end

local CVAR = "hdTutorialOff"
if RegisterCVar then pcall(RegisterCVar, CVAR, "0") end

local function IsOff()
    if GetCVar then
        local ok, v = pcall(GetCVar, CVAR)
        if ok and v == "1" then return true end
    end
    return DB().tutorialOff == 1
end

local function SetOff(on)
    DB().tutorialOff = on and 1 or nil
    if SetCVar then pcall(SetCVar, CVAR, on and "1" or "0") end
end

-- Kde tutorial najde hrac, kteremu se sam neukazal nebo mu ho zavrely karty.
local HINT = "Tutorial pro nove hrace otevres prikazem /tutorial nebo tlacitkem v Encyklopedii."
local function Hint()
    if DEFAULT_CHAT_FRAME then
        DEFAULT_CHAT_FRAME:AddMessage(HD_T and HD_T(HINT) or HINT, 1, 0.82, 0)
    end
end

-- ---- okno -----------------------------------------------------------------------------

local frame = CreateFrame("Frame", "HeroDefenseTutorial", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(HEIGHT)
frame:SetPoint("CENTER", UIParent, "CENTER", 0, 8)
frame:SetFrameStrata("DIALOG")
HeroDefense_Skin(frame)
-- Telo panelu je trochu pruhledne; pod textem tutorialu by svet za oknem rusil, proto tmavy podklad.
local backing = frame:CreateTexture(nil, "BACKGROUND")
backing:SetTexture("Interface\\Buttons\\WHITE8X8")
backing:SetVertexColor(0.03, 0.025, 0.02, 0.9)
backing:SetPoint("TOPLEFT", frame, "TOPLEFT", 3, -3)
backing:SetPoint("BOTTOMRIGHT", frame, "BOTTOMRIGHT", -3, 3)
frame:EnableMouse(true)
frame:EnableMouseWheel(true)
frame:Hide()
table.insert(UISpecialFrames, "HeroDefenseTutorial")    -- Esc zavre

frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
frame.title:SetText("Tutorial")
HeroDefense_SkinTitle(frame, frame.title)

local close = CreateFrame("Button", "HeroDefenseTutorialClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)
close:SetScript("OnClick", function() frame:Hide() end)

-- Pismo addonu ve vetsi velikosti: nadpis stranky a text, ktery se ma dobre cist.
local FONT = GameFontHighlight:GetFont()
local heading = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
if FONT then heading:SetFont(FONT, 22) end
heading:SetPoint("TOPLEFT", frame, "TOPLEFT", 20, -36)
heading:SetWidth(TEXT_W)
heading:SetJustifyH("LEFT")
frame.heading = heading     -- pro zkousku addonu bez okna (tools/vyvoj/addon_scenar.txt)

-- Odstavce pod sebou: kazdy je ukotveny pod predchozim, vysku si podle textu urci klient.
local lines = {}
for i = 1, MAX_LINES do
    local l = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    if FONT then l:SetFont(FONT, 14) end
    if l.SetSpacing then l:SetSpacing(2) end
    l:SetWidth(TEXT_W)
    l:SetJustifyH("LEFT")
    l:SetJustifyV("TOP")
    lines[i] = l
end
frame.lines = lines

-- Obrazek stranky (ramecky vyrezu a zvyrazneni jsou nakreslene v nem).
local picture = frame:CreateTexture(nil, "ARTWORK")
picture:SetWidth(PIC_W)
picture:SetHeight(PIC_H)
picture:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -20, -34)
frame.picture = picture

local count = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
count:SetPoint("BOTTOM", frame, "BOTTOM", 0, 20)
frame.count = count

local skip = CreateFrame("Button", "HeroDefenseTutorialSkip", frame, "UIPanelButtonTemplate")
HeroDefense_StyleButton(skip, 120)
skip:SetPoint("BOTTOMRIGHT", frame, "BOTTOMRIGHT", -20, 14)
skip:SetText("Preskocit")
skip:SetScript("OnClick", function() frame:Hide() end)

local nextButton = CreateFrame("Button", "HeroDefenseTutorialNext", frame, "UIPanelButtonTemplate")
HeroDefense_StyleButton(nextButton, 120)
nextButton:SetPoint("RIGHT", skip, "LEFT", -24, 0)

local back = CreateFrame("Button", "HeroDefenseTutorialBack", frame, "UIPanelButtonTemplate")
HeroDefense_StyleButton(back, 120)
back:SetPoint("RIGHT", nextButton, "LEFT", -8, 0)
back:SetText("Zpet")

-- Zaskrtavatko ze sablony WoW, vzhled mu da SkinControls (jako v nastaveni).
local off = CreateFrame("CheckButton", "HeroDefenseTutorialOff", frame, "UICheckButtonTemplate")
off:SetWidth(24)
off:SetHeight(24)
off:SetPoint("BOTTOMLEFT", frame, "BOTTOMLEFT", 16, 13)
local offText = getglobal("HeroDefenseTutorialOffText")
if not offText then
    offText = off:CreateFontString("HeroDefenseTutorialOffText", "OVERLAY", "GameFontHighlight")
    offText:SetPoint("LEFT", off, "RIGHT", 2, 1)
end
offText:SetFontObject(GameFontHighlight)
offText:SetText("Priste uz neukazovat")
off:SetHitRectInsets(0, -170, 0, 0)     -- klik i na napis
off:SetScript("OnClick", function() SetOff(off:GetChecked() and true or false) end)
if HeroDefense_SkinControls then HeroDefense_SkinControls(frame) end

-- ---- stranky --------------------------------------------------------------------------

local function ShowPage(n)
    if n < 1 then n = 1 end
    if n > #PAGES then n = #PAGES end
    page = n
    local p = PAGES[n]
    heading:SetText(p.title)
    local gap = p.gap or 14
    for i = 1, MAX_LINES do
        local l = lines[i]
        local text = p.text[i]
        l:ClearAllPoints()
        if text then
            if i == 1 then
                l:SetPoint("TOPLEFT", heading, "BOTTOMLEFT", 0, -14)
            else
                -- p.tail: posledni radek je zaver stranky, ne dalsi polozka seznamu.
                local g = (p.tail and i == #p.text) and 18 or gap
                l:SetPoint("TOPLEFT", lines[i - 1], "BOTTOMLEFT", 0, -g)
            end
            l:SetText(text)
            l:Show()
        else
            l:SetText("")
            l:Hide()
        end
    end
    picture:SetTexture(DIR .. string.format("Page%02d.tga", n))
    count:SetText(n .. " / " .. #PAGES)
    if n == 1 then back:Disable() else back:Enable() end
    nextButton:SetText(n == #PAGES and "Hotovo" or "Dalsi")
end

nextButton:SetScript("OnClick", function()
    if page >= #PAGES then
        frame:Hide()
    else
        ShowPage(page + 1)
    end
end)
back:SetScript("OnClick", function() ShowPage(page - 1) end)

-- Kolecko mysi lista jako sipky; na posledni strance dolu uz nic.
frame:SetScript("OnMouseWheel", function(self, delta)
    local d = delta or arg1 or 0
    if d < 0 then
        if page < #PAGES then ShowPage(page + 1) end
    elseif d > 0 then
        ShowPage(page - 1)
    end
end)

-- Okno je siroke: v uzkem okne hry (nebo s velkym meritkem UI) se zmensi, aby se veslo cele.
local function Fit()
    local w, h = UIParent:GetWidth() or 0, UIParent:GetHeight() or 0
    local k = 1
    if w > 0 and (w - 24) / WIDTH < k then k = (w - 24) / WIDTH end
    if h > 0 and (h - 24) / HEIGHT < k then k = (h - 24) / HEIGHT end
    if k < 0.5 then k = 0.5 end
    frame:SetScale(k)
end

frame:SetScript("OnShow", function()
    Fit()
    off:SetChecked(IsOff() and 1 or nil)
    ShowPage(page)
end)

-- Karty (vyber rasy, novy level) kresli klient pres stred obrazovky: tutorial jim uhne. Kdyz se
-- otevrel sam a hrac ho nestihl docist (hra zacala), rekne v chatu, kde ho najde.
-- Velikost se prepocita dvakrat za sekundu: hrac muze okno hry (prohlizece) zmensit i s otevrenym
-- tutorialem.
local auto = false
local sinceFit = 0
frame:SetScript("OnUpdate", function(self, elapsed)
    if HeroDefense_CardsOpen and HeroDefense_CardsOpen() then
        frame:Hide()
        if auto and not IsOff() then Hint() end
        auto = false
        return
    end
    sinceFit = sinceFit + (elapsed or arg1 or 0.02)
    if sinceFit >= 0.5 then
        sinceFit = 0
        Fit()
    end
end)

-- Otevre tutorial od zacatku (nebo od stranky n).
function HeroDefense_ShowTutorial(n)
    auto = false
    page = n or 1
    if frame:IsShown() then
        ShowPage(page)
    else
        frame:Show()
    end
end

function HeroDefense_ToggleTutorial()
    if frame:IsShown() then
        frame:Hide()
    else
        HeroDefense_ShowTutorial(1)
    end
end

SLASH_HERODEFENSETUTORIAL1 = "/tutorial"
SLASH_HERODEFENSETUTORIAL2 = "/navod"
SlashCmdList["HERODEFENSETUTORIAL"] = function() HeroDefense_ToggleTutorial() end

-- ---- prvni otevreni ---------------------------------------------------------------------

-- Prvni radek stavu hry v sezeni rozhodne: v lobby se tutorial ukaze (kdyz ho hrac nevypnul),
-- jinak uz v tomto sezeni sam ne.
local events = CreateFrame("Frame", "HeroDefenseTutorialEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 2) ~= "S;" then
        return
    end
    events:UnregisterEvent("CHAT_MSG_ADDON")
    if IsOff() then return end
    local _, _, phase = string.find(arg2, "^S;([^;]*)")
    if phase ~= "L" or (HeroDefense_CardsOpen and HeroDefense_CardsOpen()) then
        Hint()
        return
    end
    HeroDefense_ShowTutorial(1)
    auto = true
end)

-- Tlacitko v Encyklopedii (vpravo nahore vedle zalozek).
if HeroDefenseWiki then
    local open = CreateFrame("Button", "HeroDefenseTutorialButton", HeroDefenseWiki, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(open, 110)
    open:SetPoint("TOPRIGHT", HeroDefenseWiki, "TOPRIGHT", -36, -22)
    open:SetText("Tutorial")
    open:SetScript("OnClick", function()
        HeroDefenseWiki:Hide()
        HeroDefense_ShowTutorial(1)
    end)
end
