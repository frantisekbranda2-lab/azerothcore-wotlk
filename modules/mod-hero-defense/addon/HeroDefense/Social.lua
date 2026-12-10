-- Hero Defense: okno Hraci ve hre (changelog 47, protokol v src/hd_lobby.h).
-- Dve zalozky: Online (vsichni prihlaseni hraci, i ti v menu a v jinych hrach) a Pratele (i
-- odpojeni). U hrace jde zacit chat (sepot hrdinovi, jen kdyz je ve hre), poslat pozvanku do
-- meho lobby a pridat ho do pratel nebo z nich odebrat; pritele jde pridat i jmenem uctu.
-- Pratele jsou v seznamu online vzdy prvni, podle abecedy. Okno otevira tlacitko Hraci u chatu,
-- klavesa spolecenskeho okna (O) a /hraci.
--
-- Okno se serveru pta prikazem addonu "LB;S", dokud je otevrene; odpoved jsou radky addonu:
--   LBB;moje lobby                                zacatek
--   LBO;ucet;hrdina;class;lobby;stav;znak;pritel  hrac online (stav 1 menu, 2 hra; znak 1 = pozvan)
--   LBF;ucet;hrdina;class;lobby;stav;znak         pritel (stav 0 = odpojen)
--   LBE                                           konec
-- Prikazy: "LB;I;ucet" pozvat, "LB;F;ucet" pridat do pratel, "LB;U;ucet" odebrat.

local ROWS = 10
local ROW_H = 24
local WIDTH = 500
local POLL_SECONDS = 3
local TAB_ONLINE, TAB_FRIENDS = 1, 2

local CLASS_NAME = { [1] = "Melee", [3] = "Ranged", [7] = "Support", [8] = "Spell", [9] = "Summon" }
local STATE_TEXT = { [0] = "odpojen", [1] = "v menu", [2] = "ve hre" }
local STATE_COLOR = { [0] = { 0.5, 0.5, 0.5 }, [1] = { 1, 1, 1 }, [2] = { 0.4, 1, 0.4 } }

local S = { lobby = 0, online = {}, friends = {} }
local incoming
local activeTab = TAB_ONLINE
local offset = 0
local Redraw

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

local sinceSend = 0
local function Send(command)
    sinceSend = 0
    SendAddonMessage("HD", "LB;" .. command, "PARTY")
end

-- ---- okno -----------------------------------------------------------------------------

local frame = CreateFrame("Frame", "HeroDefenseSocial", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(92 + ROWS * (ROW_H + 2) + 40)
frame:SetPoint("CENTER", UIParent, "CENTER", 0, 40)
frame:SetFrameStrata("HIGH")
HeroDefense_Skin(frame)
frame:EnableMouse(true)
frame:EnableMouseWheel(true)
frame:Hide()

frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
frame.title:SetText("Hraci")
HeroDefense_SkinTitle(frame, frame.title)

local close = CreateFrame("Button", "HeroDefenseSocialClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)
close:SetScript("OnClick", function() frame:Hide() end)

local tabs = {}
for i = 1, 2 do
    local b = CreateFrame("Button", "HeroDefenseSocialTab" .. i, frame, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(b, 150)
    b:SetPoint("TOPLEFT", frame, "TOPLEFT", 14 + (i - 1) * 156, -22)
    b:SetScript("OnClick", function()
        activeTab = i
        offset = 0
        Redraw()
    end)
    tabs[i] = b
end

local info = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
info:SetPoint("TOPLEFT", frame, "TOPLEFT", 16, -52)
info:SetWidth(WIDTH - 32)
info:SetJustifyH("LEFT")

-- Radek: ucet, hrdina a stav, vpravo tri tlacitka (Chat, Pozvat, pratele).
local rows = {}
for i = 1, ROWS do
    local r = CreateFrame("Frame", "HeroDefenseSocialRow" .. i, frame)
    r:SetWidth(WIDTH - 28)
    r:SetHeight(ROW_H)
    r:SetPoint("TOPLEFT", frame, "TOPLEFT", 14, -70 - (i - 1) * (ROW_H + 2))
    r.bg = r:CreateTexture(nil, "BACKGROUND")
    r.bg:SetAllPoints(r)
    r.bg:SetTexture("Interface\\Buttons\\WHITE8X8")
    r.bg:SetVertexColor(1, 1, 1, math.fmod(i, 2) == 0 and 0.03 or 0.07)
    r.name = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.name:SetPoint("LEFT", r, "LEFT", 6, 0)
    r.name:SetWidth(120)
    r.name:SetJustifyH("LEFT")
    r.hero = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.hero:SetPoint("LEFT", r, "LEFT", 130, 0)
    r.hero:SetWidth(140)
    r.hero:SetJustifyH("LEFT")
    r.buttons = {}
    local right = -2
    for j, width in ipairs({ 66, 60, 48 }) do
        local b = CreateFrame("Button", "HeroDefenseSocialRow" .. i .. "B" .. j, r, "UIPanelButtonTemplate")
        HeroDefense_StyleButton(b, width)
        b:SetHeight(20)
        b:SetPoint("RIGHT", r, "RIGHT", right, 0)
        right = right - width - 3
        b:Hide()
        r.buttons[j] = b
    end
    r:Hide()
    rows[i] = r
end

local more = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
more:SetPoint("BOTTOMRIGHT", frame, "BOTTOMRIGHT", -16, 20)

-- Pridani pritele jmenem uctu (zalozka Pratele).
local add = CreateFrame("EditBox", "HeroDefenseSocialAdd", frame, "InputBoxTemplate")
add:SetWidth(150)
add:SetHeight(20)
add:SetPoint("BOTTOMLEFT", frame, "BOTTOMLEFT", 22, 14)
add:SetAutoFocus(false)
add:SetMaxLetters(24)
local addButton = CreateFrame("Button", "HeroDefenseSocialAddButton", frame, "UIPanelButtonTemplate")
HeroDefense_StyleButton(addButton, 110)
addButton:SetPoint("LEFT", add, "RIGHT", 8, 0)
addButton:SetText("Pridat pritele")
local function AddByName()
    local name = add:GetText() or ""
    name = string.gsub(name, "[^%w_%-]", "")
    if name ~= "" then
        Send("F;" .. name)
    end
    add:SetText("")
    add:ClearFocus()
end
addButton:SetScript("OnClick", AddByName)
add:SetScript("OnEnterPressed", AddByName)
add:SetScript("OnEscapePressed", function() this:ClearFocus() end)

-- ---- vykresleni -----------------------------------------------------------------------

local function SetButton(b, text, onClick)
    if not text then
        b:Hide()
        return
    end
    b:SetText(text)
    if onClick then
        b:SetScript("OnClick", onClick)
        b:Enable()
    else
        b:SetScript("OnClick", function() end)
        b:Disable()
    end
    b:Show()
end

-- Pratele (na zalozce Pratele pripojeni) prvni, pak podle abecedy.
local function Order(a, b)
    if a.first ~= b.first then return a.first end
    return string.lower(a.name) < string.lower(b.name)
end

local function Whisper(hero)
    ChatFrame_OpenChat("/w " .. hero .. " ", DEFAULT_CHAT_FRAME)
end

Redraw = function()
    local list = {}
    if activeTab == TAB_ONLINE then
        for _, e in ipairs(S.online) do
            e.first = e.friend
            table.insert(list, e)
        end
        info:SetText("Vsichni prihlaseni hraci. Pratele jsou prvni.")
        add:Hide()
        addButton:Hide()
    else
        for _, e in ipairs(S.friends) do
            e.first = e.state > 0
            table.insert(list, e)
        end
        info:SetText(table.getn(list) == 0 and "Zadne pratele zatim nemas. Pridej je ze zalozky Online, nebo dole jmenem uctu."
            or "Tvoji pratele; odpojeni jsou sedi.")
        add:Show()
        addButton:Show()
    end
    table.sort(list, Order)
    tabs[TAB_ONLINE]:SetText("Online (" .. table.getn(S.online) .. ")")
    tabs[TAB_FRIENDS]:SetText("Pratele (" .. table.getn(S.friends) .. ")")
    for i = 1, 2 do
        if i == activeTab then tabs[i]:LockHighlight() else tabs[i]:UnlockHighlight() end
    end

    local total = table.getn(list)
    if offset > total - ROWS then offset = total - ROWS end
    if offset < 0 then offset = 0 end
    for i = 1, ROWS do
        local r, e = rows[i], list[offset + i]
        if not e then
            r:Hide()
        else
            local isFriend = activeTab == TAB_FRIENDS or e.friend
            r.name:SetText(e.name)
            if isFriend and e.state > 0 then
                r.name:SetTextColor(1, 0.82, 0)
            elseif e.state == 0 then
                r.name:SetTextColor(0.5, 0.5, 0.5)
            else
                r.name:SetTextColor(1, 1, 1)
            end
            local hero = (e.hero and e.hero ~= "") and e.hero or nil
            local class = CLASS_NAME[e.class or 0]
            r.hero:SetText((hero and (hero .. (class and (" - " .. class) or "") .. ", ") or "") .. (STATE_TEXT[e.state] or ""))
            local c = STATE_COLOR[e.state] or STATE_COLOR[1]
            r.hero:SetTextColor(c[1], c[2], c[3])

            local name = e.name
            -- 1 pratele, 2 pozvanka do lobby, 3 chat (zprava doleva).
            if isFriend then
                SetButton(r.buttons[1], "Odebrat", function() Send("U;" .. name) end)
            else
                SetButton(r.buttons[1], "Pritel +", function() Send("F;" .. name) end)
            end
            if e.state == 0 or (S.lobby > 0 and e.lobby == S.lobby) then
                SetButton(r.buttons[2])
            elseif e.invited then
                SetButton(r.buttons[2], "Pozvan")
            else
                SetButton(r.buttons[2], "Pozvat", function() Send("I;" .. name) end)
            end
            if e.state == 2 and hero then
                SetButton(r.buttons[3], "Chat", function() Whisper(hero) end)
            else
                SetButton(r.buttons[3])
            end
            r:Show()
        end
    end
    if total > ROWS then
        more:SetText((offset + 1) .. " - " .. math.min(offset + ROWS, total) .. " z " .. total .. "  -  dalsi koleckem mysi")
    else
        more:SetText("")
    end
end

frame:SetScript("OnMouseWheel", function()
    offset = offset - (arg1 or 0)
    Redraw()
end)

-- ---- data a dotazovani ----------------------------------------------------------------

local events = CreateFrame("Frame", "HeroDefenseSocialEvents")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 then
        return
    end
    local f = split(arg2)
    if f[1] == "LBB" then
        incoming = { lobby = tonumber(f[2]) or 0, online = {}, friends = {} }
    elseif not incoming then
        return
    elseif f[1] == "LBO" then
        table.insert(incoming.online, {
            name = f[2] or "?", hero = f[3], class = tonumber(f[4]) or 0, lobby = tonumber(f[5]) or 0,
            state = tonumber(f[6]) or 0, invited = f[7] == "1", friend = f[8] == "1",
        })
    elseif f[1] == "LBF" then
        table.insert(incoming.friends, {
            name = f[2] or "?", hero = f[3], class = tonumber(f[4]) or 0, lobby = tonumber(f[5]) or 0,
            state = tonumber(f[6]) or 0, invited = f[7] == "1",
        })
    elseif f[1] == "LBE" then
        S = incoming
        incoming = nil
        if frame:IsShown() then Redraw() end
    end
end)

frame:SetScript("OnUpdate", function()
    sinceSend = sinceSend + (arg1 or 0.02)
    if sinceSend >= POLL_SECONDS then
        Send("S")
    end
end)

function HeroDefense_ToggleSocial()
    if frame:IsShown() then
        frame:Hide()
    else
        Redraw()
        frame:Show()
        Send("S")
    end
end

-- Klavesa spolecenskeho okna WoW (O) otevira nase okno (Layout.lua ji jinak vypina).
ToggleFriendsFrame = function() HeroDefense_ToggleSocial() end
SLASH_HERODEFENSESOCIAL1 = "/hraci"
SlashCmdList["HERODEFENSESOCIAL"] = function() HeroDefense_ToggleSocial() end

-- Tlacitko v pravem hornim rohu okna chatu.
if HeroDefenseChatPanel then
    local open = CreateFrame("Button", "HeroDefenseSocialButton", UIParent, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(open, 56)
    open:SetHeight(18)
    open:SetFrameStrata("LOW")
    open:SetPoint("TOPRIGHT", HeroDefenseChatPanel, "TOPRIGHT", -6, -5)
    open:SetText("Hraci")
    open:SetScript("OnClick", function() HeroDefense_ToggleSocial() end)
end
