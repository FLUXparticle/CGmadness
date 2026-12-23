//! C++ besitzt die Handles zwischen create und destroy. Nur Rust greift auf
//! deren Inhalt zu. Alle Aufrufe erfolgen nacheinander im Spiel-Thread.

use crate::{BeaconClient, BeaconServer};
use std::ffi::c_int;

// Box hält das Objekt an einer festen Adresse. Bei einem Fehler erhält C++ NULL.
#[unsafe(no_mangle)]
pub extern "C" fn cgm_server_create() -> Option<Box<BeaconServer>> {
    BeaconServer::new().ok().map(Box::new)
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_server_update(server: &mut BeaconServer) -> c_int {
    match server.update() {
        Ok(_) => server.client_count() as c_int,
        Err(_) => -1,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_server_destroy(_server: Option<Box<BeaconServer>>) {
    // Die Box wird hier freigegeben und der Socket geschlossen.
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_client_create() -> Option<Box<BeaconClient>> {
    BeaconClient::new().ok().map(Box::new)
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_client_update(client: &mut BeaconClient) -> c_int {
    match client.poll() {
        Ok(Some(_)) => 1,
        Ok(None) => 0,
        Err(_) => -1,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn cgm_client_destroy(_client: Option<Box<BeaconClient>>) {}
