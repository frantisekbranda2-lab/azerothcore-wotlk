-- Hero Defense: pauza s hlasovanim (server HdGame::ProposePause, hd_game_pause.cpp).
--
-- Pauzu i pokracovani navrhne kdokoli ve hre (tlacitko Pauza / Pokracovat na liste hradu nebo
-- /hdpauza), ostatni hlasuji v okne (Ano / Ne) nebo /hdpauza ano | ne. Projde, kdyz pro je aspon
-- 60 % hracu online ve hre. Pauza trva nejvys 5 minut, pak hra po odpoctu pokracuje sama. Behem
-- souboje s bossem pauza nejde. Pri pauze hrdina chodi, ale nebojuje (krome duelu), a nestavi se.
--
-- Stejnym hlasovanim jde start hry z lobby a ukonceni rozehrane hry (changelog 70): start navrhne
-- tlacitko Start hry v okne Statistiky, ukonceni tlacitko Ukoncit hru na liste hradu (nebo
-- /hdkonec). Jediny hrac online rozhoduje sam, bez hlasovani.
--
-- Server posila kazdou sekundu (a pri zmene):
--   PZ;pauza 0/1;zbyva pauzy s;pokracuje za s;hlasovani 0/P/R/S/E;navrhuje;pro;proti;potreba;zbyva s;muj hlas -1/0/1;hra bezi 0/1
-- Hlasovani: P pauza, R pokracovani, S start hry, E ukonceni hry.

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

local state = nil       -- posledni zprava PZ (pole)
local stateAt = 0       -- GetTime() posledni zpravy

-- ---- tlacitko na liste hradu (vlevo od Statistiky) ------------------------------------------

local button
if HeroDefenseBar and HeroDefenseStatsButton then
    button = CreateFrame("Button", "HeroDefensePauseButton", HeroDefenseBar, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(button)
    button:SetWidth(96)
    button:SetHeight(HeroDefenseStatsButton:GetHeight())
    button:SetPoint("RIGHT", HeroDefenseStatsButton, "LEFT", -6, 0)
    button:SetText("Pauza")
    button:SetScript("OnClick", function() Send("PZ") end)
    button:Hide()
end

-- ---- tlacitko Ukoncit hru (vlevo od Pauzy) ---------------------------------------------------
-- Ukonceni se potvrzuje: jediny hrac tim hru ukonci hned, vice hracu o nem hlasuje.

StaticPopupDialogs["HERODEFENSE_END_GAME"] = {
    text = "Ukoncit rozehranou hru? Vice hracu o tom hlasuje.",
    button1 = "Ukoncit hru",
    button2 = "Zpet",
    OnAccept = function() Send("end") end,
    timeout = 0,
    whileDead = 1,
    hideOnEscape = 1,
}

local endButton
if button then
    endButton = CreateFrame("Button", "HeroDefenseEndButton", HeroDefenseBar, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(endButton)
    endButton:SetWidth(108)
    endButton:SetHeight(button:GetHeight())
    endButton:SetPoint("RIGHT", button, "LEFT", -6, 0)
    endButton:SetText("Ukoncit hru")
    endButton:SetScript("OnClick", function() StaticPopup_Show("HERODEFENSE_END_GAME") end)
    endButton:Hide()
    -- Stav vlny vpravo konci u tlacitek (jinak by do nich narazel).
    if HeroDefenseBar.status then
        HeroDefenseBar.status:ClearAllPoints()
        HeroDefenseBar.status:SetPoint("RIGHT", endButton, "LEFT", -10, 0)
    end
end

-- ---- okno hlasovani -------------------------------------------------------------------------

local vote = CreateFrame("Frame", "HeroDefensePauseVote", UIParent)
vote:SetWidth(330)
vote:SetHeight(104)
vote:SetPoint("TOP", UIParent, "TOP", 0, -140)
vote:SetFrameStrata("DIALOG")
HeroDefense_Skin(vote)
vote:EnableMouse(true)
vote:Hide()

vote.title = vote:CreateFontString(nil, "OVERLAY", "GameFontNormal")
vote.title:SetText("Hlasovani")
HeroDefense_SkinTitle(vote, vote.title)

vote.what = vote:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
vote.what:SetPoint("TOP", vote, "TOP", 0, -22)
vote.count = vote:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
vote.count:SetPoint("TOP", vote.what, "BOTTOM", 0, -6)

vote.yes = CreateFrame("Button", "HeroDefensePauseYes", vote, "UIPanelButtonTemplate")
HeroDefense_StyleButton(vote.yes)
vote.yes:SetWidth(110)
vote.yes:SetHeight(24)
vote.yes:SetPoint("BOTTOMRIGHT", vote, "BOTTOM", -6, 14)
vote.yes:SetText("Ano")
vote.yes:SetScript("OnClick", function() Send("PV;1") end)

vote.no = CreateFrame("Button", "HeroDefensePauseNo", vote, "UIPanelButtonTemplate")
HeroDefense_StyleButton(vote.no)
vote.no:SetWidth(110)
vote.no:SetHeight(24)
vote.no:SetPoint("BOTTOMLEFT", vote, "BOTTOM", 6, 14)
vote.no:SetText("Ne")
vote.no:SetScript("OnClick", function() Send("PV;0") end)

-- ---- napis PAUZA ----------------------------------------------------------------------------

local overlay = CreateFrame("Frame", "HeroDefensePauseOverlay", UIParent)
overlay:SetWidth(600)
overlay:SetHeight(90)
overlay:SetPoint("CENTER", UIParent, "CENTER", 0, 120)
overlay:SetFrameStrata("HIGH")
overlay:Hide()
overlay.big = overlay:CreateFontString(nil, "OVERLAY", "GameFontNormalHuge")
overlay.big:SetPoint("TOP", overlay, "TOP", 0, 0)
overlay.big:SetText("PAUZA")
overlay.big:SetTextColor(1, 0.82, 0)
overlay.sub = overlay:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
overlay.sub:SetPoint("TOP", overlay.big, "BOTTOM", 0, -8)

-- ---- zobrazeni stavu ------------------------------------------------------------------------

local function Clock(s)
    s = tonumber(s) or 0
    return string.format("%d:%02d", math.floor(s / 60), math.fmod(s, 60))
end

local function Refresh()
    local live = state and GetTime() - stateAt < 3
    if not live then
        if button then button:Hide() end
        if endButton then endButton:Hide() end
        StaticPopup_Hide("HERODEFENSE_END_GAME")
        vote:Hide()
        overlay:Hide()
        return
    end
    local paused = state[2] == "1"
    local resumeIn = tonumber(state[4]) or 0
    local kind = state[5]

    -- Pauza a ukonceni jen v rozehrane hre (v lobby chodi stav jen kvuli hlasovani o startu).
    local running = state[12] ~= "0"
    if button then
        button:SetText(paused and "Pokracovat" or "Pauza")
        if running then button:Show() else button:Hide() end
    end
    if endButton then
        if running then
            endButton:Show()
        else
            endButton:Hide()
            StaticPopup_Hide("HERODEFENSE_END_GAME")
        end
    end

    if paused then
        if resumeIn > 0 then
            overlay.sub:SetText("Hra pokracuje za " .. resumeIn .. " s")
        else
            overlay.sub:SetText("Zbyva " .. Clock(state[3]) .. "  -  pokracovat: tlacitko Pokracovat nebo /hdpauza")
        end
        overlay:Show()
    else
        overlay:Hide()
    end

    local VOTE_TEXT = { P = " navrhuje pauzu", R = " navrhuje pokracovat", S = " navrhuje spustit hru", E = " navrhuje ukoncit hru" }
    if VOTE_TEXT[kind] then
        local who = state[6] or "?"
        vote.what:SetText(who .. VOTE_TEXT[kind])
        vote.count:SetText("|cff20ff20Pro " .. (state[7] or 0) .. "|r   |cffff4040Proti " .. (state[8] or 0) ..
            "|r   potreba " .. (state[9] or "?") .. "   (" .. (state[10] or 0) .. " s)")
        local mine = state[11]
        if mine == "1" then vote.yes:Disable() else vote.yes:Enable() end
        if mine == "0" then vote.no:Disable() else vote.no:Enable() end
        vote:Show()
    else
        vote:Hide()
    end
end

local events = CreateFrame("Frame", "HeroDefensePauseEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "PZ;" then
        return
    end
    state = split(arg2, ";")
    stateAt = GetTime()
    Refresh()
end)
-- Bez zprav (konec hry, odpojeni) se vse do 3 s schova.
local tick = 0
events:SetScript("OnUpdate", function()
    tick = tick + arg1
    if tick < 0.5 then return end
    tick = 0
    if state and GetTime() - stateAt >= 3 then
        state = nil
        Refresh()
    end
end)

SLASH_HERODEFENSEEND1 = "/hdkonec"
SLASH_HERODEFENSEEND2 = "/hdend"
SlashCmdList["HERODEFENSEEND"] = function() StaticPopup_Show("HERODEFENSE_END_GAME") end

SLASH_HERODEFENSEPAUSE1 = "/hdpauza"
SLASH_HERODEFENSEPAUSE2 = "/hdpause"
SlashCmdList["HERODEFENSEPAUSE"] = function(msg)
    msg = string.lower(msg or "")
    if msg == "ano" or msg == "yes" or msg == "a" then
        Send("PV;1")
    elseif msg == "ne" or msg == "no" or msg == "n" then
        Send("PV;0")
    else
        Send("PZ")
    end
end
