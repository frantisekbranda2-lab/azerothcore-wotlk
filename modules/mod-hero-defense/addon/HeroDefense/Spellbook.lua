-- Hero Defense: kouzla hrdiny za level (HERO_DEFENSE_SPELLBOOKS.md).
--
-- Kazdy novy level (a knizka od Testera) = vyber ze 3 karet. Server posle nabidku karet:
--   K;pocet;kategorie                                                   zacatek (kategorie 5 = vyber rasy
--                                                                       stavby na zacatku hry, karta na rasu)
--   KC;index;kouzlo;rarita;nove;rank;maxrank;jmeno;stitek;text          karta (radky textu oddeluje ^)
--   KS                                                                  ukazat
--   KX                                                                  zavrit
--   KP;pocet                                                            kolik vyberu zbyva
--   KR;pocet;jde                                                        prehozeni karet: kolik nabiti hrdina
--                                                                       ma a zda jde nabidku prehodit (1 karty
--                                                                       kouzel, 0 vyber rasy a startovniho kouzla)
--   KB;cislo                                                            nove kouzlo na volne tlacitko listy
--                                                                       (cislo kouzla; jmeno jde taky)
-- Behem vlny server nabidku sam neukaze: sviti tlacitko "Nove kouzlo", klik posle "K" (ukazat).
-- Karty kresli klient (benilla, hero_defense/cards.rs, jako v Azeroth Survivors, bez efektu
-- pozadi), addon mu je preda (HeroDefense_CardsBegin/Add/Show/Hide) a vyber si vezme zpet
-- (HeroDefense_CardPick) a posle serveru "P;index". Tlacitko "Vybrat pozdeji" kresli taky klient
-- (HeroDefense_CardLater: okno zavreno, knizka zustane); starsi klient bez nej dostane tlacitko
-- addonu. Bez techto funkci (jiny klient) jde vybirat prikazem /hdkarta 1 az 3.
-- Prehodit karty (changelog 120): tlacitko vedle "Vybrat pozdeji" kresli klient (HeroDefense_CardsReroll
-- mu da pocet nabiti, HeroDefense_CardReroll vrati klik), addon posle serveru "R" a ten posle nove karty.
-- Starsi klient dostane tlacitko addonu, jiny klient prikaz /hdprehodit.

local function split(s, sep)
    local t = {}
    local start = 1
    while true do
        local i = string.find(s, sep, start, 1)
        if not i then
            table.insert(t, string.sub(s, start))
            return t
        end
        table.insert(t, string.sub(s, start, i - 1))
        start = i + 1
    end
end

local function Send(cmd)
    SendAddonMessage("HD", cmd, "PARTY")
end

local RARITY = { "Bezna", "Neobvykla", "Vzacna", "Epicka", "Legendarni" }
local RARITY_COLOR = { "ffffffff", "ff1eff00", "ff0070dd", "ffa335ee", "ffff8000" }

local cards = {}
local category = 0
local open = false

-- Karty kresli klient nad vsemi okny Lua. Dokud jsou videt, okna pod nimi se schovaji (jinak z nich
-- vykukuji okraje a nejdou pouzit) a banner hlasek mlci (HeroDefense.lua), at nelezi pod nadpisem.
function HeroDefense_CardsOpen()
    return open and HeroDefense_CardPick ~= nil
end

local COVERED = {
    "HeroDefenseCharacterFrame", "HeroDefenseTalentFrame", "HeroDefenseWiki", "HeroDefenseSocial",
    "HeroDefenseBankFrame", "HeroDefenseFeedback", "SpellBookFrame",
    "ContainerFrame1", "ContainerFrame2", "ContainerFrame3", "ContainerFrame4", "ContainerFrame5",
}
local function HideCovered()
    for _, name in pairs(COVERED) do
        local f = getglobal(name)
        if f and f:IsShown() then
            f:Hide()
        end
    end
end

-- Pod kartami neviditelna vrstva, ktera chyti mys: klik na kartu nema jit do sveta (cil, kamera).
local blocker = CreateFrame("Frame", "HeroDefenseCardBlocker", UIParent)
blocker:SetFrameStrata("BACKGROUND")
blocker:SetAllPoints(UIParent)
blocker:EnableMouse(true)
blocker:Hide()

-- Vybrat pozdeji: okno zavre, knizka zustane (dalsi pouziti ukaze stejne karty).
local later = CreateFrame("Button", "HeroDefenseCardLater", UIParent, "UIPanelButtonTemplate")
HeroDefense_StyleButton(later)
later:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 140)
later:SetFrameStrata("DIALOG")
later:SetText("Vybrat pozdeji")
later:Hide()

-- Prehodit karty (starsi klient bez HeroDefense_CardsReroll): nove karty za jedno nabiti.
local rerolls = 0           -- nabiti prehozeni (server KR)
local canReroll = false     -- nabidku, ktera prisla, jde prehodit
local staging = false       -- mezi K a KS: nova nabidka se teprve sklada
local reroll = CreateFrame("Button", "HeroDefenseCardReroll", UIParent, "UIPanelButtonTemplate")
HeroDefense_StyleButton(reroll)
reroll:SetWidth(170)
reroll:SetHeight(26)
reroll:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 110)
reroll:SetFrameStrata("DIALOG")
reroll:Hide()

local function UpdateReroll()
    if open and canReroll and not HeroDefense_CardsReroll and HeroDefense_CardsBegin then
        reroll:SetText("Prehodit karty (" .. rerolls .. ")")
        if rerolls > 0 then reroll:Enable() else reroll:Disable() end
        reroll:Show()
    else
        reroll:Hide()
    end
end

-- Nove kouzlo: vybery cekaji (level up behem vlny, Vybrat pozdeji). Klik ukaze nabidku.
-- Polohu (nad spodni listou a listou jednotek) urcuje Frames.lua; tady jen vychozi pred prvnim rozlozenim.
local pending = 0
local newSpell = CreateFrame("Button", "HeroDefenseNewSpell", UIParent, "UIPanelButtonTemplate")
HeroDefense_StyleButton(newSpell)
newSpell:SetWidth(170)
newSpell:SetHeight(26)
newSpell:SetPoint("BOTTOM", UIParent, "BOTTOM", 0, 190)
newSpell:SetFrameStrata("HIGH")
newSpell:Hide()

local function UpdateNewSpell()
    if pending > 0 and not open then
        newSpell:SetText("|cffffd100Nove kouzlo|r (" .. pending .. ")")
        newSpell:Show()
    else
        newSpell:Hide()
    end
end

newSpell:SetScript("OnClick", function() Send("K") end)

local function Close()
    open = false
    blocker:Hide()
    later:Hide()
    reroll:Hide()
    if HeroDefense_CardsHide then
        HeroDefense_CardsHide()
    end
    UpdateNewSpell()
end

-- Popis kouzla z textu tooltipu pro kartu: bez rozpisu poskozeni, ktery klient k popisu v tooltipu
-- pripojuje (prazdny radek a barevne radky "vysledek" a "+ z ceho se sklada"), a bez kodu barev.
-- Karta barvy nekresli a rozpis se na ni nevejde; v cestine ho karta take nema.
function HeroDefense_CardDescription(text)
    if not text then return nil end
    local cut = string.find(text, "\n\n|c", 1, true)
    if cut then text = string.sub(text, 1, cut - 1) end
    text = string.gsub(text, "|c%x%x%x%x%x%x%x%x", "")
    text = string.gsub(text, "|r", "")
    text = string.gsub(text, "%s+$", "")
    return text
end

-- Popis kouzla z jeho tooltipu (nejdelsi radek pod nazvem), nebo nil.
local scanTip
local function SpellDescription(spell)
    if not scanTip then
        scanTip = CreateFrame("GameTooltip", "HdSpellScanTip", UIParent, "GameTooltipTemplate")
    end
    scanTip:SetOwner(UIParent, "ANCHOR_NONE")
    scanTip:ClearLines()
    scanTip:SetHyperlink("spell:" .. spell)
    local best
    for i = 2, scanTip:NumLines() do
        local fs = getglobal("HdSpellScanTipTextLeft" .. i)
        local line = fs and fs:GetText()
        if line and string.len(line) > 20 and (not best or string.len(line) > string.len(best)) then best = line end
    end
    scanTip:Hide()
    return HeroDefense_CardDescription(best)
end

local function Show()
    open = true
    UpdateNewSpell()
    if HeroDefense_CardsBegin and HeroDefense_CardsAdd and HeroDefense_CardsShow then
        blocker:Show()
        -- Vyber rasy stavby (kategorie 5) nema "Vybrat pozdeji": hrac klikne na kartu rasy.
        if not HeroDefense_CardLater and category ~= 5 then later:Show() end
        HeroDefense_CardsBegin(category)
        for i = 1, 8 do
            local c = cards[i]
            if c then
                -- Okno karet kresli klient mimo Lua: texty karet se prelozi uz tady. Popis noveho kouzla
                -- si klient bere ze svych dat cesky; v jinem jazyce ho proto posle addon (z tooltipu kouzla).
                local T = HD_T or function(s) return s end
                local text = T(c.text)
                if c.isNew and HeroDefense_Lang and HeroDefense_Lang.Get() ~= "cs" then
                    local desc = SpellDescription(c.spell)
                    if desc then text = T(desc) .. "^^" .. text end
                end
                HeroDefense_CardsAdd(c.spell, c.rarity, c.isNew, c.rank, c.maxRank, T(c.name), T(c.tag), text)
            end
        end
        -- Prehodit karty: klient tlacitko nakresli jen nabidce, kterou prehodit jde.
        if HeroDefense_CardsReroll and canReroll then
            HeroDefense_CardsReroll(rerolls)
        end
        HeroDefense_CardsShow()
        UpdateReroll()
        return
    end
    -- Jiny klient: karty do chatu, vyber prikazem.
    for i = 1, 8 do
        local c = cards[i]
        if c then
            local r = c.rarity + 1
            DEFAULT_CHAT_FRAME:AddMessage(i .. ") |c" .. RARITY_COLOR[r] .. "[" .. RARITY[r] .. "] " .. c.name ..
                "|r " .. c.tag .. ": " .. string.gsub(string.gsub(c.text, "!", ""), "%^", " "))
        end
    end
    DEFAULT_CHAT_FRAME:AddMessage("Vyber kartu: /hdkarta a cislo karty")
    if canReroll and rerolls > 0 then
        DEFAULT_CHAT_FRAME:AddMessage("Jine karty: /hdprehodit (zbyva " .. rerolls .. ")")
    end
end

local function Pick(index)
    if not open then
        return
    end
    Close()
    Send("P;" .. index)
end

later:SetScript("OnClick", function() Close() end)
reroll:SetScript("OnClick", function()
    if open and canReroll and rerolls > 0 then
        Send("R")
    end
end)

SLASH_HERODEFENSEREROLL1 = "/hdprehodit"
SlashCmdList["HERODEFENSEREROLL"] = function()
    if open and canReroll then
        Send("R")
    end
end

SLASH_HERODEFENSECARD1 = "/hdkarta"
SlashCmdList["HERODEFENSECARD"] = function(msg)
    local n = tonumber(msg)
    if n and cards[n] then
        Pick(n - 1)
    end
end

local events = CreateFrame("Frame", "HeroDefenseSpellbookEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:SetScript("OnEvent", function()
    if event == "PLAYER_ENTERING_WORLD" then
        -- Po reloadu UI: otevrenou nabidku znovu.
        Send("K")
        return
    end
    if arg1 ~= "HD" or not arg2 then
        return
    end
    local f = split(arg2, ";")
    if f[1] == "K" then
        staging = true
        cards = {}
        category = tonumber(f[3]) or 0
    elseif f[1] == "KC" then
        local i = tonumber(f[2])
        if i then
            cards[i + 1] = {
                spell = tonumber(f[3]) or 0, rarity = tonumber(f[4]) or 0, isNew = tonumber(f[5]) or 0,
                rank = tonumber(f[6]) or 0, maxRank = tonumber(f[7]) or 0,
                name = f[8] or "?", tag = f[9] or "", text = f[10] or "",
            }
        end
    elseif f[1] == "KS" then
        staging = false
        Show()
    elseif f[1] == "KX" then
        Close()
    elseif f[1] == "KP" then
        pending = tonumber(f[2]) or 0
        UpdateNewSpell()
    elseif f[1] == "KR" then
        local count, can = tonumber(f[2]) or 0, f[3] == "1"
        -- Zeton prisel pri otevrenych kartach kouzel: tlacitko s novym poctem (karty se rozdaji znovu).
        local redraw = open and not staging and can and canReroll and count ~= rerolls
        rerolls = count
        canReroll = can
        if redraw then
            Show()
        end
    elseif f[1] == "KB" and f[2] then
        HeroDefense_PlaceSpell(tonumber(f[2]) or f[2])
    end
end)

-- Nove kouzlo na prvni volne tlacitko hlavni listy (1 az 12). Kouzlo se do knihy dostane az se
-- zpravou o nauceni, proto se zkousi az HD_PLACE_SECONDS s. Klient 1.12 tlacitka ze serveru bere jen
-- pri vstupu do sveta; PlaceAction je ulozi i na serveru.
-- Fronta: behem vlny se vybery hromadi a hrac jich vybere vic za sebou. Drive se pamatovalo jen
-- posledni kouzlo a predchozi se na listu nedostalo (test 17. 11.); kurzor obsazeny kouzlem,
-- predmetem nebo zamerovanim plosneho kouzla se jen pocka, nevzdava se.
-- Kouzlo se hleda podle cisla (server posila KB;cislo). Podle jmena to neslo: server zna jmeno nosice
-- ze Spell.dbc 3.3.5a (Epidemic je tam Death Coil), kniha ukazuje jmeno hry a kouzlo se na listu
-- nedostalo (backlog 16). Jmeno funguje dal. Kdyz kniha kouzlo jeste nema, nesmi zdrzet ostatni:
-- zkousi se cela fronta, ne jen prvni polozka, a kazda polozka ma svuj cas.
local HD_PLACE_SECONDS = 30
local placeQueue = {}       -- { name (cislo nebo jmeno), left }
function HeroDefense_PlaceSpell(name)
    table.insert(placeQueue, { name = name, left = HD_PLACE_SECONDS })
end
local placer = CreateFrame("Frame", "HeroDefenseSpellPlacer")
local placeTick = 0
placer:SetScript("OnUpdate", function()
    if table.getn(placeQueue) == 0 then
        return
    end
    placeTick = placeTick + arg1
    if placeTick < 0.2 then
        return
    end
    local step = placeTick
    placeTick = 0
    -- Cas bezi vsem; komu dosel, jde z fronty pryc (odzadu, at se indexy neposunou).
    for i = table.getn(placeQueue), 1, -1 do
        placeQueue[i].left = placeQueue[i].left - step
        if placeQueue[i].left <= 0 then
            table.remove(placeQueue, i)
        end
    end
    if table.getn(placeQueue) == 0 then
        return
    end
    if CursorHasItem() or CursorHasSpell() or (SpellIsTargeting and SpellIsTargeting()) then
        return
    end
    -- Kniha kouzel: cislo kouzla -> slot, jmeno -> posledni slot toho jmena (nejvyssi rank).
    local books = {}
    for i = 1, 300 do
        local name = GetSpellName(i, BOOKTYPE_SPELL)
        if not name then
            break
        end
        books[name] = i
        local link = GetSpellLink(i, BOOKTYPE_SPELL)
        local id = link and string.match(link, "spell:(%d+)")
        if id then
            books[tonumber(id)] = i
        end
    end
    -- Prvni polozka fronty, kterou kniha uz ma (jedno kouzlo za krok).
    for i = 1, table.getn(placeQueue) do
        local book = books[placeQueue[i].name]
        if book then
            for slot = 1, 12 do
                if not HasAction(slot) then
                    PickupSpell(book, BOOKTYPE_SPELL)
                    PlaceAction(slot)
                    ClearCursor()
                    break
                end
            end
            table.remove(placeQueue, i)
            return
        end
    end
end)

-- Vyber v klientu (klik na kartu): poslat serveru. Vybrat pozdeji v klientu: jen zavrit.
events:SetScript("OnUpdate", function()
    if not open or not HeroDefense_CardPick then
        return
    end
    HideCovered()
    if HeroDefense_CardLater and HeroDefense_CardLater() then
        open = false
        blocker:Hide()
        later:Hide()
        reroll:Hide()
        UpdateNewSpell()
        return
    end
    -- Prehodit karty v klientu: okno zustava, server posle nove karty (nebo stejne, kdyz to nejde).
    if HeroDefense_CardReroll and HeroDefense_CardReroll() then
        Send("R")
        return
    end
    local index = HeroDefense_CardPick()
    if index then
        open = false
        blocker:Hide()
        later:Hide()
        reroll:Hide()
        Send("P;" .. index)
    end
end)

-- Kniha kouzel WoW: kdyz hrdina prijde o kouzla (zacatek hry, nova sada kouzel), zmizi i cele zalozky
-- (Frost, Arcane...). Okno si ale pamatuje vybranou zalozku a stranu a pri dalsim otevreni sahne na
-- neexistujici slot: "Invalid spell slot in GetSpellTexture" (SpellBookFrame.lua). Pred kazdym
-- prekreslenim zalozku a stranu srovname na to, co hrdina opravdu ma.
local function FixSpellBook()
    if not SpellBookFrame or not GetNumSpellTabs then
        return
    end
    local tabs = GetNumSpellTabs() or 0
    local line = SpellBookFrame.selectedSkillLine or 1
    if tabs > 0 and line > tabs then
        SpellBookFrame.selectedSkillLine = 1
        line = 1
    end
    if SPELLBOOK_PAGENUMBERS and line <= tabs then
        local _, _, _, numSpells = GetSpellTabInfo(line)
        local pages = math.max(1, math.ceil((numSpells or 0) / (SPELLS_PER_PAGE or 12)))
        if (SPELLBOOK_PAGENUMBERS[line] or 1) > pages then
            SPELLBOOK_PAGENUMBERS[line] = 1
        end
    end
end

if SpellBookFrame_Update then
    local origSpellBookUpdate = SpellBookFrame_Update
    SpellBookFrame_Update = function(a1, a2, a3)
        FixSpellBook()
        return origSpellBookUpdate(a1, a2, a3)
    end
end
if SpellButton_UpdateButton then
    local origSpellButtonUpdate = SpellButton_UpdateButton
    SpellButton_UpdateButton = function(a1, a2, a3)
        FixSpellBook()
        local r1, r2 = origSpellButtonUpdate(a1, a2, a3)
        -- Policko bez kouzla: zadna ikona (v poslednim policku zustavala hneda prazdna).
        local b = a1 or this
        local n = b and b.GetName and b:GetName()
        if n then
            local label = getglobal(n .. "SpellName")
            local icon = getglobal(n .. "IconTexture")
            if icon and (not label or not label:IsShown() or (label:GetText() or "") == "") then
                icon:Hide()
            end
        end
        return r1, r2
    end
end
