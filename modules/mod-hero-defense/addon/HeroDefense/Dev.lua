-- Hero Defense: vyvojarske okno (test a cheaty). /hdcheat ho otevre a zavre.
--
-- Nahrazuje NPC u hradu (strazce s testem vln, dva Testeri s cheaty a teleportem, obchodnici pro
-- test itemu): ta uz server nestavi, aby testovaci volby nemeli hraci. Okno i kazdou volbu povoli
-- jen server, a to jen uctu s GM pravy (account set gmlevel JMENO 3 a vic, hd_hooks.cpp
-- HdDevCommand). Ostatnim server okno neotevre a hlasi to v banneru.
--
-- Addon posila serveru: DEV;open (otevrit), DEV;prikaz (wave, boss, reset, next, kill, castle,
-- demolish, stress, bounds, shapes, arenas;N, lvl;1, lvl;5, gold, luck, tp;castle, tp;arena, jump;N,
-- vendor;druh). Server odpovi DV;open, kdyz smi.
-- Predmety: obchodnik daneho druhu se objevi kousek pred tebou na 3 minuty a obchod se otevre sam;
-- obchodovat s nim smi jen vyvojar.

local WIDTH = 540
local PAD = 16
local BTN_H = 22
local GAP = 6
local COLS = 4
local BTN_W = (WIDTH - 2 * PAD - (COLS - 1) * GAP) / COLS

local function Send(cmd)
    SendAddonMessage("HD", "DEV;" .. cmd, "PARTY")
end

local frame = CreateFrame("Frame", "HeroDefenseDev", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(100)
frame:SetPoint("CENTER", UIParent, "CENTER", 0, 40)
frame:SetFrameStrata("DIALOG")
HeroDefense_Skin(frame)
frame:EnableMouse(true)
frame:Hide()
table.insert(UISpecialFrames, "HeroDefenseDev")     -- Esc zavre

frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
frame.title:SetText("Vyvojar: test a cheaty")
HeroDefense_SkinTitle(frame, frame.title)

local close = CreateFrame("Button", "HeroDefenseDevClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)

local y = -18           -- dalsi radek odshora
local count = 0         -- tlacitek (jmena HeroDefenseDevB1...)

local function Header(text)
    y = y - 10
    local h = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
    h:SetPoint("TOPLEFT", frame, "TOPLEFT", PAD, y)
    h:SetText(text)
    h:SetTextColor(1, 0.82, 0)
    y = y - 16
end

local function Button(text, cmd, x, w, tip)
    count = count + 1
    local b = CreateFrame("Button", "HeroDefenseDevB" .. count, frame, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(b, w)
    b:SetHeight(BTN_H)
    b:SetPoint("TOPLEFT", frame, "TOPLEFT", x, y)
    b:SetText(text)
    local c = cmd
    b:SetScript("OnClick", function() Send(c) end)
    if tip then
        local t = tip
        b:SetScript("OnEnter", function()
            GameTooltip:SetOwner(this, "ANCHOR_TOP")
            GameTooltip:SetText(t, 1, 1, 1, 1, 1)
            GameTooltip:Show()
        end)
        b:SetScript("OnLeave", function() GameTooltip:Hide() end)
    end
    return b
end

-- Rada tlacitek po COLS (posledni rada muze byt kratsi). items = { {text, cmd, tip}, ... }
local function Grid(items, cols, w)
    cols = cols or COLS
    w = w or BTN_W
    local col = 0
    for i = 1, table.getn(items) do
        local it = items[i]
        Button(it[1], it[2], PAD + col * (w + GAP), w, it[3])
        col = col + 1
        if col >= cols then
            col = 0
            y = y - BTN_H - GAP
        end
    end
    if col > 0 then
        y = y - BTN_H - GAP
    end
end

Header("Hra a vlny")
Grid({
    { "Spustit vlnu", "wave", "Spusti dalsi vlnu hned (i mimo hru)." },
    { "Boss kolo", "boss", "Test souboje s bossem." },
    { "Dalsi vlna hned", "next", "Ve hre: konec stavebni faze, vlna jde hned." },
    { "Zabit vlnu", "kill", "Zabije soucasnou vlnu (boss = vyhra)." },
    { "Zrusit vlnu", "reset", "Zrusi vlnu a obnovi hrad na plne HP." },
    { "Hrad na 1 HP", "castle", "Test prohry." },
    { "Odstranit jednotky", "demolish", "Odstrani vsechny jednotky vsech hracu." },
    { "Zatezovy test", "stress", "8 aren plnych vezi + 35 nepratel v kazde." },
    { "Rohy aren", "bounds", "Zobrazi / skryje rohy aren." },
    { "Varovani na zemi", "shapes", "Ukazka varovani mechanik bosse kolem tebe." },
})

Header("Pocet aren (jen mimo hru, ve hre podle hracu)")
Grid({
    { "1 arena", "arenas;1" },
    { "4 areny", "arenas;4" },
    { "Vsech 8 aren", "arenas;8" },
    { "Vypnout areny", "arenas;0" },
})

Header("Hrdina")
Grid({
    { "+1 level", "lvl;1" },
    { "+5 levelu", "lvl;5" },
    { "+100 goldu", "gold" },
    { "+25 stesti", "luck", "Stesti do konce hry (lepsi karty a korist)." },
    { "Teleport k hradu", "tp;castle" },
    { "Teleport k arene", "tp;arena", "K vychodu tve areny (mimo hru k prvni)." },
})

Header("Skok na vlnu (bossove 10, 20, 30)")
do
    local items = {}
    for i = 1, 30 do
        local label = tostring(i)
        if i == 10 or i == 20 or i == 30 then
            label = "|cffff5050" .. i .. "|r"
        end
        table.insert(items, { label, "jump;" .. i })
    end
    local cols = 10
    Grid(items, cols, (WIDTH - 2 * PAD - (cols - 1) * GAP) / cols)
end

Header("Predmety: obchodnik se objevi pred tebou (3 min)")
Grid({
    { "Helmy", "vendor;0" },
    { "Hrudniky", "vendor;1" },
    { "Nohy", "vendor;2" },
    { "Boty", "vendor;3" },
    { "Prsteny", "vendor;4" },
    { "Zbrane", "vendor;5" },
    { "Luky a pusky", "vendor;6" },
    { "Stity", "vendor;7" },
    { "Trinkety", "vendor;8" },
    { "Legendary", "vendor;9" },
})

frame:SetHeight(-y + PAD - GAP)

-- Server povolil (DV;open): okno se otevre.
local events = CreateFrame("Frame")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 == "HD" and arg2 == "DV;open" then
        frame:Show()
    end
end)

SLASH_HDCHEAT1 = "/hdcheat"
SlashCmdList["HDCHEAT"] = function()
    if frame:IsShown() then
        frame:Hide()
    else
        Send("open")
    end
end
