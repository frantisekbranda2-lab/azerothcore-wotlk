-- Hero Defense: dotazy lobby ve hre (changelog 45, protokol v src/hd_lobby.h).
-- Lobby (skupina uctu s vlastni instanci hry) se sklada v hlavnim menu. Hraci, ktery uz je ve
-- hre, prijdou jen udalosti:
--   LBI;lobby;vlastnik    pozvanka do ciziho lobby (prijetim hrac odejde do menu a z nej do nove hry)
--   LBQ;ucet;hrdina       zadost o vstup do meho lobby (jen vlastnikovi)
-- Odpoved jde serveru prikazem addonu "LB;A;lobby" / "LB;D;lobby" / "LB;Y;ucet" / "LB;X;ucet".

local queue = {}        -- cekajici dotazy: { key, title, text, yes, no }
local current = nil

local function split(s)
    local t = {}
    local start = 1
    while true do
        local i = string.find(s, ";", start, 1)
        if not i then
            table.insert(t, string.sub(s, start))
            return t
        end
        table.insert(t, string.sub(s, start, i - 1))
        start = i + 1
    end
end

local ask = CreateFrame("Frame", "HeroDefenseLobbyAsk", UIParent)
ask:SetWidth(360)
ask:SetHeight(118)
ask:SetPoint("TOP", UIParent, "TOP", 0, -250)
ask:SetFrameStrata("DIALOG")
HeroDefense_Skin(ask)
ask:EnableMouse(true)
ask:Hide()

ask.title = ask:CreateFontString(nil, "OVERLAY", "GameFontNormal")
ask.title:SetText("Lobby")
HeroDefense_SkinTitle(ask, ask.title)

ask.text = ask:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
ask.text:SetPoint("TOP", ask, "TOP", 0, -24)
ask.text:SetWidth(320)

ask.yes = CreateFrame("Button", "HeroDefenseLobbyAskYes", ask, "UIPanelButtonTemplate")
HeroDefense_StyleButton(ask.yes)
ask.yes:SetWidth(120)
ask.yes:SetHeight(24)
ask.yes:SetPoint("BOTTOMRIGHT", ask, "BOTTOM", -6, 14)
ask.yes:SetText("Prijmout")

ask.no = CreateFrame("Button", "HeroDefenseLobbyAskNo", ask, "UIPanelButtonTemplate")
HeroDefense_StyleButton(ask.no)
ask.no:SetWidth(120)
ask.no:SetHeight(24)
ask.no:SetPoint("BOTTOMLEFT", ask, "BOTTOM", 6, 14)
ask.no:SetText("Odmitnout")

local function Next()
    current = table.remove(queue, 1)
    if not current then
        ask:Hide()
        return
    end
    ask.title:SetText(current.title)
    ask.text:SetText(current.text)
    ask:Show()
end

local function Answer(yes)
    if current then
        SendAddonMessage("HD", "LB;" .. (yes and current.yes or current.no), "PARTY")
    end
    Next()
end
ask.yes:SetScript("OnClick", function() Answer(true) end)
ask.no:SetScript("OnClick", function() Answer(false) end)

local function Push(entry)
    if current and current.key == entry.key then
        return
    end
    for _, e in ipairs(queue) do
        if e.key == entry.key then
            return
        end
    end
    table.insert(queue, entry)
    if not current then
        Next()
    end
end

local events = CreateFrame("Frame", "HeroDefenseLobbyAskEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 then
        return
    end
    local f = split(arg2)
    if f[1] == "LBI" and f[2] then
        Push({
            key = "I" .. f[2], title = "Pozvanka do lobby",
            text = (f[3] or "?") .. " te zve do sveho lobby. Prijetim odejdes z teto hry do menu.",
            yes = "A;" .. f[2], no = "D;" .. f[2],
        })
    elseif f[1] == "LBQ" and f[2] then
        Push({
            key = "Q" .. f[2], title = "Zadost o vstup",
            text = f[2] .. ((f[3] and f[3] ~= "") and (" (" .. f[3] .. ")") or "") .. " zada o vstup do tveho lobby.",
            yes = "Y;" .. f[2], no = "X;" .. f[2],
        })
    end
end)
