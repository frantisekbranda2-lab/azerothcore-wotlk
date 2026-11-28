// Klient, davka 12: varovani na zemi (hero_defense/telegraphs.rs) - zapnuti modulu a radku
// TG/TGX/TM/HFX. Upravy samotneho telegraphs.rs podle chyb prekladu jsou v dalsi davce.
const pk = require('./pk.js');

pk('crates/benilla-app/src/hero_defense.rs', [
[`// PREVOD: varovani na zemi jeste nejsou prevedena na benilla-wotlk (telegraphs.rs se nepreklada).
// mod telegraphs;`,
 `mod telegraphs;`],
[`    bars::plugin(app);
    cards::plugin(app);`,
 `    bars::plugin(app);
    telegraphs::plugin(app);
    cards::plugin(app);`],
[`    mut roles: ResMut<bars::EnemyRoles>,
) {`,
 `    mut roles: ResMut<bars::EnemyRoles>,
    mut telegraphs: ResMut<telegraphs::Telegraphs>,
) {`],
[`    // PREVOD: radky TG, TGX, TM a HFX patri varovanim na zemi; dokud nejsou prevedena, zahazuji
    // se, do Lua nepatri.
    if ["TG;", "TGX;", "TM;", "HFX;"].iter().any(|p| text.starts_with(p)) {
        return;
    }
`,
 ``],
[`    if let Some(mut script) = script {
        script.fire_event("HD_GLUE_DATA", vec![benilla_ui::script::ScriptValue::Str(text)]);`,
 `    // Varovani na zemi, sipka nad jednotkou a rotujici gleva (telegraphs.rs).
    if telegraphs.read(&text, time.elapsed_secs_f64()) {
        return;
    }
    if let Some(mut script) = script {
        script.fire_event("HD_GLUE_DATA", vec![benilla_ui::script::ScriptValue::Str(text)]);`],
]);
