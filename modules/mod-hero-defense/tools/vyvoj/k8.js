// Menu, davka 8: zaskrtavatka prihlaseni pod namalovany text "Zapomenute heslo?".
const pk = require('./k7.js');

pk('HdLogin.lua', [
[`    Place(AccountLoginLoginButton, SPOTS.login, scale, ox, oy);
end`,
 `    Place(AccountLoginLoginButton, SPOTS.login, scale, ox, oy);
    -- Zaskrtavatka (jmeno, pod nim heslo) az pod namalovany text "Zapomenute heslo?" (konci 42 px
    -- obrazku pod tlacitkem).
    if ( AccountLoginSaveAccountNameText ) then
        AccountLoginSaveAccountNameText:ClearAllPoints();
        AccountLoginSaveAccountNameText:SetPoint("TOP", AccountLoginLoginButton, "BOTTOM", 10, -42 * scale);
    end
end`],
]);
