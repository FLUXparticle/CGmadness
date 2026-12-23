//! Nur die Suche verwendet UDP. Nach dem Verbindungsaufbau übernimmt TCP.
use std::io::{self, ErrorKind};
use std::net::{Ipv4Addr, SocketAddr, UdpSocket};
use std::time::{Duration, Instant};

pub const PORT: u16 = 42042;
pub(crate) const BEACON: &[u8] = b"CGMADNESS/2";
const INTERVAL: Duration = Duration::from_secs(1);
const TIMEOUT: Duration = Duration::from_secs(5);

fn open_socket() -> io::Result<UdpSocket> {
    let socket = UdpSocket::bind((Ipv4Addr::UNSPECIFIED, PORT))?;
    socket.set_nonblocking(true)?;
    Ok(socket)
}

pub struct BeaconServer {
    socket: UdpSocket,
    next_send: Instant,
}

impl BeaconServer {
    pub fn new() -> io::Result<Self> {
        // Nur der Empfänger braucht den festen UDP-Port.
        let socket = UdpSocket::bind((Ipv4Addr::UNSPECIFIED, 0))?;
        socket.set_broadcast(true)?;
        socket.set_nonblocking(true)?;
        Ok(Self {
            socket,
            next_send: Instant::now(),
        })
    }

    /// Sendet beim ersten Aufruf und danach höchstens einmal pro Sekunde.
    /// Bei vollem Sendepuffer versuchen wir es im nächsten Frame erneut.
    pub fn update(&mut self) -> io::Result<bool> {
        let now = Instant::now();
        if now < self.next_send {
            return Ok(false);
        }

        match self.socket.send_to(BEACON, (Ipv4Addr::BROADCAST, PORT)) {
            Ok(_) => {
                self.next_send = Instant::now() + INTERVAL;
                Ok(true)
            }
            Err(e) if e.kind() == ErrorKind::WouldBlock => Ok(false),
            Err(e) => Err(e),
        }
    }
}

pub struct BeaconClient {
    socket: UdpSocket,
    last_seen: Option<(SocketAddr, Instant)>,
    // Auch fremde UDP-Pakete sollen unter Windows vollständig in den Puffer passen.
    buffer: [u8; 65535],
}

impl BeaconClient {
    pub fn new() -> io::Result<Self> {
        Ok(Self::from_socket(open_socket()?))
    }

    pub(crate) fn from_socket(socket: UdpSocket) -> Self {
        Self {
            socket,
            last_seen: None,
            buffer: [0; 65535],
        }
    }

    /// Liefert auch zwischen zwei Beacons die Adresse des zuletzt gesehenen Servers.
    /// Nach fünf Sekunden ohne gültiges Paket verschwindet er wieder.
    pub fn poll(&mut self) -> io::Result<Option<SocketAddr>> {
        // Pro Frame höchstens ein Paket lesen, damit die Spielschleife weiterläuft.
        match self.socket.recv_from(&mut self.buffer) {
            Ok((size, from)) if &self.buffer[..size] == BEACON => {
                // Der TCP-Port ist fest, der UDP-Absenderport ist beliebig.
                let address = SocketAddr::new(from.ip(), PORT);
                self.last_seen = Some((address, Instant::now()));
            }
            // Ein fremdes Paket oder ein leerer Socket ändern den Status nicht.
            Ok(_) => {}
            Err(e) if e.kind() == ErrorKind::WouldBlock => {}
            Err(e) => return Err(e),
        }

        Ok(self.visible_server(Instant::now()))
    }

    pub(crate) fn visible_server(&self, now: Instant) -> Option<SocketAddr> {
        let (address, seen) = self.last_seen?;
        (now.duration_since(seen) < TIMEOUT).then_some(address)
    }
}
