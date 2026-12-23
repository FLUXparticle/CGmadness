//! Der Server vergibt IDs und verteilt Bytes. Nur die beiden Frontends
//! kennen die Bedeutung der Spielnachrichten.

use crate::wire::*;
use crate::{ALL, HOST, OTHERS, VERSION, valid_name};
use std::collections::BTreeMap;
use std::io::{self, ErrorKind};
use std::net::{Ipv4Addr, TcpListener, TcpStream};
use std::time::{Duration, Instant};

struct Player {
    connection: Connection,
    name: Option<Vec<u8>>,
    since: Instant,
}

pub struct Server {
    listener: TcpListener,
    players: BTreeMap<u32, Player>,
    next_id: u32,
}

impl Server {
    // Der Spielleiter nimmt wie früher über einen lokalen TCP-Client teil.
    pub fn start(listener: TcpListener) -> io::Result<(Self, Connection)> {
        let local = TcpStream::connect((Ipv4Addr::LOCALHOST, listener.local_addr()?.port()))?;
        let (stream, address) = listener.accept()?;
        listener.set_nonblocking(true)?;
        if address != local.local_addr()? {
            return Err(ErrorKind::ConnectionAborted.into());
        }
        let mut server = Self {
            listener,
            players: BTreeMap::new(),
            next_id: HOST,
        };
        server.add(stream)?;
        Ok((server, Connection::new(local)?))
    }

    fn add(&mut self, stream: TcpStream) -> io::Result<()> {
        let connection = Connection::new(stream)?;
        self.players.insert(
            self.next_id,
            Player {
                connection,
                name: None,
                since: Instant::now(),
            },
        );
        self.next_id += 1;
        Ok(())
    }

    pub fn update(&mut self) -> io::Result<()> {
        match self.listener.accept() {
            Ok((stream, _)) => {
                if self.players.len() < 10 {
                    self.add(stream)?;
                }
            }
            Err(e) if e.kind() == ErrorKind::WouldBlock => {}
            Err(e) => return Err(e),
        }

        // Während der Verarbeitung kann sich die Spielerliste ändern.
        let ids: Vec<_> = self.players.keys().copied().collect();
        for id in ids {
            if self.read_player(id).is_err() {
                let player = self.players.remove(&id).unwrap();
                if player.name.is_some() {
                    self.route(ALL, Frame::new(LEFT, id, &[]));
                }
            }
        }
        Ok(())
    }

    fn read_player(&mut self, id: u32) -> io::Result<()> {
        let player = self.players.get_mut(&id).unwrap();
        if player.name.is_none() && player.since.elapsed() >= Duration::from_secs(5) {
            return Err(ErrorKind::TimedOut.into());
        }
        for frame in player.connection.poll()? {
            if self.players[&id].name.is_none() {
                if frame.kind != HELLO || frame.player != VERSION || !valid_name(&frame.data) {
                    return Err(ErrorKind::InvalidData.into());
                }
                self.join(id, frame.data);
            } else if frame.kind == DATA {
                // Die Absender-ID stammt immer von der Verbindung.
                self.route(frame.player, Frame::new(DATA, id, &frame.data));
            } else {
                return Err(ErrorKind::InvalidData.into());
            }
        }
        Ok(())
    }

    fn join(&mut self, id: u32, name: Vec<u8>) {
        let mut roster = vec![Frame::new(HELLO, id, &[])];
        for (&other, player) in &self.players {
            if let Some(name) = &player.name {
                roster.push(Frame::new(JOIN, other, name));
            }
        }
        let new_player = self.players.get_mut(&id).unwrap();
        for frame in roster {
            new_player.connection.queue(&frame);
        }
        new_player.name = Some(name.clone());
        self.route(ALL, Frame::new(JOIN, id, &name));
    }

    fn route(&mut self, target: u32, frame: Frame) {
        for (&id, player) in &mut self.players {
            let addressed =
                target == ALL || target == id || (target == OTHERS && id != frame.player);
            if addressed && player.name.is_some() {
                player.connection.queue(&frame);
            }
        }
    }
}
