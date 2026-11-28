// Klient, davka 2: datovy kanal Hero Defense (SMSG_DBLOOKUP) v protokolu benilla-wotlk.
// WotLK klient drzi pakety prijate na vyberu postavy v `glue_events` (GLUE_KEPT, keep_glue),
// samostatna fronta `hd_data` z verze 1.12 proto neni potreba.
const pk = require('./pk.js');

pk('crates/benilla-protocol/src/world/session.rs', [
[`const GLUE_KEPT: [u16; 8] = [
    opcode::SMSG_CLIENTCACHE_VERSION,`,
 `const GLUE_KEPT: [u16; 9] = [
    // Hero Defense: radky dat pro menu (statistiky hrdinu, zebricek) prijdou hned za seznamem postav.
    opcode::SMSG_DBLOOKUP,
    opcode::SMSG_CLIENTCACHE_VERSION,`],
[`            ServerPacket::RealmSplit(s) => {
                self.glue_events.push(SessionEvent::RealmSplit(s.clone()));
            }`,
 `            ServerPacket::RealmSplit(s) => {
                self.glue_events.push(SessionEvent::RealmSplit(s.clone()));
            }
            ServerPacket::HdData(text) => {
                self.glue_events.push(SessionEvent::HdData(text.clone()));
            }`],
]);

pk('crates/benilla-app/src/net/io.rs', [[
`                // Hero Defense: data pro menu (statistiky hrdinu, zebricek) jdou nahoru stejne.
                for text in session.take_hd_data() {
                    if events_tx.send(SessionEvent::HdData(text)).is_err() {
                        return Ok(WorldEnd::Cycle(Cycle::Exit));
                    }
                }
`, ``]]);
