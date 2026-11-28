// Menu, davka 7: prihlaseni na 3.3.5a - puvodni texty a loga v pozadi pryc, zaskrtavatka pod tlacitko.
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
module.exports = pk;
if (require.main !== module) return;

pk('HdLogin.lua', [
[`savePass:SetPoint("BOTTOMLEFT", AccountLoginSaveAccountName, "TOPLEFT", 0, 4);`,
 `-- Pod zaskrtavatkem jmena (to je na 3.3.5a hned pod tlacitkem Login).
savePass:SetPoint("TOPLEFT", AccountLoginSaveAccountName, "BOTTOMLEFT", 0, -2);`],
[`    HDG.Hide("AccountLoginLogo", "AccountLoginManageAccountButton", "AccountLoginCommunityButton",`,
 `    -- Vlastni obrazky a texty puvodni obrazovky (logo Blizzardu, copyright, verze, hodnoceni):
    -- vsechny regiony AccountLoginUI, nase jsou na ramci pozadi.
    local own = { AccountLoginUI:GetRegions() };
    for _, r in pairs(own) do
        r:SetAlpha(0);
    end
    HDG.Hide("AccountLoginLogo", "AccountLoginManageAccountButton", "AccountLoginCommunityButton",`],
]);
