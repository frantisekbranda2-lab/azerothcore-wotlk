// Menu (glue), davka 6: skripty HeroDefenseGlue z klienta 1.12 na GlueXML 3.3.5a.
//   - handlery dostavaji self/event/... (misto this/arg1), puvodni funkce berou self
//   - CVary: menu 3.3.5a ma GetCVar/SetCVar samo; adresa serveru je CVar realmList
//   - tvorba hrdiny: puvodni seznam ma vsech 10 class, nase karty se na nej mapuji podle souboru
//     class a rasa se losuje jen z tech, ktere class umi
//   - vyber hrdiny: klient vraci puvodni nazvy class (Warrior...), ukazuji se nase (Melee...)
const fs = require('fs');
const DIR = 'E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/glue/HeroDefenseGlue/';
function pk(file, pairs) {
    const raw = fs.readFileSync(DIR + file, 'utf8');
    const crlf = raw.includes('\r\n');
    let s = raw.replace(/\r\n/g, '\n');
    for (const [a, b, all] of pairs) {
        const n = s.split(a).length - 1;
        if (n === 0 && s.includes(b)) continue;   // uz provedeno
        if (n === 0) throw new Error(`${file}: nenalezeno: ${a.slice(0, 90)}`);
        if (n > 1 && !all) throw new Error(`${file}: vicekrat (${n}): ${a.slice(0, 90)}`);
        s = s.split(a).join(b);
    }
    fs.writeFileSync(DIR + file, crlf ? s.replace(/\n/g, '\r\n') : s);
    console.log(`${file}: ${pairs.length} uprav`);
}

pk('HdCommon.lua', [
[`-- Lua 5.1 jako ve WoW 1.12 (this, arg1, getglobal; bez #). Fonty bez ceske diakritiky.

HDG = {};
`,
 `-- Lua 5.1 klienta 3.3.5a (handlery dostavaji self, event, ...). Fonty bez ceske diakritiky.

HDG = {};

-- Klient 1.12 mel pro menu vlastni funkce na CVary "hd*" (menu tam GetCVar/SetCVar nemelo). Menu
-- 3.3.5a je ma, jmena zustavaji kvuli skriptum.
if ( not HeroDefense_GetCVar and GetCVar ) then
    function HeroDefense_GetCVar(name) return GetCVar(name); end
    function HeroDefense_SetCVar(name, value) SetCVar(name, value); end
end
if ( not getglobal ) then
    function getglobal(name) return _G[name]; end
end
`],
[`    if ( b.SetTextFontObject ) then
        b:SetTextFontObject(GlueFontNormal);
        b:SetHighlightFontObject(GlueFontHighlight);
    end`,
 `    if ( b.SetNormalFontObject ) then
        b:SetNormalFontObject(GlueFontNormal);
        b:SetHighlightFontObject(GlueFontHighlight);
    end`],
[`function HDG.Hide(...)
    for i = 1, arg.n do
        local f = getglobal(arg[i]);
        if ( f ) then f:Hide(); end
    end
end`,
 `function HDG.Hide(...)
    for i = 1, select("#", ...) do
        local f = getglobal((select(i, ...)));
        if ( f ) then f:Hide(); end
    end
end`],
]);

pk('HdLogin.lua', [
// Popisky poli maji na 3.3.5a jmena (<pole>Label, <pole>Fill = "Enter your e-mail address").
[`    if ( e.SetTextInsets ) then e:SetTextInsets(10, 10, 0, 0); end
end`,
 `    local name = e:GetName();
    for _, suffix in pairs({ "Label", "Fill" }) do
        local r = name and getglobal(name..suffix);
        if ( r ) then r:SetAlpha(0); end
    end
    if ( e.SetTextInsets ) then e:SetTextInsets(10, 10, 0, 0); end
end`],
// Menu vpravo: navic Nastaveni (puvodni okno nastaveni 3.3.5a).
[`local menu = HDG.Panel("HdLoginMenu", AccountLoginUI, 220, 170);`,
 `local menu = HDG.Panel("HdLoginMenu", AccountLoginUI, 220, 216);`],
[`local quitButton = HDG.Button("HdLoginQuitButton", menu, "Konec", 170, 38);`,
 `local optionsButton = HDG.Button("HdLoginOptionsButton", menu, "Nastaveni", 170, 38);
optionsButton:SetPoint("TOP", lanButton, "BOTTOM", 0, -8);
optionsButton:SetScript("OnClick", function()
    PlaySound("gsTitleOptions");
    if ( OptionsSelectFrame ) then OptionsSelectFrame:Show(); end
end);
local quitButton = HDG.Button("HdLoginQuitButton", menu, "Konec", 170, 38);`],
// Adresa serveru: CVar realmList (1.12 mela promennou BENILLA_REALMLIST).
[`local function SetRealm(address)`,
 `local function Realmlist()
    return BENILLA_REALMLIST or ( GetCVar and GetCVar("realmList") ) or "";
end

local function SetRealm(address)`],
[`addr:SetScript("OnEnterPressed", function() SetRealm(this:GetText()); end);`,
 `addr:SetScript("OnEnterPressed", function(self) SetRealm(self:GetText()); end);`],
[`    HdLanAddress:SetText(BENILLA_REALMLIST or "");`, `    HdLanAddress:SetText(Realmlist());`, 'all'],
[`savePass:SetScript("OnClick", function()
    if ( this:GetChecked() ) then`,
 `savePass:SetScript("OnClick", function(self)
    if ( self:GetChecked() ) then`],
// Popisek zaskrtavatka jmena je na 3.3.5a samostatny text.
[`local function NameCheckLabel()
`,
 `local function NameCheckLabel()
    if ( AccountLoginSaveAccountNameText ) then
        AccountLoginSaveAccountNameText:SetText("Zapamatuj si jmeno");
        return;
    end
`],
[`             "AccountLoginExitButton", "BenillaRealmlistButton", "BenillaRealmlistText");`,
 `             "AccountLoginExitButton", "BenillaRealmlistButton", "BenillaRealmlistText",
             "AccountLoginShowLauncher", "OptionsButton", "AccountLoginUpgradeAccountButton");`],
[`function AccountLogin_OnShow()
    HdLogin_OrigOnShow();`,
 `function AccountLogin_OnShow(self)
    HdLogin_OrigOnShow(self or AccountLogin);`],
]);

pk('HdCreate.lua', [
[`HdCreate = { class = 1 };   -- index class v seznamu klienta: 1 Melee, 2 Ranged, 3 Spell, 4 DoT, 5 Shaman`,
 `HdCreate = { class = 1 };   -- index nasi karty: 1 Melee, 2 Ranged, 3 Spell, 4 DoT, 5 Shaman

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
end`],
[`    card:SetScript("OnClick", function() HdCreate_SelectClass(this:GetID()); end);`,
 `    card:SetScript("OnClick", function(self) HdCreate_SelectClass(self:GetID()); end);`],
[`    HdCreate.class = index;
    SetSelectedClass(index);
    SetCharacterClass(index);`,
 `    HdCreate.class = index;
    local stock = StockClass(index);
    if ( stock ) then
        if ( not IsRaceClassValid(GetSelectedRace(), stock) ) then
            RandomRace(stock);
        end
        SetSelectedClass(stock);
        SetCharacterClass(stock);
    end`],
[`    local races = CharacterCreate.numRaces or 0;
    if ( races > 0 ) then
        local race = math.random(1, races);
        SetSelectedRace(race);
        SetCharacterRace(race);
    end
    SetCharacterGender(math.random(1, 2));
    RandomizeCharCustomization();
    -- Seznam class je pro kazdou rasu stejny (nasich 5), vyber zustava.
    CharacterCreateEnumerateClasses(GetClassesForRace());
    HdCreate_SelectClass(HdCreate.class);`,
 `    RandomRace(StockClass(HdCreate.class));
    SetCharacterGender(math.random(SEX_MALE or 2, SEX_FEMALE or 3));
    HdCreate_SelectClass(HdCreate.class);
    RandomizeCharCustomization();`],
[`    HDG.Hide("CharacterCreateCharacterFaction", "CharacterCreateCharacterRace",`,
 `    HDG.Hide("CharacterCreateCharacterFaction", "CharacterCreateCharacterRace", "CharacterCreateWoWLogo",`],
]);

pk('HdSelect.lua', [
[`-- Class podle zobrazeneho nazvu (klient vraci nase nazvy: Melee, Ranged, Spell, DoT, Shaman).
local CLASS_BY_NAME = {};
for file, info in pairs(HDG.CLASS) do
    CLASS_BY_NAME[info.name] = file;
end`,
 `-- Class podle zobrazeneho nazvu. Klient 3.3.5a vraci puvodni nazvy (Warrior...), klient 1.12 vracel
-- nase (Melee, Ranged, Spell, DoT, Shaman); ukazuji se nase.
local CLASS_BY_NAME = { Warrior = "WARRIOR", Hunter = "HUNTER", Mage = "MAGE", Warlock = "WARLOCK", Shaman = "SHAMAN" };
for file, info in pairs(HDG.CLASS) do
    CLASS_BY_NAME[info.name] = file;
end`],
[`    s:SetScript("OnClick", function() HdSelect_Pick(this:GetID()); end);
    s:SetScript("OnDoubleClick", function() HdSelect_Pick(this:GetID()); CharacterSelect_EnterWorld(); end);`,
 `    s:SetScript("OnClick", function(self) HdSelect_Pick(self:GetID()); end);
    s:SetScript("OnDoubleClick", function(self) HdSelect_Pick(self:GetID()); CharacterSelect_EnterWorld(); end);`],
[`dataFrame:SetScript("OnEvent", function()
    local f = Split(arg1 or "");`,
 `dataFrame:SetScript("OnEvent", function(self, event, line)
    local f = Split(line or "");`],
[`            s.info:SetText((class or "").."  -  level "..(level or 1));
            if ( cinfo ) then s.info:SetTextColor(cinfo.r, cinfo.g, cinfo.b); end`,
 `            s.info:SetText((cinfo and cinfo.name or class or "").."  -  level "..(level or 1));
            if ( cinfo ) then s.info:SetTextColor(cinfo.r, cinfo.g, cinfo.b); else s.info:SetTextColor(1, 1, 1); end`],
[`        heroClass:SetText(class);
        if ( cinfo ) then heroClass:SetTextColor(cinfo.r, cinfo.g, cinfo.b); end`,
 `        heroClass:SetText(cinfo and cinfo.name or class);
        if ( cinfo ) then heroClass:SetTextColor(cinfo.r, cinfo.g, cinfo.b); else heroClass:SetTextColor(1, 1, 1); end`],
[`             "CharacterSelectLogo", "CharSelectRealmName", "CharSelectCreateCharacterButton");`,
 `             "CharacterSelectLogo", "CharSelectRealmName", "CharSelectCreateCharacterButton",
             "CharSelectCharacterName", "CharacterSelectUpgradeAccountButton", "CharacterSelectRealmSplitButton");`],
]);
