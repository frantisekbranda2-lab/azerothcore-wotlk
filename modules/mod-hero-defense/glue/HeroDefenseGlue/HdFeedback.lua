-- Hero Defense: okno Feedback v menu (changelog 58, protokol v src/hd_feedback.h).
-- Stejne okno jako ve hre (addon Feedback.lua): druh (chyba, napad, balanc, jine), text a
-- Odeslat. Feedback jde serveru stejnou cestou jako prikazy lobby (HeroDefense_LobbySend), po
-- kusech "FB;B;druh", "FB;T;text", "FB;N" (konec radku) a "FB;E"; na posledni server odpovi
-- radkem HD_GLUE_DATA "FB;OK" nebo "FB;X;duvod". Posilat se smi jen serveru, ktery umi lobby
-- (HdLobby.supported): starsi by na prikaz odpovedel stavem lobby a feedback by zahodil.

local WIDTH, HEIGHT = 640, 440;
local TEXT_H = 230;
local MAX_LETTERS = 1500;
local MAX_BYTES = 3000;
local MIN_LETTERS = 10;
local CHUNK = 180;
local SEND_EVERY = 0.05;    -- s mezi kusy
local REPLY_TIMEOUT = 12;   -- s cekani na odpoved serveru
local KINDS = { "Chyba", "Napad", "Balanc", "Jine" };
local root = CharacterSelectUI;

local kind = 1;
local queue;                -- kusy, ktere jeste cekaji na odeslani
local sinceSend = 0;
local waiting;              -- kolik sekund uz cekam na odpoved serveru (nil = necekam)

-- ---- okno -----------------------------------------------------------------------------

local panel = HDG.Panel("HdFeedbackPanel", root, WIDTH, HEIGHT);
panel:SetPoint("CENTER", root, "CENTER", 0, 0);
panel:SetFrameStrata("DIALOG");
panel:EnableMouse(true);
panel:Hide();
-- Panely HDG jsou pruhledne: cerny podklad o uroven niz, videt jen s oknem.
local under = CreateFrame("Frame", nil, root);
under:SetFrameStrata("DIALOG");
under:SetFrameLevel(math.max(0, panel:GetFrameLevel() - 1));
under:SetAllPoints(panel);
under:EnableMouse(true);
under.fill = under:CreateTexture(nil, "BACKGROUND");
under.fill:SetTexture(HDG.WHITE);
under.fill:SetVertexColor(0, 0, 0, 1);
under.fill:SetAllPoints(under);
under:Hide();
HDG.Dim(panel, function() panel:Hide(); end);
HDG.Header(panel, "Feedback", 220);

local info = HDG.Text(panel, "GlueFontHighlightSmall", "TOPLEFT", panel, "TOPLEFT", 24, -30);
info:SetWidth(WIDTH - 48);
info:SetJustifyH("LEFT");
info:SetText("Napis nam, co nefunguje, co te bavi a co bys zmenil. Cteme vsechno.");

-- Druh feedbacku: ctyri prepinace, vybrany je rozsviceny.
local KIND_GAP = 8;
local KIND_W = ( WIDTH - 48 - 3 * KIND_GAP ) / 4;
local kindButtons = {};
local function ShowKind()
    for i, b in ipairs(kindButtons) do
        HDG.SlotColors(b, i == kind);
        if ( i == kind ) then
            b.label:SetTextColor(1, 0.82, 0);
        else
            b.label:SetTextColor(1, 1, 1);
        end
    end
end
for i, name in ipairs(KINDS) do
    local b = CreateFrame("Button", "HdFeedbackKind"..i, panel);
    b:SetWidth(KIND_W);
    b:SetHeight(32);
    b:SetBackdrop(HDG.SLOT_BACKDROP);
    b:SetPoint("TOPLEFT", panel, "TOPLEFT", 24 + (i - 1) * (KIND_W + KIND_GAP), -58);
    b.label = HDG.Text(b, "GlueFontNormalSmall", "CENTER", b, "CENTER", 0, 0);
    b.label:SetText(name);
    local index = i;
    b:SetScript("OnClick", function()
        kind = index;
        ShowKind();
    end);
    kindButtons[i] = b;
end

-- Pole textu: ramecek, v nem posuvna oblast a v ni viceradkove pole.
local holder = HDG.Slot("HdFeedbackHolder", panel, WIDTH - 48, TEXT_H);
holder:SetPoint("TOPLEFT", panel, "TOPLEFT", 24, -100);
holder:EnableMouse(true);

local scroll = CreateFrame("ScrollFrame", "HdFeedbackScroll", holder);
scroll:SetPoint("TOPLEFT", holder, "TOPLEFT", 10, -8);
scroll:SetPoint("BOTTOMRIGHT", holder, "BOTTOMRIGHT", -10, 8);
scroll:EnableMouseWheel(true);

local child = CreateFrame("Frame", "HdFeedbackScrollChild", scroll);
child:SetWidth(WIDTH - 68);
child:SetHeight(TEXT_H - 16);
child:SetPoint("TOPLEFT", scroll, "TOPLEFT", 0, 0);
scroll:SetScrollChild(child);

local edit = CreateFrame("EditBox", "HdFeedbackText", child);
edit:SetMultiLine(true);
edit:SetAutoFocus(false);
edit:SetFontObject(GlueEditBoxFont);
edit:SetWidth(WIDTH - 68);
edit:SetHeight(TEXT_H - 16);
edit:SetPoint("TOPLEFT", child, "TOPLEFT", 0, 0);
edit:SetMaxLetters(MAX_LETTERS);
edit:SetMaxBytes(MAX_BYTES);
holder:SetScript("OnMouseDown", function() edit:SetFocus(); end);

local count = HDG.Text(panel, "GlueFontDisableSmall", "TOPRIGHT", holder, "BOTTOMRIGHT", -2, -6);

local status = HDG.Text(panel, "GlueFontHighlightSmall", "TOPLEFT", holder, "BOTTOMLEFT", 2, -6);
status:SetWidth(WIDTH - 160);
status:SetJustifyH("LEFT");

local send = HDG.Button("HdFeedbackSend", panel, "Odeslat", 170, 38);
send:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -24, 20);
local cancel = HDG.Button("HdFeedbackCancel", panel, "Zavrit", 150, 38);
cancel:SetPoint("RIGHT", send, "LEFT", -10, 0);
cancel:SetScript("OnClick", function() panel:Hide(); end);

-- ---- text a posun ---------------------------------------------------------------------

local function Say(text, r, g, b)
    status:SetText(text or "");
    status:SetTextColor(r or 1, g or 1, b or 1);
end

local function Busy()
    return queue ~= nil or waiting ~= nil;
end

local function Update()
    local letters = edit:GetNumLetters() or 0;
    count:SetText(letters.." / "..MAX_LETTERS);
    if ( Busy() or letters < MIN_LETTERS ) then send:Disable(); else send:Enable(); end
end

local function ScrollTo(value)
    scroll:UpdateScrollChildRect();
    local range = scroll:GetVerticalScrollRange() or 0;
    if ( value > range ) then value = range; end
    if ( value < 0 ) then value = 0; end
    scroll:SetVerticalScroll(value);
end

scroll:SetScript("OnMouseWheel", function(self, delta)
    ScrollTo((scroll:GetVerticalScroll() or 0) - (delta or 0) * 28);
end);

edit:SetScript("OnTextChanged", function()
    scroll:UpdateScrollChildRect();
    Update();
end);

-- Kurzor drzet ve viditelne casti: y je posun kurzoru od horniho okraje pole (zaporny), h jeho vyska.
edit:SetScript("OnCursorChanged", function(self, x, y, w, h)
    local top = -(y or 0);
    local height = h or 14;
    local view = scroll:GetHeight() or 0;
    local at = scroll:GetVerticalScroll() or 0;
    if ( top < at ) then
        ScrollTo(top);
    elseif ( top + height > at + view ) then
        ScrollTo(top + height - view);
    end
end);

edit:SetScript("OnEscapePressed", function(self) self:ClearFocus(); end);

-- ---- odeslani -------------------------------------------------------------------------

-- Rozdeli radek na kusy nejvys CHUNK bajtu; bajt 128 az 191 je pokracovani znaku UTF-8,
-- pred nim se nedeli.
local function Pieces(line, out)
    local from, len = 1, string.len(line);
    while ( from <= len ) do
        local to = from + CHUNK - 1;
        if ( to >= len ) then
            to = len;
        else
            while ( to > from ) do
                local c = string.byte(line, to + 1);
                if ( c < 128 or c > 191 ) then break; end
                to = to - 1;
            end
        end
        table.insert(out, "T;"..string.sub(line, from, to));
        from = to + 1;
    end
end

local function Start()
    if ( Busy() ) then return; end
    if ( not ( HdLobby and HdLobby.supported and HeroDefense_LobbySend ) ) then
        Say("Feedback ted poslat nejde, server ho neumi prijmout.", 1, 0.35, 0.3);
        return;
    end
    local text = edit:GetText() or "";
    local out = { "B;"..kind };
    local from = 1;
    while ( true ) do
        local at = string.find(text, "\n", from, true);
        local line = string.gsub(string.sub(text, from, at and at - 1 or -1), "\r", "");
        Pieces(line, out);
        if ( not at ) then break; end
        table.insert(out, "N");
        from = at + 1;
    end
    table.insert(out, "E");
    queue = out;
    sinceSend = SEND_EVERY;
    Say("Odesilam...", 1, 0.82, 0);
    edit:ClearFocus();
    Update();
end
send:SetScript("OnClick", Start);

-- Odesilani a prijem bezi na vlastnim ramci, ne na okne: zavrene okno by rozeslany feedback
-- zastavilo a server by jeho zacatek po dvou minutach zahodil.
local dataFrame = CreateFrame("Frame", "HdFeedbackDataFrame", GlueParent);
dataFrame:SetScript("OnUpdate", function(self, elapsed)
    local dt = elapsed or 0.02;
    if ( queue ) then
        sinceSend = sinceSend + dt;
        if ( sinceSend >= SEND_EVERY ) then
            sinceSend = 0;
            HeroDefense_LobbySend("FB;"..table.remove(queue, 1));
            if ( not queue[1] ) then
                queue = nil;
                waiting = 0;
            end
        end
    elseif ( waiting ) then
        waiting = waiting + dt;
        if ( waiting >= REPLY_TIMEOUT ) then
            waiting = nil;
            Say("Server neodpovedel. Zkus to prosim znovu.", 1, 0.35, 0.3);
            Update();
        end
    end
end);

dataFrame:RegisterEvent("HD_GLUE_DATA");
dataFrame:SetScript("OnEvent", function(self, event, line)
    line = line or "";
    if ( string.sub(line, 1, 3) ~= "FB;" ) then
        return;
    end
    waiting = nil;
    if ( line == "FB;OK" ) then
        edit:SetText("");
        Say("Diky! Feedback jsme dostali.", 0.4, 1, 0.4);
    elseif ( string.sub(line, 1, 5) == "FB;X;" ) then
        Say(string.sub(line, 6), 1, 0.35, 0.3);
    end
    Update();
end);

panel:SetScript("OnShow", function()
    under:Show();
    ShowKind();
    Update();
end);
panel:SetScript("OnHide", function() under:Hide(); end);

function HdFeedback_Toggle()
    if ( panel:IsShown() ) then
        panel:Hide();
    else
        if ( not Busy() ) then Say(""); end
        panel:Show();
        edit:SetFocus();
    end
end
