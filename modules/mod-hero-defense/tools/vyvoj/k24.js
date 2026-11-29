// Klient, davka 24: prechod barev textury (SetGradientAlpha / SetGradient) se opravdu kresli.
// Klient benilla-wotlk kreslil prechod jednou barvou (stred obou konci), protoze ctverec ma jeden
// odstin; na barevne texture SetTexture(r, g, b, a) prechod neplatil vubec. Banner vlny, zare panelu
// a pozadi oken addonu Hero Defense tak mely misto prechodu plochy pruh. Ted se oblast s prechodem
// rozreze na 16 pruhu podel osy prechodu a kazdy dostane barvu prechodu ve svem stredu; barva
// prechodu nasobi texturu i plnou barvu, jako ctyri barvy vrcholu v puvodnim klientovi.
const pk = require('./pk.js');

pk('crates/benilla-ui/src/script/extract.rs', [[
`            } else {
                // The draw gate is the texture slot, never the colour (empty \`+0xcc\` emits
                // nothing); a vertex colour alone is a tint. A gradient fills the texture slot, so
                // it draws, at its midpoint since a quad has one tint.
                let fill = data.fill.or_else(|| data.gradient.map(|g| g.midpoint()));`,
`            } else {
                // Hero Defense: a two-stop gradient draws as bands, each one tint (a quad has
                // one). The reference writes the gradient into the four vertex colours, which
                // modulate the texel, a solid fill's included.
                let banded = data
                    .gradient
                    .filter(|g| g.start != g.end)
                    .filter(|_| data.portrait_unit.is_none() && data.rotation == 0.0)
                    .filter(|_| !data.circular);
                if let (Some(g), Some(r)) = (banded, rect) {
                    let has_path = data.texture.is_some();
                    let scale = owner_frame.map(|f| f.effective_scale).unwrap_or(1.0);
                    for (band, uv, tint) in gradient_bands(r, data.tex_coords, g) {
                        let tint = match data.fill {
                            Some(f) => [f[0] * tint[0], f[1] * tint[1], f[2] * tint[2], f[3] * tint[3]],
                            None => tint,
                        };
                        out.push(ExtractedQuad {
                            target,
                            z: zkey.raw(),
                            rect: Some(band),
                            alpha,
                            content: QuadContent::Texture {
                                path: data.texture.clone(),
                                color: texture_color(Some(tint), data.vertex_color),
                                additive: data.blend == crate::script::BlendMode::Add,
                                tex_coords: uv,
                                wrap: data.wrap,
                                circular: false,
                                portrait_unit: None,
                                rotation: 0.0,
                                desaturated: data.desaturated && has_path,
                            },
                            clip,
                            scale,
                        });
                    }
                    return;
                }
                // The draw gate is the texture slot, never the colour (empty \`+0xcc\` emits
                // nothing); a vertex colour alone is a tint. A gradient fills the texture slot, so
                // it draws; one with equal stops, or one the bands above skip, at its midpoint.
                let fill = data.fill.or_else(|| data.gradient.map(|g| g.midpoint()));`], [
`/// The colour a Texture region draws with: texel × vertex colour per channel, alpha included (the`,
`/// Hero Defense: how many strips a gradient region is cut into along its axis.
const GRADIENT_BANDS: usize = 16;

/// Hero Defense: a gradient region cut into [\`GRADIENT_BANDS\`] strips along its axis, each with
/// its share of the UVs and the gradient's colour at its middle. Horizontal runs left to right,
/// vertical bottom to top, as the stops are given.
fn gradient_bands(
    r: Rect,
    uv: Option<TexCoords>,
    g: super::Gradient,
) -> impl Iterator<Item = (Rect, Option<TexCoords>, [f32; 4])> {
    fn mix(a: [f32; 2], b: [f32; 2], t: f32) -> [f32; 2] {
        [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]
    }
    (0..GRADIENT_BANDS).map(move |i| {
        let t0 = i as f32 / GRADIENT_BANDS as f32;
        let t1 = (i + 1) as f32 / GRADIENT_BANDS as f32;
        let mid = (t0 + t1) / 2.0;
        let mut tint = [0.0; 4];
        for (c, chan) in tint.iter_mut().enumerate() {
            *chan = g.start[c] + (g.end[c] - g.start[c]) * mid;
        }
        let band = if g.vertical {
            Rect::new(
                r.bottom + r.height() * t0,
                r.left,
                r.bottom + r.height() * t1,
                r.right,
            )
        } else {
            Rect::new(
                r.bottom,
                r.left + r.width() * t0,
                r.top,
                r.left + r.width() * t1,
            )
        };
        let uv = match uv.unwrap_or(TexCoords::Rect([0.0, 1.0, 0.0, 1.0])) {
            TexCoords::Rect([l, rt, t, b]) if g.vertical => {
                TexCoords::Rect([l, rt, b + (t - b) * t1, b + (t - b) * t0])
            }
            TexCoords::Rect([l, rt, t, b]) => {
                TexCoords::Rect([l + (rt - l) * t0, l + (rt - l) * t1, t, b])
            }
            TexCoords::Corners([tl, tr, br, bl]) if g.vertical => TexCoords::Corners([
                mix(bl, tl, t1),
                mix(br, tr, t1),
                mix(br, tr, t0),
                mix(bl, tl, t0),
            ]),
            TexCoords::Corners([tl, tr, br, bl]) => TexCoords::Corners([
                mix(tl, tr, t0),
                mix(tl, tr, t1),
                mix(bl, br, t1),
                mix(bl, br, t0),
            ]),
        };
        (band, Some(uv), tint)
    })
}

/// The colour a Texture region draws with: texel × vertex colour per channel, alpha included (the`]]);

pk('crates/benilla-ui/src/script/tests/regions.rs', [[
`/// A gradient fills the texture slot the colour form fills, so a gradient-only region paints;
/// both stops are stored, and the quad paints their midpoint, not the gradient.
#[test]
fn a_gradient_is_stored_whole_and_painted_as_its_midpoint() {`,
`/// A gradient fills the texture slot the colour form fills, so a gradient-only region paints;
/// both stops are stored, and the region paints as bands from the first stop to the second
/// (Hero Defense; the stock client painted the midpoint).
#[test]
fn a_gradient_is_stored_whole_and_painted_as_bands() {`], [
`    let painted = s.extract().iter().any(|q| {
        matches!(&q.content, crate::script::QuadContent::Texture { color: Some(c), .. }
            // midpoint of alpha 0.0 and 0.5
            if (c[3] - 0.25).abs() < 1e-6 && c[0] == 1.0)
    });
    assert!(
        painted,
        "a region carrying only a gradient must paint, at the midpoint of its two stops"
    );`,
`    // Bottom to top: the alpha climbs from the first stop (0) to the second (0.5).
    let bands: Vec<(f32, f32)> = s
        .extract()
        .iter()
        .filter_map(|q| match (&q.content, q.rect) {
            (crate::script::QuadContent::Texture { color: Some(c), .. }, Some(r)) => {
                Some((r.bottom, c[3]))
            }
            _ => None,
        })
        .collect();
    assert_eq!(bands.len(), 16, "a gradient-only region must paint, as 16 bands");
    assert!(
        bands.windows(2).all(|w| w[0].0 < w[1].0 && w[0].1 < w[1].1),
        "the bands stack bottom to top with rising alpha: {bands:?}"
    );
    assert!(bands[0].1 > 0.0 && bands[15].1 < 0.5);`], [
`    let mid = s.extract().iter().find_map(|q| match &q.content {
        crate::script::QuadContent::Texture { color: Some(c), .. } => Some(*c),
        _ => None,
    });
    assert_eq!(
        mid.map(|c| [c[0], c[1], c[2], c[3]]),
        Some([0.5, 0.0, 0.5, 1.0]),
        "SetGradient's stops are opaque, so the midpoint alpha is 1"
    );`,
`    let first = s.extract().iter().find_map(|q| match &q.content {
        crate::script::QuadContent::Texture { color: Some(c), .. } => Some(*c),
        _ => None,
    });
    // The leftmost of 16 bands: 1/32 of the way from red to blue.
    assert_eq!(
        first.map(|c| [c[0], c[1], c[2], c[3]]),
        Some([0.96875, 0.0, 0.03125, 1.0]),
        "SetGradient's stops are opaque, and the bands run left to right"
    );`]]);
