// Klient, davka 31: krok --event zkousky addonu bez okna umi i ciselne argumenty (--num).
// Klient posila nekterym udalostem cisla (BAG_UPDATE cislo tasky, PLAYER_LEVEL_UP level) a puvodni
// rozhrani je porovnava s cisly; retezec "2" misto cisla 2 konci chybou "compare number with string",
// ktera se skutecnou hrou nema nic spolecneho. Navazuje na davku 30.
const pk = require('./pk.js');

pk('crates/benilla-app/src/addon_harness/probe.rs', [[
`    /// \`CHAT_MSG_ADDON\` with \`("HD", line, "WHISPER", sender)\`, and some of the addon's listening
    /// frames are unnamed, so Lua alone cannot reach them.
    Event(String, Vec<String>),`,
`    /// \`CHAT_MSG_ADDON\` with \`("HD", line, "WHISPER", sender)\`, and some of the addon's listening
    /// frames are unnamed, so Lua alone cannot reach them. Each argument is \`(is a number, text)\`:
    /// the client hands some events numbers (\`BAG_UPDATE\`'s bag, \`PLAYER_LEVEL_UP\`'s level), which
    /// the stock handlers compare with numbers.
    Event(String, Vec<(bool, String)>),`], [
`                script.fire_event(
                    name,
                    args.iter()
                        .cloned()
                        .map(benilla_ui::script::ScriptValue::Str)
                        .collect(),
                );`,
`                script.fire_event(
                    name,
                    args.iter()
                        .map(|(number, text)| match text.parse::<f64>() {
                            Ok(n) if *number => benilla_ui::script::ScriptValue::Number(n),
                            _ => benilla_ui::script::ScriptValue::Str(text.clone()),
                        })
                        .collect(),
                );`], [
`                    format!("--event {name} {}", args.join(" | ")),`,
`                    format!(
                        "--event {name} {}",
                        args.iter()
                            .map(|(_, text)| text.as_str())
                            .collect::<Vec<_>>()
                            .join(" | ")
                    ),`]]);

pk('crates/benilla-app/examples/addon_harness.rs', [[
`                // Hero Defense: \`--event NAME [--arg value]...\`, the arguments are the \`--arg\`
                // pairs that follow directly.
                "--event" => {
                    let args = rest
                        .get(i + 2..)
                        .unwrap_or_default()
                        .chunks(2)
                        .take_while(|c| c.len() == 2 && c[0] == "--arg")
                        .map(|c| c[1].clone())
                        .collect();`,
`                // Hero Defense: \`--event NAME [--arg text | --num number]...\`, the arguments are
                // the pairs that follow directly.
                "--event" => {
                    let args = rest
                        .get(i + 2..)
                        .unwrap_or_default()
                        .chunks(2)
                        .take_while(|c| c.len() == 2 && (c[0] == "--arg" || c[0] == "--num"))
                        .map(|c| (c[0] == "--num", c[1].clone()))
                        .collect();`]]);
