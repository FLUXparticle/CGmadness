use cgmadness::{BeaconClient, BeaconServer, PORT};
use std::{env, io, thread, time::Duration};

// Im Spiel übernimmt die vorhandene C++-Schleife diesen Takt.
const FRAME: Duration = Duration::from_millis(16);

fn server() -> io::Result<()> {
    let mut server = BeaconServer::new()?;
    println!("Server auf UDP-Port {PORT}");
    loop {
        if server.update()? {
            println!("Beacon gesendet. Clients: {}", server.client_count());
        }
        thread::sleep(FRAME);
    }
}

fn client() -> io::Result<()> {
    let mut client = BeaconClient::new()?;
    let mut previous = None;
    println!("Warte auf Server auf UDP-Port {PORT}...");
    loop {
        let current = client.poll()?;
        if current != previous {
            match current {
                Some(address) => println!("Server gefunden: {address}"),
                None => println!("Server verschwunden. Warte auf Server..."),
            }
            previous = current;
        }
        thread::sleep(FRAME);
    }
}

fn main() -> io::Result<()> {
    match env::args().nth(1).as_deref() {
        Some("server") => server(),
        Some("client") => client(),
        _ => {
            eprintln!("Aufruf: cargo run --example beacon -- server|client");
            std::process::exit(2);
        }
    }
}
