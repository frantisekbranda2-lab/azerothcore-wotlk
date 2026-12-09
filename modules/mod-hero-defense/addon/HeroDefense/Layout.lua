-- Hero Defense: zjednodusene rozhrani WoW.
--   - spodni lista: kompaktni panel (ram dialogu jako ostatni okna) s 5 sloty na kouzla,
--     tlacitky Postava, Kniha kouzel a Menu, jednim batohem, truhlou spolecne banky a pruhem XP,
--   - pryc: talenty WoW (misto nich nase okno talentu), quest log, socialni, mapa, napoveda,
--     uspechy, PvP a hledani skupiny,
--     4 dalsi sloty na tasky a klicenka, sloty kouzel 6 az 12, strankovani, postoje,
--   - okno postavy: nase (Character.lua), jen 6 slotu vybavy.
-- Batoh dostane pozdeji vlastni mechaniku.
-- Minimapu WoW nahrazuje minimapa aren (Hud.lua).

local ACTION_SLOTS = 5
local BUTTON = 36
local GAP = 6

-- Schova ramec natrvalo (puvodni kod ho uz znovu neukaze).
local function Kill(name)
    local f = getglobal(name)
    if f then
        f:Hide()
        f.Show = function() end
    end
end

-- ---- spodni panel -------------------------------------------------------------------------

-- Talenty: nase tlacitko (Talents.lua) misto talentu WoW. Za nim encyklopedie (Wiki.lua).
local MICRO = { "CharacterMicroButton", "SpellbookMicroButton", "HeroDefenseTalentMicroButton", "HeroDefenseWikiMicroButton",
                "MainMenuMicroButton" }
-- Za sloty kouzel pevne tlacitko Auto boj (neda se odebrat ani prepsat).
local AUTO_W = BUTTON + 8
-- Za mikro tlacitky batoh (37 px) a truhla spolecne banky.
local width = 22 + ACTION_SLOTS * (BUTTON + GAP) + AUTO_W + 10 + table.getn(MICRO) * 28 + 10 + 37 + GAP + BUTTON + 22

local panel = CreateFrame("Frame", "HeroDefenseActionPanel", UIParent)
panel:SetWidth(width)
panel:SetHeight(84)
panel:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 12)      -- okraj 12 px jako chat
HeroDefense_Skin(panel)
panel:SetFrameStrata("LOW")

local function Place(button, x, y)
    if button then
        button:ClearAllPoints()
        button:SetPoint("LEFT", panel, "LEFT", x, y or 0)
    end
end

-- ---- Auto boj -----------------------------------------------------------------------------
-- Prepinac: hrdina sam utoci a sesila na nepratele kolem sebe ve sve arene (server, HdGame::AutoFight),
-- napr. kdyz se hrac rozhlizi Ocickem. Stav posila server (F;1 / F;0), tlacitko ho jen ukazuje.
local autoOn = false
local auto = CreateFrame("CheckButton", "HeroDefenseAutoButton", panel)
auto:SetWidth(BUTTON)
auto:SetHeight(BUTTON)
auto:SetNormalTexture("Interface\\Icons\\Ability_DualWield")
auto:SetPushedTexture("Interface\\Icons\\Ability_DualWield")
auto:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
auto:SetCheckedTexture("Interface\\Buttons\\CheckButtonHilight")
auto:GetCheckedTexture():SetBlendMode("ADD")
auto.label = auto:CreateFontString(nil, "OVERLAY", "NumberFontNormalSmall")
auto.label:SetPoint("BOTTOM", auto, "BOTTOM", 0, 2)
auto.border = auto:CreateTexture(nil, "OVERLAY")
auto.border:SetTexture("Interface\\Buttons\\UI-ActionButton-Border")
auto.border:SetBlendMode("ADD")
auto.border:SetWidth(BUTTON * 1.8)
auto.border:SetHeight(BUTTON * 1.8)
auto.border:SetPoint("CENTER", auto, "CENTER", 0, 0)

local function ShowAuto()
    auto:SetChecked(autoOn)
    if autoOn then
        auto.label:SetText("|cff20ff20AUTO|r")
        auto.border:Show()
        auto:GetNormalTexture():SetVertexColor(1, 1, 1)
    else
        auto.label:SetText("|cffaaaaaaAUTO|r")
        auto.border:Hide()
        auto:GetNormalTexture():SetVertexColor(0.6, 0.6, 0.6)
    end
end
ShowAuto()

auto:SetScript("OnClick", function()
    SendAddonMessage("HD", "F", "PARTY")
    ShowAuto()      -- stav prepne az odpoved serveru
end)
auto:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_TOP")
    GameTooltip:SetText("Auto boj")
    GameTooltip:AddLine(autoOn and "|cff20ff20Zapnuto|r" or "|cffaaaaaaVypnuto|r")
    GameTooltip:AddLine("Hrdina sam utoci a sesila kouzla na nepratele do 30 yd ve sve arene, i kdyz se rozhlizis Ocickem. Nechodi za nimi.", 1, 0.82, 0, 1)
    GameTooltip:Show()
end)
auto:SetScript("OnLeave", function() GameTooltip:Hide() end)

local autoEvents = CreateFrame("Frame", "HeroDefenseAutoEvents")
autoEvents:RegisterEvent("CHAT_MSG_ADDON")
autoEvents:SetScript("OnEvent", function()
    if arg1 == "HD" and arg2 and string.sub(arg2, 1, 2) == "F;" then
        local on = string.sub(arg2, 3, 3) == "1"
        if on ~= autoOn then
            autoOn = on
            ShowAuto()
        end
    end
end)

-- ---- Spolecna banka --------------------------------------------------------------------------
-- Truhla vedle batohu otevre okno spolecne banky (Bank.lua); cislo = kolik kusu v ni lezi.
local bank = CreateFrame("Button", "HeroDefenseBankButton", panel)
bank:SetWidth(BUTTON)
bank:SetHeight(BUTTON)
bank:SetNormalTexture("Interface\\Icons\\INV_Box_01")
bank:SetPushedTexture("Interface\\Icons\\INV_Box_01")
bank:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square")
bank.count = bank:CreateFontString(nil, "OVERLAY", "NumberFontNormal")
bank.count:SetPoint("BOTTOMRIGHT", bank, "BOTTOMRIGHT", -2, 2)
bank:SetScript("OnClick", function()
    if HeroDefense_ToggleBank then HeroDefense_ToggleBank() end
end)
bank:SetScript("OnEnter", function()
    GameTooltip:SetOwner(this, "ANCHOR_TOP")
    GameTooltip:SetText("Spolecna banka")
    GameTooltip:AddLine("Truhla spolecna vsem hracum hry. Vybavu, kterou nepotrebujes, do ni odloz a spoluhrac si ji vezme, i kdyz hraje za druhou frakci.", 1, 0.82, 0, 1)
    GameTooltip:Show()
end)
bank:SetScript("OnLeave", function() GameTooltip:Hide() end)

local function Layout()
    -- Puvodni grafika spodni listy pryc, tlacitka zustavaji (jsou v ni zavesena).
    for _, name in pairs({ "MainMenuBarTexture0", "MainMenuBarTexture1", "MainMenuBarTexture2", "MainMenuBarTexture3",
                     "MainMenuBarLeftEndCap", "MainMenuBarRightEndCap", "MainMenuBarPageNumber",
                     "ActionBarUpButton", "ActionBarDownButton", "MainMenuBarPerformanceBarFrame",
                     "MainMenuXPBarTexture0", "MainMenuXPBarTexture1", "MainMenuXPBarTexture2", "MainMenuXPBarTexture3",
                     "MainMenuBarMaxLevelBar", "BonusActionBarTexture0", "BonusActionBarTexture1",
                     "ShapeshiftBarFrame", "KeyRingButton",
                     "CharacterBag0Slot", "CharacterBag1Slot", "CharacterBag2Slot", "CharacterBag3Slot",
                     "TalentMicroButton", "QuestLogMicroButton", "SocialsMicroButton", "WorldMapMicroButton",
                     "HelpMicroButton", "MinimapCluster",
                     -- Mikro tlacitka, ktera ma jen 3.3.5a (uspechy, PvP, hledani skupiny). Jsou ukotvena
                     -- retezem od Knihy kouzel, takze po jejim presunu stala na nasi liste vpravo za batohem
                     -- (backlog 18).
                     "AchievementMicroButton", "PVPMicroButton", "LFDMicroButton",
                     "MultiBarBottomLeft", "MultiBarBottomRight", "MultiBarLeft", "MultiBarRight" }) do
        Kill(name)
    end
    for i = ACTION_SLOTS + 1, 12 do
        Kill("ActionButton" .. i)
        Kill("BonusActionButton" .. i)
    end

    -- 5 slotu na kouzla; postoje (Melee) maji vlastni sadu tlacitek na stejnem miste.
    for i = 1, ACTION_SLOTS do
        local x = 22 + (i - 1) * (BUTTON + GAP)
        Place(getglobal("ActionButton" .. i), x, 0)
        Place(getglobal("BonusActionButton" .. i), x, 0)
        -- Prazdne sloty jsou videt porad (ramecek), at je jasne, kam patri kouzla.
        local b = getglobal("ActionButton" .. i)
        if b and ActionButton_ShowGrid and not b.hdGrid then
            b.hdGrid = true
            ActionButton_ShowGrid(b)
        end
    end
    -- Tlacitko talentu ma stejneho rodice jako ostatni mikro tlacitka: jinak spodni pulku
    -- prekryva MainMenuBar (chyta mys u spodniho okraje obrazovky) a klikat jde jen na horni.
    local talents = HeroDefenseTalentMicroButton
    if talents and MainMenuBar and CharacterMicroButton and talents:GetParent() ~= MainMenuBar then
        talents:SetParent(MainMenuBar)
        talents:SetFrameLevel(CharacterMicroButton:GetFrameLevel())
    end
    local wiki = HeroDefenseWikiMicroButton
    if wiki and MainMenuBar and CharacterMicroButton and wiki:GetParent() ~= MainMenuBar then
        wiki:SetParent(MainMenuBar)
        wiki:SetFrameLevel(CharacterMicroButton:GetFrameLevel())
    end
    -- Auto boj stejne jako talenty: rodic MainMenuBar, jinak spodni pulku prekryva MainMenuBar
    -- (chyta mys u spodniho okraje obrazovky) a klikat jde jen na horni.
    if MainMenuBar and ActionButton1 and HeroDefenseAutoButton:GetParent() ~= MainMenuBar then
        HeroDefenseAutoButton:SetParent(MainMenuBar)
        HeroDefenseAutoButton:SetFrameLevel(ActionButton1:GetFrameLevel())
    end
    Place(HeroDefenseAutoButton, 22 + ACTION_SLOTS * (BUTTON + GAP) + 2, 0)
    local x = 22 + ACTION_SLOTS * (BUTTON + GAP) + AUTO_W + 10
    for i = 1, table.getn(MICRO) do
        Place(getglobal(MICRO[i]), x, 10)
        x = x + 28
    end
    Place(MainMenuBarBackpackButton, x + 10, 0)
    -- Truhla banky stejne jako Auto boj: rodic MainMenuBar, jinak jde klikat jen na horni pulku.
    if MainMenuBar and ActionButton1 and HeroDefenseBankButton:GetParent() ~= MainMenuBar then
        HeroDefenseBankButton:SetParent(MainMenuBar)
        HeroDefenseBankButton:SetFrameLevel(ActionButton1:GetFrameLevel())
    end
    Place(HeroDefenseBankButton, x + 10 + 37 + GAP, 0)

    -- Pruh XP v mezere nad panelem (level = body talentu).
    if MainMenuExpBar then
        MainMenuExpBar:ClearAllPoints()
        MainMenuExpBar:SetPoint("BOTTOM", panel, "TOP", 0, 3)
        MainMenuExpBar:SetWidth(width - 24)
    end
    -- Lista vezi tesne nad pruhem XP, stejne siroka a vycentrovana: jeden blok se spodni listou.
    if HeroDefenseTowerBar then
        HeroDefenseTowerBar:SetWidth(width)
        HeroDefenseTowerBar:ClearAllPoints()
        HeroDefenseTowerBar:SetPoint("BOTTOM", panel, "TOP", 0, 20)
    end
end

-- ---- okno postavy: nase (Character.lua) ------------------------------------------------------

-- Okno postavy WoW nahrazuje nase (6 slotu, model, staty). Klavesy postavy, reputace a
-- dovednosti (C, U, K) i tlacitko Postava otevrou nase okno.
Kill("CharacterFrame")
ToggleCharacter = function(tab)
    if HeroDefense_ToggleCharacter then HeroDefense_ToggleCharacter() end
end
-- Klavesa talentu WoW (N) otevre nase okno talentu, quest log (L), socialni (O) a napoveda nic.
ToggleTalentFrame = function()
    if HeroDefense_ToggleTalents then HeroDefense_ToggleTalents() end
end
ToggleQuestLog = function() end
ToggleFriendsFrame = function() end
ToggleHelpFrame = function() end

Layout()
local events = CreateFrame("Frame", "HeroDefenseLayoutEvents")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:SetScript("OnEvent", function() Layout() end)
