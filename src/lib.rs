//! Eine Lobby hat einen Netzwerk-Thread. Spiel und CLI senden und empfangen
//! über zwei begrenzte Kanäle, ohne auf Netzwerkzugriffe warten zu müssen.
mod discovery;
mod ffi;
mod server;
mod wire;

pub use discovery::{BeaconClient, BeaconServer, PORT};
use server::Server;
use std::io::{self, ErrorKind};
use std::net::{Ipv4Addr, TcpListener, TcpStream};
use std::sync::mpsc::{self, Receiver, SyncSender, TryRecvError};
use std::thread::{self, JoinHandle};
use std::time::{Duration, Instant};
use wire::*;

pub const ALL: u32 = 0;
pub const HOST: u32 = 1;
pub const OTHERS: u32 = u32::MAX;
const VERSION: u32 = 0x43474d02; // CGM, Version 2
const TICK: Duration = Duration::from_millis(10);

fn valid_name(name: &[u8]) -> bool {
    (1..=16).contains(&name.len()) && name.iter().all(|c| c.is_ascii_alphanumeric() || *c == b' ')
}

#[derive(Debug, PartialEq)]
pub enum Event {
    Connected(u32),
    Joined(u32, String),
    Left(u32),
    Message(u32, Vec<u8>),
    Disconnected,
}

pub struct Network {
    connected: bool,
    outgoing: Option<SyncSender<Frame>>,
    incoming: Receiver<Event>,
    worker: Option<JoinHandle<io::Result<()>>>,
}

impl Network {
    pub fn host(name: &str) -> io::Result<Self> {
        let listener = TcpListener::bind((Ipv4Addr::UNSPECIFIED, PORT))?;
        let (server, client) = Server::start(listener)?;
        Self::spawn(
            name,
            Some((server, Some(BeaconServer::new()?))),
            Some(client),
        )
    }

    pub fn join(name: &str) -> io::Result<Self> {
        Self::spawn(name, None, None)
    }

    fn spawn(
        name: &str,
        host: Option<(Server, Option<BeaconServer>)>,
        client: Option<Connection>,
    ) -> io::Result<Self> {
        if !valid_name(name.as_bytes()) {
            return Err(ErrorKind::InvalidInput.into());
        }
        let (outgoing, commands) = mpsc::sync_channel(128);
        let (events, incoming) = mpsc::sync_channel(128);
        let hello = Frame::new(HELLO, VERSION, name.as_bytes());
        let worker =
            thread::Builder::new().spawn(move || run(host, client, hello, commands, events))?;
        Ok(Self {
            connected: false,
            outgoing: Some(outgoing),
            incoming,
            worker: Some(worker),
        })
    }

    pub fn send(&self, target: u32, data: &[u8]) -> bool {
        self.connected
            && data.len() <= MAX_DATA
            && self
                .outgoing
                .as_ref()
                .unwrap()
                .try_send(Frame::new(DATA, target, data))
                .is_ok()
    }

    pub fn receive(&mut self) -> Option<Event> {
        match self.incoming.try_recv() {
            Ok(event) => {
                if matches!(event, Event::Connected(_)) {
                    self.connected = true;
                }
                Some(event)
            }
            Err(TryRecvError::Disconnected) if self.worker.is_some() => {
                self.connected = false;
                self.finish();
                Some(Event::Disconnected)
            }
            _ => None,
        }
    }

    fn finish(&mut self) {
        if let Some(worker) = self.worker.take() {
            worker.thread().unpark();
            match worker.join() {
                Ok(Err(e)) if e.kind() != ErrorKind::UnexpectedEof => eprintln!("Network: {e}"),
                Err(_) => eprintln!("Network thread stopped unexpectedly"),
                _ => {}
            }
        }
    }
}

impl Drop for Network {
    fn drop(&mut self) {
        // Der letzte Sender wird geschlossen, bevor wir auf den Thread warten.
        self.outgoing.take();
        self.finish();
    }
}

fn discover(commands: &Receiver<Frame>) -> io::Result<Option<Connection>> {
    let mut discovery = BeaconClient::new()?;
    loop {
        if matches!(commands.try_recv(), Err(TryRecvError::Disconnected)) {
            return Ok(None);
        }
        if let Some(address) = discovery.poll()? {
            if let Ok(stream) = TcpStream::connect_timeout(&address, Duration::from_millis(250)) {
                return Connection::new(stream).map(Some);
            }
            thread::park_timeout(Duration::from_millis(200));
        }
        thread::park_timeout(TICK);
    }
}

fn run(
    mut host: Option<(Server, Option<BeaconServer>)>,
    client: Option<Connection>,
    hello: Frame,
    commands: Receiver<Frame>,
    events: SyncSender<Event>,
) -> io::Result<()> {
    let mut client = match client {
        Some(client) => client,
        None => match discover(&commands)? {
            Some(client) => client,
            None => return Ok(()),
        },
    };
    client.queue(&hello);
    let mut connected = false;
    let start = Instant::now();
    loop {
        if let Some((server, beacon)) = &mut host {
            server.update()?;
            if let Some(beacon) = beacon {
                beacon.update()?;
            }
        }
        loop {
            match commands.try_recv() {
                Ok(frame) => client.queue(&frame),
                Err(TryRecvError::Empty) => break,
                Err(TryRecvError::Disconnected) => return Ok(()),
            }
        }
        if !connected && start.elapsed() >= Duration::from_secs(5) {
            return Err(ErrorKind::TimedOut.into());
        }
        for frame in client.poll()? {
            let id = frame.player;
            let event = match frame.kind {
                HELLO if !connected && frame.data.is_empty() => {
                    connected = true;
                    Event::Connected(id)
                }
                JOIN if connected && valid_name(&frame.data) => {
                    Event::Joined(id, String::from_utf8(frame.data).unwrap())
                }
                LEFT if connected => Event::Left(id),
                DATA if connected => Event::Message(id, frame.data),
                _ => return Err(ErrorKind::InvalidData.into()),
            };
            events
                .try_send(event)
                .map_err(|_| io::Error::other("Event queue full or closed"))?;
        }
        thread::park_timeout(TICK);
    }
}

#[cfg(test)]
mod tests;
