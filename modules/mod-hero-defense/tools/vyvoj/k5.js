// Klient, davka 5: kamera Hero Defense (oddaleni 100 yd, valecny pohled, divak), CVary menu
// a nacteni naseho menu (HeroDefenseGlue) nad puvodnim GlueXML.
const pk = require('./pk.js');

// ---- oddaleni kamery ---------------------------------------------------------------------
pk('crates/benilla-app/src/player/camera_zoom.rs', [
[`pub(crate) const CAM_DIST_MAX: f32 = 50.0;
pub(super) const CAM_DIST_DEFAULT: f32 = 15.0;
/// \`cameraDistanceMax\`'s registered default, "15.0".
const CAM_DISTANCE_MAX_DEFAULT: f32 = 15.0;`,
 `///
/// Hero Defense: 100 yd (the reference's 50), so the camera can rise over a whole arena (the grid
/// is 60 yd deep) and the castle ring; the default limit is the same and the start is 45 yd.
pub(crate) const CAM_DIST_MAX: f32 = 100.0;
pub(super) const CAM_DIST_DEFAULT: f32 = 45.0;
/// \`cameraDistanceMax\`'s registered default, "15.0". Hero Defense: 100.
const CAM_DISTANCE_MAX_DEFAULT: f32 = 100.0;`],
[`const CAM_ZOOM_STEP: f32 = 1.0;`,
 `/// Hero Defense: four times the reference's 1.0, over the 100 yd range.
const CAM_ZOOM_STEP: f32 = 4.0;`],
[`const CAM_MOVE_SPEED: f32 = 8.33;`,
 `/// Hero Defense: 33.3, four times the reference's 8.33, to match the wheel's four-times step.
const CAM_MOVE_SPEED: f32 = 33.3;`],
]);

pk('crates/benilla-app/src/cvars/table.rs', [
[`    same("cameraDistanceMoveSpeed", "8.33").per_account(),`,
 `    // Hero Defense: 33.3 (reference 8.33), see \`camera_zoom::CAM_MOVE_SPEED\`.
    same("cameraDistanceMoveSpeed", "33.3").per_account(),`],
[`    same("cameraDistanceMax", "15.0").per_account(),`,
 `    // Hero Defense: 100 (reference 15), see \`camera_zoom::CAM_DIST_MAX\`.
    same("cameraDistanceMax", "100.0").per_account(),`],
[`    same("readEULA", "0"),`,
 `    same("readEULA", "0"),
    // Hero Defense: "Zapamatuj si heslo" na prihlasovaci obrazovce (glue HdLogin.lua). Heslo je
    // v Config.wtf citelne.
    ours(
        "hdSavePassword",
        "0",
        "Hero Defense: the login screen's remember-password box; 3.3.5a has none",
    ),
    ours(
        "hdSavedPassword",
        "",
        "Hero Defense: the remembered password, plain text in Config.wtf; 3.3.5a has none",
    ),
    ours(
        "hdMenuBackdrop",
        "0",
        "Hero Defense: 1 while the main menu paints its own backdrop picture; 3.3.5a has none",
    ),`],
]);

// ---- valecny pohled a divak --------------------------------------------------------------
pk('crates/benilla-app/src/player/camera_view.rs', [
[`    cam: Query<'w, 's, &'static mut FlyCam, With<WorldCamera>>,
    player: Res<'w, Player>,
}`,
 `    cam: Query<'w, 's, &'static mut FlyCam, With<WorldCamera>>,
    player: Res<'w, Player>,
    /// Hero Defense: the addon's spectate switch, for the controller ([\`HdSpectate\`]).
    spectate: ResMut<'w, HdSpectate>,
}

/// Hero Defense spectate ("the eye"): free-fly asked for by the addon (\`HeroDefense_Spectate\`).
/// \`request\` is \`Some(None)\` to toggle, \`Some(Some(on))\` to set; the controller takes it.
#[derive(Resource, Default)]
pub(crate) struct HdSpectate {
    pub(crate) request: Option<Option<bool>>,
}`],
[`            // PREVOD: kamera divaka a pohled Hero Defense (HeroDefense_Spectate,
            // HeroDefense_CameraPose) jeste nejsou na benilla-wotlk prevedene; pozadavek se zahodi.
            CameraViewRequest::HdSpectate(_) | CameraViewRequest::HdPose { .. } => {}`,
 `            CameraViewRequest::HdPose {
                distance,
                pitch_deg,
            } => {
                // Hero Defense: the distance glides there at the wheel's speed and the pitch is
                // seated, the yaw kept. Nothing is written to the CVars, so the player's saved
                // views stay as they were.
                let pose = ViewPose::from_reference(distance, pitch_deg, 0.0);
                targets.rig.target_distance = pose.distance;
                cam.pitch = pose.pitch.clamp(-CAM_PITCH_LIMIT, CAM_PITCH_LIMIT);
            }
            CameraViewRequest::HdSpectate(want) => {
                // The controller owns \`Player::detached\`; it takes the request on its next tick.
                targets.spectate.request = Some(want);
            }`],
[`    app.init_resource::<CameraViews>()
        .add_message::<BarberView>()`,
 `    app.init_resource::<CameraViews>()
        .init_resource::<HdSpectate>()
        .add_message::<BarberView>()`],
]);

pk('crates/benilla-app/src/player/controller.rs', [
[`    // Tupled parameters keep this system under Bevy's limit of 16.
    pointer: (`,
 `    // Tupled parameters keep this system under Bevy's limit of 16.
    mut pointer: (`],
[`        // The mount model's still-jump flag; absent without game data.
        Option<Res<crate::entities::Creatures>>,
    ),`,
 `        // The mount model's still-jump flag; absent without game data.
        Option<Res<crate::entities::Creatures>>,
        // Hero Defense: the addon's spectate switch (\`HeroDefense_Spectate\`).
        Option<ResMut<super::camera_view::HdSpectate>>,
    ),`],
[`    // Free fly is a dev tool on the dev chord: a bare \`F\` is the player's to bind.
    if crate::run_mode::dev_chord(&keys, KeyCode::KeyF) {`,
 `    // Free fly is a dev tool on the dev chord: a bare \`F\` is the player's to bind.
    // Hero Defense spectate: the same free fly, switched by the addon and flown faster. The body
    // stays put and keeps fighting on the server; casts still go out as our own (gold, towers).
    if let Some(want) = pointer.8.as_deref_mut().and_then(|s| s.request.take()) {
        let on = want.unwrap_or(!player.detached);
        if on && !player.detached {
            cam.speed = HD_SPECTATE_SPEED;
        }
        player.detached = on;
    }
    if crate::run_mode::dev_chord(&keys, KeyCode::KeyF) {`],
[`use super::*;
`,
 `use super::*;

/// Hero Defense spectate: the eye's flying speed in yards per second (Ctrl still x5).
const HD_SPECTATE_SPEED: f32 = 80.0;
`],
]);

pk('crates/benilla-ui/src/script/camera_view.rs', [
[`    // \`FlipCameraYaw(degrees)\` (\`0x5ff2c0\`): adds`,
 `    // Hero Defense: HeroDefense_Spectate([on]), see [\`CameraViewRequest::HdSpectate\`]. Any value
    // other than nil/false/0 switches it on.
    g.set(
        "HeroDefense_Spectate",
        lua.create_function(|lua, on: Value| {
            let want = match on {
                Value::Nil => None,
                Value::Boolean(b) => Some(b),
                v => Some(lua.coerce_number(v).ok().flatten().map_or(true, |n| n != 0.0)),
            };
            let mut model = crate::script::model_mut_of(lua);
            model
                .camera_view_requests
                .push(CameraViewRequest::HdSpectate(want));
            Ok(())
        })?,
    )?;

    // Hero Defense: HeroDefense_CameraPose(distance, pitchDegrees), see
    // [\`CameraViewRequest::HdPose\`].
    g.set(
        "HeroDefense_CameraPose",
        lua.create_function(|lua, (distance, pitch): (Value, Value)| {
            let d = lua.coerce_number(distance).ok().flatten();
            let p = lua.coerce_number(pitch).ok().flatten();
            if let (Some(d), Some(p)) = (d, p) {
                let mut model = crate::script::model_mut_of(lua);
                model.camera_view_requests.push(CameraViewRequest::HdPose {
                    distance: d as f32,
                    pitch_deg: p as f32,
                });
            }
            Ok(())
        })?,
    )?;

    // \`FlipCameraYaw(degrees)\` (\`0x5ff2c0\`): adds`],
]);

// ---- nase menu nad GlueXML ---------------------------------------------------------------
pk('crates/benilla-app/src/ui_script/glue.rs', [
[`    script.fire_event("FRAMES_LOADED", vec![]);
    failures.extend(
        script
            .errors()
            .into_iter()
            .map(|e| format!("a handler raised during the glue load: {e}")),
    );
    failures
}
`,
 `    failures.extend(load_hd_glue(script));
    script.fire_event("FRAMES_LOADED", vec![]);
    failures.extend(
        script
            .errors()
            .into_iter()
            .map(|e| format!("a handler raised during the glue load: {e}")),
    );
    failures
}

/// Hero Defense: menu (prihlaseni, hlavni menu, vyber a tvorba hrdiny) jako vrstva nad GlueXML,
/// nactena z disku po puvodnim menu, at jde ladit bez prekladu klienta. Slozka \`HD_GLUE\`, jinak
/// \`<HD_ASSETS>/../glue\` (modul mod-hero-defense), v ni addon \`HeroDefenseGlue\` se svym \`.toc\`.
/// Bez slozky se nenacte nic a zustane puvodni menu.
fn load_hd_glue(script: &UiScript) -> Vec<String> {
    let root = std::env::var_os("HD_GLUE")
        .map(std::path::PathBuf::from)
        .or_else(|| {
            std::env::var_os("HD_ASSETS")
                .map(|a| std::path::PathBuf::from(a).join("..").join("glue"))
        });
    let Some(root) = root else {
        return Vec::new();
    };
    let toc_path = root
        .join(HD_GLUE_ADDON)
        .join(format!("{HD_GLUE_ADDON}.toc"));
    let Ok(text) = std::fs::read_to_string(&toc_path) else {
        info!(
            "hero defense: menu {} nenalezeno, zustava puvodni",
            toc_path.display()
        );
        return Vec::new();
    };
    info!("hero defense: menu z {}", toc_path.display());
    let toc = benilla_ui::toc::Toc::parse(&text);
    let files = toc.files.clone();
    let addon = super::addons::Addon::new(
        HD_GLUE_ADDON.to_string(),
        toc,
        super::addons::Source::Dir(root),
    );
    let failures = addon.load_files(script, &files);
    for f in &failures {
        warn!("hero defense: menu: {f}");
    }
    failures
}

/// Slozka a \`.toc\` menu Hero Defense.
const HD_GLUE_ADDON: &str = "HeroDefenseGlue";
`],
]);
