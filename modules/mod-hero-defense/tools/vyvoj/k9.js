// Klient, davka 9: hlavni menu (vyber hrdiny) s vlastnim obrazkem pozadi - scena vyberu se schova
// (CVar hdMenuBackdrop 1), zustane jen hrdina pred obrazkem.
const pk = require('./pk.js');

pk('crates/benilla-app/src/portrait/glue_booth.rs', [[
`/// Drive the background scene ([\`CreateScene\`]): load and spawn the race's \`UI_*\` model, size the
/// target to the window, seat the character, and hold the booth camera on the scene's camera 0.
#[allow(clippy::type_complexity)]`,
`/// Hero Defense: hlavni menu (vyber hrdiny) ma vlastni obrazek pozadi pod scenou (menu
/// HeroDefenseGlue, HdSelect.lua). S CVarem \`hdMenuBackdrop\` 1 se na obrazovce vyberu postavy
/// schova cela scena (model a jeji castice, deti [\`CreateScene::root\`]); zustane hrdina (a mazlicek,
/// ti stoji jinde) na pruhlednem pozadi a obrazek je pod nim. Svetlo sceny a misto hrdiny
/// zustavaji. Login a tvorba postavy beze zmeny.
pub(super) fn hd_bare_select_scene(
    preview: Res<GluePreview>,
    scene: Res<CreateScene>,
    cvars: Option<Res<crate::cvars::Cvars>>,
    kids: Query<&Children>,
    mut vis: Query<&mut Visibility>,
    // Schovane deti a jejich puvodni viditelnost (vraci se, kdyz scena zase ma byt videt).
    mut hidden: Local<std::collections::HashMap<Entity, Visibility>>,
) {
    let on = cvars
        .as_deref()
        .and_then(|c| c.get("hdMenuBackdrop"))
        .is_some_and(|v| v == "1");
    let bare = on && matches!(preview.look, Some(GlueLook::Select(_)));
    if bare {
        let Ok(children) = kids.get(scene.root) else {
            return;
        };
        for &child in children {
            if let Ok(mut v) = vis.get_mut(child) {
                if *v != Visibility::Hidden {
                    hidden.insert(child, *v);
                    *v = Visibility::Hidden;
                }
            }
        }
    } else {
        for (child, was) in hidden.drain() {
            if let Ok(mut v) = vis.get_mut(child) {
                *v = was;
            }
        }
    }
}

/// Drive the background scene ([\`CreateScene\`]): load and spawn the race's \`UI_*\` model, size the
/// target to the window, seat the character, and hold the booth camera on the scene's camera 0.
#[allow(clippy::type_complexity)]`]]);

pk('crates/benilla-app/src/portrait/mod.rs', [[
`                    glue_booth::sync_glue_scene,
                    glue_booth::sync_glue_booth,`,
`                    glue_booth::sync_glue_scene,
                    // Hero Defense: select scene's backdrop hidden under the menu's own picture.
                    glue_booth::hd_bare_select_scene,
                    glue_booth::sync_glue_booth,`]]);
