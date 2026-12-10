-- Hero Defense: chat ve stejnem ramu jako ostatni okna (ram dialogu, banner "Chat").
-- Bez zalozek a druhych oken (combat log), bez tlacitek menu a sipek (rolovani koleckem),
-- bez kanalu (General, Trade, LocalDefense...) a zprav, ktere ve hre nejsou potreba
-- (reputace, honor, dovednosti, profese, AFK/DND). Zustava: rec, party, raid, sepot, guild,
-- systemove zpravy (souhrn vlny), NPC, loot a goldy. Okno jde presunout za ram (Frames.lua).

local WIDTH, HEIGHT = 290, 200

local panel = CreateFrame("Frame", "HeroDefenseChatPanel", UIParent)
panel:SetWidth(WIDTH)
panel:SetHeight(HEIGHT)
panel:SetPoint("BOTTOMLEFT", UIParent, "BOTTOMLEFT", 12, 12)    -- okraj 12 px jako ostatni okna
HeroDefense_Skin(panel)
panel:SetFrameStrata("BACKGROUND")

local title = panel:CreateFontString(nil, "OVERLAY", "GameFontNormal")
title:SetText("Chat")
HeroDefense_SkinTitle(panel, title)

-- Statistiky hracu nad chatem (levy sloupec): vpravo dole narazely do spodni listy a na uzsich
-- obrazovkach i do chatu. Ukotvene k chatu, takze se s nim presouvaji (dokud je hrac nepresune zvlast).
if HeroDefenseStats then
    HeroDefenseStats:ClearAllPoints()
    HeroDefenseStats:SetPoint("BOTTOMLEFT", panel, "TOPLEFT", 0, 20)     -- 20 = banner nadpisu
end

local function Kill(name)
    local f = getglobal(name)
    if f then
        f:Hide()
        f.Show = function() end
    end
end

-- Zpravy, ktere ve hre nejsou potreba.
local REMOVED_GROUPS = {
    "CHANNEL", "COMBAT_FACTION_CHANGE", "COMBAT_HONOR_GAIN", "SKILL", "TRADESKILLS", "OPENING",
    "PET_INFO", "COMBAT_MISC_INFO", "BG_HORDE", "BG_ALLIANCE", "BG_NEUTRAL", "AFK", "DND", "IGNORED",
}
-- Kanaly, do kterych klient vstupuje sam (zona, obchod...).
local CHANNELS = { "General", "Trade", "LocalDefense", "WorldDefense", "LookingForGroup", "GuildRecruitment" }

-- Text chatu a pole pro psani prilepene k panelu. Klient si polohu ChatFrame1 sam obnovuje
-- (ulozena poloha okna chatu) a ukotvi ho k obrazovce: pak pri presunu panelu text zustaval na miste.
local function Anchor()
    local chat = ChatFrame1
    if not chat then return end
    chat:ClearAllPoints()
    chat:SetPoint("TOPLEFT", panel, "TOPLEFT", 16, -26)
    chat:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -16, 40)
    if chat.SetUserPlaced then chat:SetUserPlaced(false) end
    if ChatFrameEditBox then
        ChatFrameEditBox:ClearAllPoints()
        ChatFrameEditBox:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", 8, 8)
        ChatFrameEditBox:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -8, 8)
    end
end

local function Anchored(f)
    if not f then return true end
    for i = 1, (f.GetNumPoints and f:GetNumPoints() or 1) do
        local _, rel = f:GetPoint(i)
        if rel ~= panel then return false end
    end
    return true
end

local function Layout()
    local chat = ChatFrame1
    if not chat then return end

    -- Zalozky, dalsi okna a tlacitka pryc.
    for i = 1, 7 do
        Kill("ChatFrame" .. i .. "Tab")
        if i > 1 then Kill("ChatFrame" .. i) end
    end
    -- Na 3.3.5a jsou sipky v ramci ChatFrame1ButtonFrame a u okraje okna sedi tlacitko pratel
    -- (FriendsMicroButton): nazvy z 1.12 je nechavaly videt vlevo od chatu.
    for _, name in pairs({ "ChatFrameMenuButton", "ChatFrame1UpButton", "ChatFrame1DownButton", "ChatFrame1BottomButton",
                     "ChatFrame1ButtonFrame", "ChatFrame1ButtonFrameUpButton", "ChatFrame1ButtonFrameDownButton",
                     "ChatFrame1ButtonFrameBottomButton", "FriendsMicroButton",
                     "ChatFrame1ResizeTopLeft", "ChatFrame1ResizeTopRight", "ChatFrame1ResizeBottomLeft",
                     "ChatFrame1ResizeBottomRight", "ChatFrame1ResizeTop", "ChatFrame1ResizeBottom",
                     "ChatFrame1ResizeLeft", "ChatFrame1ResizeRight" }) do
        Kill(name)
    end
    -- Puvodni pozadi okna chatu (pruhledny ctverec a rohy) pryc, pozadi je ram panelu.
    for _, suffix in pairs({ "Background", "TopLeftTexture", "TopRightTexture", "BottomLeftTexture", "BottomRightTexture",
                       "LeftTexture", "RightTexture", "TopTexture", "BottomTexture" }) do
        local t = getglobal("ChatFrame1" .. suffix)
        if t then t:Hide() end
    end

    Anchor()
    chat:SetFrameStrata("LOW")
    chat:EnableMouseWheel(true)
    chat:SetScript("OnMouseWheel", function()
        if arg1 > 0 then this:ScrollUp() else this:ScrollDown() end
    end)
    if ChatFrame_RemoveMessageGroup then
        for _, group in pairs(REMOVED_GROUPS) do
            ChatFrame_RemoveMessageGroup(chat, group)
        end
    end
end

local function LeaveChannels()
    for _, name in pairs(CHANNELS) do
        if ChatFrame_RemoveChannel then ChatFrame_RemoveChannel(ChatFrame1, name) end
        if LeaveChannelByName then LeaveChannelByName(name) end
    end
end

-- Bojovy log hrdiny (/hdlog, changelog 123): zasahy zbrani a kouzel sveho hrdiny do chatu, vcetne nazvu
-- schopnosti ("Your Quick Strike hits ... for 64."). Okno combat logu WoW je schovane (Kill vyse), proto se
-- jeho skupiny zprav na pozadani pridaji do hlavniho okna. Klient si nastaveni okna pamatuje, stav se proto
-- cte z okna, ne z promenne. Druhe /hdlog log zase vypne.
local LOG_GROUPS = { "COMBAT_SELF_HITS", "SPELL_SELF_DAMAGE", "SPELL_PERIODIC_CREATURE_DAMAGE" }

local function LogIsOn()
    local list = ChatFrame1 and ChatFrame1.messageTypeList
    if not list then return false end
    for _, group in pairs(list) do
        if group == LOG_GROUPS[2] then return true end
    end
    return false
end

SLASH_HERODEFENSELOG1 = "/hdlog"
SlashCmdList["HERODEFENSELOG"] = function()
    if not ChatFrame1 or not ChatFrame_AddMessageGroup or not ChatFrame_RemoveMessageGroup then return end
    local on = not LogIsOn()
    for _, group in pairs(LOG_GROUPS) do
        if not ChatTypeGroup or ChatTypeGroup[group] then
            if on then
                ChatFrame_AddMessageGroup(ChatFrame1, group)
            else
                ChatFrame_RemoveMessageGroup(ChatFrame1, group)
            end
        end
    end
    ChatFrame1:AddMessage(on and "Argent Stand: bojovy log hrdiny zapnuty (/hdlog ho vypne)."
        or "Argent Stand: bojovy log hrdiny vypnuty.", 1, 0.82, 0)
end

-- Uvitaci hlasky jadra serveru ("Welcome to an AzerothCore server", "This server runs on
-- AzerothCore www.azerothcore.org") do chatu hry nepatri.
if ChatFrame_AddMessageEventFilter then
    ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(self, ev, msg)
        local text = type(msg) == "string" and msg or (type(self) == "string" and self) or arg1 or ""
        if string.find(string.lower(text), "azerothcore", 1, true) then
            return true
        end
        return false
    end)
end

Layout()
local events = CreateFrame("Frame", "HeroDefenseChatEvents")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:RegisterEvent("UPDATE_CHAT_WINDOWS")
events:RegisterEvent("CHANNEL_UI_UPDATE")
local pending = {}     -- casy, kdy z kanalu odejit znovu
events:SetScript("OnEvent", function()
    Layout()
    -- Klient vstupuje do kanalu az chvili po vstupu do sveta: odejit hned a znovu po 2 a 6 s.
    if event == "PLAYER_ENTERING_WORLD" then
        LeaveChannels()
        pending = { GetTime() + 2, GetTime() + 6 }
    end
end)
local check = 0
events:SetScript("OnUpdate", function()
    -- Kdyby klient chat znovu ukotvil jinam (obnoveni polohy okna), vratit ho do panelu.
    check = check + (arg1 or 0)
    if check > 0.25 then
        check = 0
        if not Anchored(ChatFrame1) or not Anchored(ChatFrameEditBox) then Anchor() end
    end
    local t = pending[1]
    if t and GetTime() >= t then
        table.remove(pending, 1)
        LeaveChannels()
    end
end)
