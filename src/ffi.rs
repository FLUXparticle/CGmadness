//! Alle Zeiger gehören dem Spiel-Thread. Rust kopiert die Daten, bevor
//! die Funktion zurückkehrt. Der Netzwerk-Thread sieht keine C++-Zeiger.
use crate::{Event, Network, wire::MAX_DATA};
use std::ffi::{CStr, c_char};
use std::slice;

#[repr(C)]
pub struct NetworkEvent {
    player: u32,
    size: u32,
    data: [u8; MAX_DATA],
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cgm_open(host: bool, name: *const c_char) -> Option<Box<Network>> {
    if name.is_null() {
        return None;
    }
    let name = unsafe { CStr::from_ptr(name) }.to_str().ok()?;
    let network = if host {
        Network::host(name)
    } else {
        Network::join(name)
    };
    network.ok().map(Box::new)
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn cgm_send(
    network: &Network,
    target: u32,
    data: *const u8,
    size: usize,
) -> bool {
    if data.is_null() || size > MAX_DATA {
        return false;
    }
    network.send(target, unsafe { slice::from_raw_parts(data, size) })
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_receive(network: &mut Network, event: &mut NetworkEvent) -> i32 {
    let Some(message) = network.receive() else {
        return 0;
    };
    let (kind, player, bytes): (_, _, &[u8]) = match &message {
        Event::Connected(id) => (1, *id, &[]),
        Event::Joined(id, name) => (2, *id, name.as_bytes()),
        Event::Left(id) => (3, *id, &[]),
        Event::Message(id, data) => (4, *id, data),
        Event::Disconnected => (5, 0, &[]),
    };
    event.player = player;
    event.size = bytes.len() as u32;
    event.data[..bytes.len()].copy_from_slice(bytes);
    kind
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_close(_network: Option<Box<Network>>) {}
