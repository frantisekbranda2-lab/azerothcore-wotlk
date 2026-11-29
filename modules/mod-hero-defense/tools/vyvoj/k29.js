// Klient, davka 29: jmenovky jednotek (nameplates) puvodniho rozhrani jsou vypnute.
// Nad jednotkami kresli hra vlastni ukazatele zivotu (hero_defense/bars.rs). Klavesa V a ulozene
// nastaveni by k nim zapnuly i puvodni jmenovky WoW a nad kazdou jednotkou by byly dva ukazatele.
// Ve verzi 1.12 to nas klient resil stejne (HD_BARS_REPLACE_PLATES); ve 3.3.5a jmenovky ridi CVary
// nameplateShowEnemies a nameplateShowFriends, proto je uprava v miste, kde se ctou.
const pk = require('./pk.js');

pk('crates/benilla-app/src/vplates.rs', [[
`/// Re-read the two CVars whenever the registry moved; read rather than observed, so the silent
/// per-character drop at logout (\`0x767350\`) turns them off too.
pub(crate) fn read_plate_cvars(`,
`/// Hero Defense: the plates are off, its own health bars draw instead (\`hero_defense/bars.rs\`),
/// so the V keys and the saved CVars leave both plate kinds off.
// Off in the tests, which pin the stock plates.
const HD_BARS_REPLACE_PLATES: bool = !cfg!(test);

/// Re-read the two CVars whenever the registry moved; read rather than observed, so the silent
/// per-character drop at logout (\`0x767350\`) turns them off too.
pub(crate) fn read_plate_cvars(`], [
`    let now = VPlateMode {
        enemies: on("nameplateShowEnemies"),
        friends: on("nameplateShowFriends"),`,
`    let now = VPlateMode {
        enemies: !HD_BARS_REPLACE_PLATES && on("nameplateShowEnemies"),
        friends: !HD_BARS_REPLACE_PLATES && on("nameplateShowFriends"),`]]);
