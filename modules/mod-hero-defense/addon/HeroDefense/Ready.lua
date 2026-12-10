-- Hero Defense: tlacitko READY (server HdGame::ToggleReady, hd_game_client.cpp; backlog 69).
--
-- Ve stavebni fazi (odpocet do dalsi vlny, i pred prvni vlnou) je pod listou hradu tlacitko READY
-- s poctem pripravenych hracu. Kdyz ho zmacknou vsichni hraci online ve hre, dalsi vlna zacne hned,
-- bez cekani na konec odpoctu. Druhy stisk pripravenost vezme zpet. Jde to i prikazem /hdready.
--
-- Server posila kazdou sekundu (a hned pri zmene):
--   RD;ukazat 0/1;pripraveno;hracu online ve hre;ja 0/1
-- Addon posila "RD" (prepnout).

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

local function Send()
    SendAddonMessage("HD", "RD", "PARTY")
end

local state = nil       -- posledni zprava RD (pole)
local stateAt = 0       -- GetTime() posledni zpravy

-- Tlacitko visi pod listou hradu (jeji dite: hybe se a schovava s ni). Bannery oznameni se radi pod
-- nej (HeroDefense.lua, NOTICE_ANCHORS).
local button
if HeroDefenseBar then
    button = CreateFrame("Button", "HeroDefenseReady", HeroDefenseBar, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(button, 170)
    button:SetPoint("TOP", HeroDefenseBar, "BOTTOM", 0, 1)     -- prisazene k liste hradu (visi z ni)
    button:SetText("Pripraven")
    button:SetScript("OnClick", Send)
    button:SetScript("OnEnter", function()
        GameTooltip:SetOwner(this, "ANCHOR_BOTTOM")
        GameTooltip:SetText("Pripraven")
        GameTooltip:AddLine("Jsi pripraven na dalsi vlnu. Kdyz to zmacknou vsichni hraci, vlna zacne hned.", 1, 0.82, 0, 1)
        GameTooltip:AddLine("Druhy stisk to vezme zpet.", 0.7, 0.7, 0.7, 1)
        GameTooltip:Show()
    end)
    button:SetScript("OnLeave", function() GameTooltip:Hide() end)
    button:Hide()
end

local function Refresh()
    if not button then
        return
    end
    if not state or state[2] ~= "1" then
        button:Hide()
        return
    end
    local count = tonumber(state[3]) or 0
    local players = tonumber(state[4]) or 0
    if state[5] == "1" then
        button:SetText("|cff20ff20Pripraven|r   " .. count .. " / " .. players)
    else
        button:SetText("Pripraven?   " .. count .. " / " .. players)
    end
    button:Show()
end

local events = CreateFrame("Frame", "HeroDefenseReadyEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "RD;" then
        return
    end
    state = split(arg2, ";")
    stateAt = GetTime()
    Refresh()
end)
-- Bez zprav (konec hry, odpojeni) se tlacitko do 3 s schova.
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

SLASH_HERODEFENSEREADY1 = "/hdready"
SLASH_HERODEFENSEREADY2 = "/ready"
SlashCmdList["HERODEFENSEREADY"] = Send
