-- Hero Defense: tvorba hrdiny. Puvodni vyber rasy, pohlavi a vzhledu je schovany: rasa
-- a vzhled jsou nahodne (rasa nema ve hre vliv). Vlevo 5 karet class a jmeno, vpravo vzhled
-- ("Jiny vzhled") a Vytvorit. 3D model a logika tvorby (SetSelectedClass, CreateCharacter)
-- zustavaji puvodni.

HdCreate = { class = 1 };   -- index nasi karty: 1 Melee, 2 Ranged, 3 Spell, 4 DoT, 5 Shaman

-- Puvodni seznam class klienta 3.3.5a ma vsech 10 class (GetAvailableClasses: nazev, soubor,
-- povoleno). Index nasi class v nem podle souboru ("WARRIOR"...).
local function StockClass(index)
    local list = { GetAvailableClasses() };
    local want = HDG.CLASS_ORDER[index];
    for i = 1, table.getn(list), 3 do
        if ( strupper(list[i + 1] or "") == want ) then
            return (i + 2) / 3;
        end
    end
end

-- Nahodna rasa, ktera danou class umi (nektere kombinace 3.3.5a nema, napr. Tauren Mage).
local function RandomRace(stock)
    local races = { GetAvailableRaces() };
    local ok = {};
    for i = 1, table.getn(races), 3 do
        local race = (i + 2) / 3;
        if ( races[i + 2] == 1 and ( not stock or IsRaceClassValid(race, stock) ) ) then
            table.insert(ok, race);
        end
    end
    if ( table.getn(ok) == 0 ) then return; end
    local race = ok[math.random(1, table.getn(ok))];
    SetSelectedRace(race);
    SetCharacterRace(race);
end

local root = CharacterCreateFrame;

local heading = HDG.Title(root, 34, "TOP", root, "TOP", 0, -18);
heading:SetText("Novy hrdina");

-- ---- vyber class ----------------------------------------------------------------------

local left = HDG.Panel("HdCreateClassPanel", root, 560, 600);
left:SetPoint("TOPLEFT", root, "TOPLEFT", 20, -70);
HDG.Header(left, "Vyber tridu", 260);

-- Karty ve dvou sloupcich, tri rady (5 class od changelogu 123: do te doby 4 karty 252 x 190 ve dvou
-- radach). Licha posledni karta je uprostred. Ikona, vpravo od ni nazev a role, pod nimi popis.
local NUM_CLASSES = table.getn(HDG.CLASS_ORDER);
local CARD_W, CARD_H, CARD_GAP_X, CARD_GAP_Y = 252, 126, 12, 6;
local cards = {};
for i = 1, NUM_CLASSES do
    local file = HDG.CLASS_ORDER[i];
    local info = HDG.CLASS[file];
    local card = CreateFrame("Button", "HdCreateClassCard"..i, left);
    card:SetWidth(CARD_W);
    card:SetHeight(CARD_H);
    card:SetBackdrop(HDG.SLOT_BACKDROP);
    HDG.SlotColors(card, false);
    card:SetID(i);
    local col = math.fmod(i - 1, 2);
    local row = floor((i - 1) / 2);
    local x = 22 + col * (CARD_W + CARD_GAP_X);
    if ( i == NUM_CLASSES and col == 0 ) then
        x = 22 + (CARD_W + CARD_GAP_X) / 2;
    end
    card:SetPoint("TOPLEFT", left, "TOPLEFT", x, -40 - row * (CARD_H + CARD_GAP_Y));

    local icon = card:CreateTexture(nil, "ARTWORK");
    icon:SetTexture(HDG.CLASS_ICONS);
    local c = HDG.CLASS_TCOORDS[file];
    icon:SetTexCoord(c[1], c[2], c[3], c[4]);
    icon:SetWidth(44);
    icon:SetHeight(44);
    icon:SetPoint("TOPLEFT", card, "TOPLEFT", 12, -12);

    local name = HDG.Title(card, 24, "TOPLEFT", icon, "TOPRIGHT", 12, -1);
    name:SetText(info.name);
    name:SetTextColor(info.r, info.g, info.b);

    local role = HDG.Text(card, "GlueFontNormalSmall", "BOTTOMLEFT", icon, "BOTTOMRIGHT", 12, 1);
    role:SetText(info.role);

    local text = HDG.Text(card, "GlueFontHighlightSmall", "TOPLEFT", icon, "BOTTOMLEFT", 0, -8);
    text:SetWidth(CARD_W - 24);
    text:SetJustifyH("LEFT");
    text:SetText(info.text);

    card:SetScript("OnClick", function(self) HdCreate_SelectClass(self:GetID()); end);
    cards[i] = card;
end

function HdCreate_SelectClass(index)
    HdCreate.class = index;
    local stock = StockClass(index);
    if ( stock ) then
        if ( not IsRaceClassValid(GetSelectedRace(), stock) ) then
            RandomRace(stock);
        end
        SetSelectedClass(stock);
        SetCharacterClass(stock);
        -- Pozadi sceny patri class (Death Knight ma vlastni): obnovit jako puvodni klik na class.
        SetCharacterRace(GetSelectedRace());
    end
    for i = 1, NUM_CLASSES do
        if ( i == index ) then
            HDG.SlotColors(cards[i], true);
        else
            HDG.SlotColors(cards[i], false);
        end
    end
end

-- ---- jmeno ----------------------------------------------------------------------------

-- Linka uprostred mezi kartami (konci na -430) a popiskem Jmeno (od -498).
HDG.Divider(left, 500, "TOPLEFT", left, "TOPLEFT", 30, -448);

-- Tlacitko vedle pole jmena se stejnym stredem (pole stoji v HdCreate_Restyle). Drive melo vlastni
-- polohu o 6 px niz nez pole (backlog 13).
local NAME_H = 38;
local randomName = HDG.Button("HdCreateRandomName", left, "Nahodne jmeno", 150, NAME_H);
randomName:SetPoint("LEFT", CharacterCreateNameEdit, "RIGHT", 28, 0);
randomName:SetScript("OnClick", function()
    CharacterCreateNameEdit:SetText(GetRandomName());
end);

-- ---- vzhled a vytvoreni ---------------------------------------------------------------

local right = HDG.Panel("HdCreateLookPanel", root, 300, 400);
right:SetPoint("TOPRIGHT", root, "TOPRIGHT", -20, -70);
HDG.Header(right, "Vzhled", 220);

local lookText = HDG.Text(right, "GlueFontHighlightSmall", "TOP", right, "TOP", 0, -44);
lookText:SetWidth(240);
lookText:SetText("Rasa a vzhled jsou nahodne. Rasa nema ve hre zadny vliv.");

local reroll = HDG.Button("HdCreateReroll", right, "Jiny vzhled", 200, 40);
reroll:SetPoint("TOP", lookText, "BOTTOM", 0, -16);
reroll:SetScript("OnClick", function() HdCreate_RandomLook(); end);

HDG.Divider(right, 260, "TOP", reroll, "BOTTOM", 0, -12);

local create = HDG.Button("HdCreateOkay", right, "Vytvorit hrdinu", 230, 58, true);
create:SetPoint("BOTTOM", right, "BOTTOM", 0, 74);
create:SetScript("OnClick", function() CharacterCreate_Okay(); end);

local back = HDG.Button("HdCreateBack", right, "Zpet", 150, 38);
back:SetPoint("BOTTOM", right, "BOTTOM", 0, 26);
back:SetScript("OnClick", function() CharacterCreate_Back(); end);

-- Nahodna rasa, pohlavi a vzhled; class zustava.
function HdCreate_RandomLook()
    RandomRace(StockClass(HdCreate.class));
    SetCharacterGender(math.random(SEX_MALE or 2, SEX_FEMALE or 3));
    HdCreate_SelectClass(HdCreate.class);
    RandomizeCharCustomization();
end

-- ---- napojeni na puvodni obrazovku ----------------------------------------------------

local function HdCreate_Restyle()
    HDG.Hide("CharacterCreateCharacterFaction", "CharacterCreateCharacterRace", "CharacterCreateWoWLogo",
             "CharacterCreateCharacterClass", "CharacterCreateConfigurationFrame",
             "CharCreateOkayButton", "CharCreateBackButton", "CharacterCreateRandomName");
    CharacterCreateNameEdit:SetParent(left);
    CharacterCreateNameEdit:ClearAllPoints();
    CharacterCreateNameEdit:SetPoint("TOPLEFT", left, "TOPLEFT", 26, -514);
    CharacterCreateNameEdit:SetWidth(330);
    CharacterCreateNameEdit:SetHeight(NAME_H);
    -- Popisek "Name" puvodniho pole -> "Jmeno".
    local regions = { CharacterCreateNameEdit:GetRegions() };
    for i = 1, table.getn(regions) do
        -- Jen popisek ("Name"); text pole je na klientu 3.3.5a taky region.
        if ( regions[i]:GetObjectType() == "FontString" and
             ( regions[i]:GetText() == NAME or regions[i]:GetText() == "Name" ) ) then
            regions[i]:SetText("Jmeno");
        end
    end
    HDG.StyleEdit(CharacterCreateNameEdit);
    -- Modra vypln pole WoW je textura, kterou puvodni OnShow znovu ukaze: pryc pokazde znovu.
    -- (Regiony znovu: StyleEdit pri prvnim volani meni ram pole a stare odkazy prestanou platit.)
    local fresh = { CharacterCreateNameEdit:GetRegions() };
    for i = 1, table.getn(fresh) do
        if ( fresh[i]:GetObjectType() == "Texture" ) then
            fresh[i]:SetAlpha(0);
        end
    end
    -- Ram a vypln pole kresli nas ramecek pod nim (barvu ramu pole WoW na teto obrazovce zmenit nejde).
    if ( not HdCreate.nameBox ) then
        HdCreate.nameBox = HDG.Slot("HdCreateNameBox", left, 330, NAME_H);
        HdCreate.nameBox:SetPoint("TOPLEFT", left, "TOPLEFT", 26, -514);
    end
    HdCreate.nameBox:SetFrameLevel(left:GetFrameLevel() + 1);
    CharacterCreateNameEdit:SetFrameLevel(left:GetFrameLevel() + 3);
    if ( CharacterCreateNameEdit.SetTextInsets ) then CharacterCreateNameEdit:SetTextInsets(10, 10, 0, 0); end
    if ( HeroDefense_SkinArrows ) then HeroDefense_SkinArrows("CharacterCreateRotateLeft", "CharacterCreateRotateRight"); end
end

local HdCreate_OrigOnShow = CharacterCreate_OnShow;
function CharacterCreate_OnShow()
    HdCreate_OrigOnShow();
    HdCreate_Restyle();
    HdCreate_RandomLook();
    CharacterCreateNameEdit:SetFocus();
end
HdCreate_Restyle();
