// Menu, davka 10: tvorba hrdiny na 3.3.5a - po zmene class obnovit scenu (pozadi patri class,
// Death Knight ma vlastni), popisek jmena jen na popisku (ne na textu pole), oddelovac pod karty.
const pk = require('./k7.js');

pk('HdCreate.lua', [
[`        SetSelectedClass(stock);
        SetCharacterClass(stock);
    end`,
 `        SetSelectedClass(stock);
        SetCharacterClass(stock);
        -- Pozadi sceny patri class (Death Knight ma vlastni): obnovit jako puvodni klik na class.
        SetCharacterRace(GetSelectedRace());
    end`],
[`        if ( regions[i]:GetObjectType() == "FontString" ) then
            regions[i]:SetText("Jmeno");
        end`,
 `        -- Jen popisek ("Name"); text pole je na klientu 3.3.5a taky region.
        if ( regions[i]:GetObjectType() == "FontString" and
             ( regions[i]:GetText() == NAME or regions[i]:GetText() == "Name" ) ) then
            regions[i]:SetText("Jmeno");
        end`],
[`HDG.Divider(left, 500, "TOPLEFT", left, "TOPLEFT", 30, -440);`,
 `HDG.Divider(left, 500, "TOPLEFT", left, "TOPLEFT", 30, -460);`],
]);
