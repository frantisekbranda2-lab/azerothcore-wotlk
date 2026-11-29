// Klient, davka 30: zkouska addonu bez okna (priklad addon_harness) umi poslat udalost.
// Nastroj `addon_harness --probe <addon>` nacte addon do rozhrani bez okna a bez vykreslovani a
// odpovida na kroky --eval, --tick a --mouse. Addon Hero Defense ale zije ze zprav serveru
// (udalost CHAT_MSG_ADDON) a nektere jeho ramce nemaji jmeno, takze je z Lua nejde zavolat.
//  - novy krok `--event JMENO [--arg hodnota]...` posle udalost vsem ramcum, ktere ji odebiraji,
//    stejnou cestou jako klient (fire_event), a vypise chyby, ktere obsluhy vyvolaly,
//  - krok --eval vypise i chyby, ktere behem nej vyvolaly obsluhy volane rozhranim (napr. Click()).
// Pouziva tools/vyvoj/addon_bez_okna.sh.
const pk = require('./pk.js');

pk('crates/benilla-app/src/addon_harness/probe.rs', [[
`    /// Advance one \`OnUpdate\` frame of \`secs\`; the answer is what the tick raised, or \`no errors\`.
    Tick(f32),
}`,
`    /// Advance one \`OnUpdate\` frame of \`secs\`; the answer is what the tick raised, or \`no errors\`.
    Tick(f32),
    /// Hero Defense: fire an event with string arguments at every frame registered for it, as the
    /// client does; the answer is what the handlers raised. The server's addon lines arrive as
    /// \`CHAT_MSG_ADDON\` with \`("HD", line, "WHISPER", sender)\`, and some of the addon's listening
    /// frames are unnamed, so Lua alone cannot reach them.
    Event(String, Vec<String>),
}`], [
`            Step::Eval(chunk) => {
                let answer = script
                    .eval::<String>(&wrapped(chunk))
                    // Only a syntax error in the chunk reaches here; \`pcall\` caught any raise.
                    .unwrap_or_else(|e| format!("SYNTAX: {e}"));
                (chunk.clone(), answer)
            }`,
`            Step::Eval(chunk) => {
                let before = script.errors().len();
                let mut answer = script
                    .eval::<String>(&wrapped(chunk))
                    // Only a syntax error in the chunk reaches here; \`pcall\` caught any raise.
                    .unwrap_or_else(|e| format!("SYNTAX: {e}"));
                // Hero Defense: what handlers the interface itself ran raised meanwhile (a
                // \`Click()\`, a \`Show()\`), which \`pcall\` never sees.
                let raised: Vec<String> = script.errors().into_iter().skip(before).collect();
                if !raised.is_empty() {
                    answer.push_str(&format!("\\n    RAISED: {}", raised.join("\\n    RAISED: ")));
                }
                (chunk.clone(), answer)
            }
            Step::Event(name, args) => {
                let before = script.errors().len();
                script.fire_event(
                    name,
                    args.iter()
                        .cloned()
                        .map(benilla_ui::script::ScriptValue::Str)
                        .collect(),
                );
                let raised: Vec<String> = script.errors().into_iter().skip(before).collect();
                (
                    format!("--event {name} {}", args.join(" | ")),
                    if raised.is_empty() {
                        "= no errors".to_string()
                    } else {
                        format!("= RAISED: {}", raised.join("\\n    RAISED: "))
                    },
                )
            }`]]);

pk('crates/benilla-app/examples/addon_harness.rs', [[
`                "--tick" => Some(addon_harness::probe::Step::Tick(
                    rest.get(i + 1)?.parse().ok()?,
                )),`,
`                "--tick" => Some(addon_harness::probe::Step::Tick(
                    rest.get(i + 1)?.parse().ok()?,
                )),
                // Hero Defense: \`--event NAME [--arg value]...\`, the arguments are the \`--arg\`
                // pairs that follow directly.
                "--event" => {
                    let args = rest
                        .get(i + 2..)
                        .unwrap_or_default()
                        .chunks(2)
                        .take_while(|c| c.len() == 2 && c[0] == "--arg")
                        .map(|c| c[1].clone())
                        .collect();
                    Some(addon_harness::probe::Step::Event(
                        rest.get(i + 1)?.clone(),
                        args,
                    ))
                }`]]);
