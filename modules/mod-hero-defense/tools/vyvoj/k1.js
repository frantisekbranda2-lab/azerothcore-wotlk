// Klient, davka 1: hacky terenu Hero Defense v kodu benilla-wotlk.
const pk = require('./pk.js');

pk('crates/benilla-assets/src/adt.rs', [[
`        let tile = adt_to_tile_mesh(
            &bytes,
            &self.liquid,
            self.liquid.map_id(&map),
            big_alpha,
            vertex_colors,
        )
        .map_err(to_io)?;
`,
`        let mut tile = adt_to_tile_mesh(
            &bytes,
            &self.liquid,
            self.liquid.map_id(&map),
            big_alpha,
            vertex_colors,
        )
        .map_err(to_io)?;
        // Hero Defense: herni plocha kolem hradu bez objektu a se srovnanym terenem.
        crate::hd_zone::apply(&ctx.path().to_string(), &mut tile);
`]]);

pk('crates/benilla-world/src/terrain_stream.rs', [
[`    owner: (i32, i32),
    /// An M2 doodad's wake record when it can sleep ([\`spawn::Sleeper\`]).
`,
 `    owner: (i32, i32),
    /// Whether an M2 doodad spawns its collision hull; false for \`Doodad::no_collision\` (Hero
    /// Defense scenery). WMOs never read it.
    solid: bool,
    /// An M2 doodad's wake record when it can sleep ([\`spawn::Sleeper\`]).
`],
[`        desired.retain(|&(tx, ty)| w.has_tile(tx as u32, ty as u32));
    }
`,
 `        desired.retain(|&(tx, ty)| w.has_tile(tx as u32, ty as u32));
    }
    // A world limited to one area (\`TerrainRegion\`): nothing outside it streams.
    if let Some(r) = region.as_deref() {
        desired.retain(|&(tx, ty)| r.allows(map_id, tx, ty));
    }
`]]);

pk('crates/benilla-world/src/terrain_stream/spawn/mod.rs', [[
`                    if let Some((verts, tris)) = (!doodad_bodies_disabled())
                        .then(|| placement_collider_data(m.collision.as_ref(), &p.transform))`,
`                    if let Some((verts, tris)) = (p.solid && !doodad_bodies_disabled())
                        .then(|| placement_collider_data(m.collision.as_ref(), &p.transform))`]]);

pk('crates/benilla-world/src/lighting/resolve.rs', [[
`        water_river: atmo.water_river,
        water_ocean: atmo.water_ocean,
        water_river_alpha,`,
`        water_river,
        water_ocean: atmo.water_ocean,
        water_river_alpha,`]]);
