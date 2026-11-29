// Klient, davka 23: zkusebni beh se skrytym oknem (WOW_PROBE_PARK=hidden).
// Zkusebni behy klienta otviraly okno: pri foceni navrchu na hlavnim monitoru, jinak "mimo
// obrazovku" vpravo, coz je na dvou monitorech druhy monitor. S WOW_PROBE_PARK=hidden okno
// zustane skryte (rodi se skryte a jen se neodkryje); klient bezi a kresli dal, snimky jdou.
const pk = require('./pk.js');

pk('crates/benilla-app/src/video.rs', [[
`    if reveal.tick(first_monitor) {
        if let Ok((entity, mut window)) = windows.single_mut() {
            if !window.visible {`,
`    // Hero Defense test runs: \`WOW_PROBE_PARK=hidden\` never shows the window (it is born hidden),
    // so a scripted run cannot land on a monitor somebody is using.
    let stay_hidden = std::env::var("WOW_PROBE_PARK").as_deref() == Ok("hidden");
    if reveal.tick(first_monitor) && !stay_hidden {
        if let Ok((entity, mut window)) = windows.single_mut() {
            if !window.visible {`]]);
