//! Kleine Gegenstelle für das Spiel. Nur drei Methoden aus Sandbox.idl.
use cgmadness::{ALL, Event, HOST, Network, OTHERS};
use std::io::{self, BufRead};
use std::{env, sync::mpsc, thread, time::Duration};

const SEND_STAGE: u8 = 1;
const LOAD_LEVEL: u8 = 2;
const RESUME_GAME: u8 = 3;
const LEVELS: [&str; 2] = ["01_first", "02_second"];

fn send_level(net: &Network, target: u32, name: &str) -> bool {
    let mut packet = vec![LOAD_LEVEL];
    packet.extend(name.as_bytes());
    net.send(target, &packet)
}

fn main() -> io::Result<()> {
    let host = match env::args().nth(1).as_deref() {
        Some("server") => true,
        Some("client") => false,
        _ => {
            eprintln!("cargo run --example beacon -- server|client [Name]");
            std::process::exit(2);
        }
    };
    let name = env::args().nth(2).unwrap_or_else(|| "CLI".into());
    let mut net = if host {
        Network::host(&name)?
    } else {
        Network::join(&name)?
    };
    // Nur die Eingabe darf auf Enter warten. Nachrichten verarbeiten wir weiter.
    let (keys, input) = mpsc::channel();
    thread::spawn(move || {
        for line in io::stdin().lock().lines().map_while(Result::ok) {
            if keys.send(line).is_err() {
                break;
            }
        }
    });

    let mut level = LEVELS[0];
    let mut session = 0u32;
    println!(
        "{} | q = Ende",
        if host {
            "Server: 1/2 = Level, s = Start"
        } else {
            "Suche Server..."
        }
    );
    loop {
        while let Some(event) = net.receive() {
            match event {
                Event::Connected(id) => {
                    println!("Verbunden als Spieler {id}");
                    if !host && !net.send(HOST, &[SEND_STAGE]) {
                        return Err(io::ErrorKind::BrokenPipe.into());
                    }
                }
                Event::Joined(id, name) => println!("+ {id} {name}"),
                Event::Left(id) => println!("- {id}"),
                Event::Disconnected => {
                    println!("Verbindung getrennt");
                    return Ok(());
                }
                Event::Message(from, bytes) => match bytes.as_slice() {
                    [SEND_STAGE] if host => {
                        if !send_level(&net, from, level) {
                            return Err(io::ErrorKind::BrokenPipe.into());
                        }
                    }
                    [LOAD_LEVEL, rest @ ..]
                        if from == HOST && rest.iter().all(u8::is_ascii_graphic) =>
                    {
                        println!("Level: {}", String::from_utf8_lossy(rest));
                    }
                    [RESUME_GAME, a, b, c, d] if from == HOST => {
                        println!("Game started ({})", u32::from_be_bytes([*a, *b, *c, *d]));
                    }
                    _ => {}
                },
            }
        }
        if let Ok(line) = input.try_recv() {
            let ok = match line.trim() {
                "q" => return Ok(()),
                key @ ("1" | "2") if host => {
                    level = if key == "1" { LEVELS[0] } else { LEVELS[1] };
                    println!("Level: {level}");
                    send_level(&net, OTHERS, level)
                }
                "s" if host => {
                    session += 1;
                    let mut packet = vec![RESUME_GAME];
                    packet.extend(session.to_be_bytes());
                    net.send(ALL, &packet)
                }
                _ => true,
            };
            if !ok {
                return Err(io::ErrorKind::BrokenPipe.into());
            }
        }
        thread::sleep(Duration::from_millis(16));
    }
}
