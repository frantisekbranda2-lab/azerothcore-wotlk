-- Hero Defense: okno Feedback ve hre (changelog 58, protokol v src/hd_feedback.h).
-- Hrac vybere druh (chyba, napad, balanc, jine), napise text a posle ho vyvojarum. Server ho
-- ulozi i s tim, kdo a odkud ho poslal (hrdina, vlna, verze klienta); cte se na strance spravy.
-- Okno otevira tlacitko Feedback u chatu a prikaz /feedback.
--
-- Prikaz addonu unese jen kratky text, proto jde feedback po kusech, jeden kus za snimek:
--   "FB;B;druh"   zacatek (druh 1 az 4)
--   "FB;T;text"   kus textu (nejvys CHUNK bajtu, znak UTF-8 se nepuli)
--   "FB;N"        konec radku
--   "FB;E"        konec; server odpovi radkem addonu "FB;OK" nebo "FB;X;duvod"

local WIDTH, HEIGHT = 520, 346
local TEXT_H = 190
local MAX_LETTERS = 1500
local MAX_BYTES = 3000
local MIN_LETTERS = 10
local CHUNK = 180
local SEND_EVERY = 0.05     -- s mezi kusy
local REPLY_TIMEOUT = 12    -- s cekani na odpoved serveru
local KINDS = { "Chyba", "Napad", "Balanc", "Jine" }

local kind = 1
local queue             -- kusy, ktere jeste cekaji na odeslani
local sinceSend = 0
local waiting           -- kolik sekund uz cekam na odpoved serveru (nil = necekam)

-- ---- okno -----------------------------------------------------------------------------

local frame = CreateFrame("Frame", "HeroDefenseFeedback", UIParent)
frame:SetWidth(WIDTH)
frame:SetHeight(HEIGHT)
frame:SetPoint("CENTER", UIParent, "CENTER", 0, 40)
frame:SetFrameStrata("HIGH")
HeroDefense_Skin(frame)
frame:EnableMouse(true)
frame:Hide()

frame.title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
frame.title:SetText("Feedback")
HeroDefense_SkinTitle(frame, frame.title)

local close = CreateFrame("Button", "HeroDefenseFeedbackClose", frame, "UIPanelCloseButton")
HeroDefense_SkinClose(close)
close:SetPoint("TOPRIGHT", frame, "TOPRIGHT", -6, -6)
close:SetScript("OnClick", function() frame:Hide() end)

local info = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
info:SetPoint("TOPLEFT", frame, "TOPLEFT", 16, -24)
info:SetWidth(WIDTH - 60)
info:SetJustifyH("LEFT")
info:SetText("Napis nam, co nefunguje, co te bavi a co bys zmenil. Cteme vsechno.")

-- Druh feedbacku: ctyri tlacitka, vybrane ma pod sebou zlatou linku.
local kindButtons = {}
local function ShowKind()
    for i, b in ipairs(kindButtons) do
        if i == kind then
            b.mark:Show()
            b:LockHighlight()
        else
            b.mark:Hide()
            b:UnlockHighlight()
        end
    end
end
for i, name in ipairs(KINDS) do
    local b = CreateFrame("Button", "HeroDefenseFeedbackKind" .. i, frame, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(b, 116)
    b:SetPoint("TOPLEFT", frame, "TOPLEFT", 16 + (i - 1) * 124, -46)
    b:SetText(name)
    b.mark = b:CreateTexture(nil, "OVERLAY")
    b.mark:SetTexture("Interface\\Buttons\\WHITE8X8")
    b.mark:SetVertexColor(1, 0.82, 0, 0.9)
    b.mark:SetHeight(2)
    b.mark:SetPoint("BOTTOMLEFT", b, "BOTTOMLEFT", 8, 3)
    b.mark:SetPoint("BOTTOMRIGHT", b, "BOTTOMRIGHT", -8, 3)
    local index = i
    b:SetScript("OnClick", function()
        kind = index
        ShowKind()
    end)
    kindButtons[i] = b
end

-- Pole textu: ramecek, v nem posuvna oblast a v ni viceradkove pole (stejna stavba jako telo
-- dopisu v posovnim okne WoW).
local holder = CreateFrame("Frame", "HeroDefenseFeedbackHolder", frame)
holder:SetWidth(WIDTH - 32)
holder:SetHeight(TEXT_H)
holder:SetPoint("TOPLEFT", frame, "TOPLEFT", 16, -80)
HeroDefense_Skin(holder, { shadow = false, glow = false })
holder:EnableMouse(true)

local scroll = CreateFrame("ScrollFrame", "HeroDefenseFeedbackScroll", holder)
scroll:SetPoint("TOPLEFT", holder, "TOPLEFT", 10, -8)
scroll:SetPoint("BOTTOMRIGHT", holder, "BOTTOMRIGHT", -10, 8)
scroll:EnableMouseWheel(true)

local child = CreateFrame("Frame", "HeroDefenseFeedbackScrollChild", scroll)
child:SetWidth(WIDTH - 52)
child:SetHeight(TEXT_H - 16)
child:SetPoint("TOPLEFT", scroll, "TOPLEFT", 0, 0)
scroll:SetScrollChild(child)

local edit = CreateFrame("EditBox", "HeroDefenseFeedbackText", child)
edit:SetMultiLine(true)
edit:SetAutoFocus(false)
edit:SetFontObject(ChatFontNormal)
edit:SetWidth(WIDTH - 52)
edit:SetHeight(TEXT_H - 16)
edit:SetPoint("TOPLEFT", child, "TOPLEFT", 0, 0)
edit:SetMaxLetters(MAX_LETTERS)
edit:SetMaxBytes(MAX_BYTES)
holder:SetScript("OnMouseDown", function() edit:SetFocus() end)

local count = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
count:SetPoint("TOPRIGHT", holder, "BOTTOMRIGHT", -2, -4)

local status = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
status:SetPoint("TOPLEFT", holder, "BOTTOMLEFT", 2, -4)
status:SetWidth(WIDTH - 140)
status:SetJustifyH("LEFT")
frame.status = status   -- pro zkousku addonu bez okna (tools/vyvoj/addon_scenar.txt)

local send = CreateFrame("Button", "HeroDefenseFeedbackSend", frame, "UIPanelButtonTemplate")
HeroDefense_StyleButton(send, 130)
send:SetPoint("BOTTOMRIGHT", frame, "BOTTOMRIGHT", -16, 14)
send:SetText("Odeslat")

local cancel = CreateFrame("Button", "HeroDefenseFeedbackCancel", frame, "UIPanelButtonTemplate")
HeroDefense_StyleButton(cancel, 110)
cancel:SetPoint("RIGHT", send, "LEFT", -8, 0)
cancel:SetText("Zavrit")
cancel:SetScript("OnClick", function() frame:Hide() end)

-- ---- text a posun ---------------------------------------------------------------------

local function Say(text, r, g, b)
    status:SetText(text or "")
    status:SetTextColor(r or 1, g or 1, b or 1)
end

local function Busy()
    return queue ~= nil or waiting ~= nil
end

local function Update()
    local letters = edit:GetNumLetters() or 0
    count:SetText(letters .. " / " .. MAX_LETTERS)
    if Busy() or letters < MIN_LETTERS then send:Disable() else send:Enable() end
end

local function ScrollTo(value)
    scroll:UpdateScrollChildRect()
    local range = scroll:GetVerticalScrollRange() or 0
    if value > range then value = range end
    if value < 0 then value = 0 end
    scroll:SetVerticalScroll(value)
end

scroll:SetScript("OnMouseWheel", function(self, delta)
    ScrollTo((scroll:GetVerticalScroll() or 0) - (delta or arg1 or 0) * 28)
end)

edit:SetScript("OnTextChanged", function()
    scroll:UpdateScrollChildRect()
    Update()
end)

-- Kurzor drzet ve viditelne casti: y je posun kurzoru od horniho okraje pole (zaporny), h jeho vyska.
edit:SetScript("OnCursorChanged", function(self, x, y, w, h)
    local top = -(y or arg2 or 0)
    local height = h or arg4 or 14
    local view = scroll:GetHeight() or 0
    local at = scroll:GetVerticalScroll() or 0
    if top < at then
        ScrollTo(top)
    elseif top + height > at + view then
        ScrollTo(top + height - view)
    end
end)

edit:SetScript("OnEscapePressed", function() edit:ClearFocus() end)

-- ---- odeslani -------------------------------------------------------------------------

-- Rozdeli radek na kusy nejvys CHUNK bajtu; bajt 128 az 191 je pokracovani znaku UTF-8,
-- pred nim se nedeli.
local function Pieces(line, out)
    local from, len = 1, string.len(line)
    while from <= len do
        local to = from + CHUNK - 1
        if to >= len then
            to = len
        else
            while to > from do
                local c = string.byte(line, to + 1)
                if c < 128 or c > 191 then break end
                to = to - 1
            end
        end
        table.insert(out, "T;" .. string.sub(line, from, to))
        from = to + 1
    end
end

local function Start()
    if Busy() then return end
    local text = edit:GetText() or ""
    local out = { "B;" .. kind }
    local from = 1
    while true do
        local at = string.find(text, "\n", from, true)
        Pieces(string.gsub(string.sub(text, from, at and at - 1 or -1), "\r", ""), out)
        if not at then break end
        table.insert(out, "N")
        from = at + 1
    end
    table.insert(out, "E")
    queue = out
    sinceSend = SEND_EVERY
    Say("Odesilam...", 1, 0.82, 0)
    edit:ClearFocus()
    Update()
end
send:SetScript("OnClick", Start)

-- Odesilani bezi na vlastnim ramci, ne na okne: zavrene okno by rozeslany feedback zastavilo
-- a server by jeho zacatek po dvou minutach zahodil.
local events = CreateFrame("Frame", "HeroDefenseFeedbackEvents")
events:SetScript("OnUpdate", function(self, elapsed)
    local dt = elapsed or arg1 or 0.02
    if queue then
        sinceSend = sinceSend + dt
        if sinceSend >= SEND_EVERY then
            sinceSend = 0
            SendAddonMessage("HD", "FB;" .. table.remove(queue, 1), "PARTY")
            if not queue[1] then
                queue = nil
                waiting = 0
            end
        end
    elseif waiting then
        waiting = waiting + dt
        if waiting >= REPLY_TIMEOUT then
            waiting = nil
            Say("Server neodpovedel. Zkus to prosim znovu.", 1, 0.35, 0.3)
            Update()
        end
    end
end)

events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function()
    if arg1 ~= "HD" or not arg2 or string.sub(arg2, 1, 3) ~= "FB;" then
        return
    end
    -- Odpoved bez odeslaneho feedbacku (napr. z okna, ktere mezitim nekdo zavrel a otevrel) nevadi.
    waiting = nil
    if arg2 == "FB;OK" then
        edit:SetText("")
        Say("Diky! Feedback jsme dostali.", 0.4, 1, 0.4)
    elseif string.sub(arg2, 1, 5) == "FB;X;" then
        Say(string.sub(arg2, 6), 1, 0.35, 0.3)
    end
    Update()
end)

frame:SetScript("OnShow", function()
    ShowKind()
    Update()
end)

function HeroDefense_ToggleFeedback()
    if frame:IsShown() then
        frame:Hide()
    else
        if not Busy() then Say("") end
        frame:Show()
        edit:SetFocus()
    end
end

SLASH_HERODEFENSEFEEDBACK1 = "/feedback"
SlashCmdList["HERODEFENSEFEEDBACK"] = function() HeroDefense_ToggleFeedback() end

-- Tlacitko v levem hornim rohu okna chatu (vpravo je tlacitko Hraci ze Social.lua; vedle nej by
-- zasahovalo do stitku s nadpisem Chat). Ikona pratel WoW, ktera sedela pres levy okraj okna
-- chatu, je pryc (Chat.lua), tlacitko je proto u okraje stejne jako Hraci vpravo.
if HeroDefenseChatPanel then
    local open = CreateFrame("Button", "HeroDefenseFeedbackButton", UIParent, "UIPanelButtonTemplate")
    HeroDefense_StyleButton(open, 72)
    open:SetHeight(18)
    open:SetFrameStrata("LOW")
    open:SetPoint("TOPLEFT", HeroDefenseChatPanel, "TOPLEFT", 6, -5)     -- zrcadlove k Hraci
    open:SetText("Feedback")
    open:SetScript("OnClick", function() HeroDefense_ToggleFeedback() end)
end
