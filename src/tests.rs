use super::*;
use std::net::UdpSocket;

#[test]
fn discovery_over_loopback() -> io::Result<()> {
    let socket = UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?;
    socket.set_read_timeout(Some(Duration::from_secs(2)))?;
    let address = socket.local_addr()?;
    let mut client = BeaconClient::from_socket(socket);
    let server = UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?;
    server.send_to(b"CGMADNESS/1", address)?;
    assert_eq!(client.poll()?, None);
    server.send_to(discovery::BEACON, address)?;
    let target = Some((Ipv4Addr::LOCALHOST, PORT).into());
    assert_eq!(client.poll()?, target);
    let now = Instant::now();
    assert_eq!(client.visible_server(now), target);
    assert_eq!(client.visible_server(now + Duration::from_secs(5)), None);
    server.set_nonblocking(true)?;
    assert_eq!(
        server.recv(&mut [0]).unwrap_err().kind(),
        ErrorKind::WouldBlock
    );
    Ok(())
}

fn next(peer: &mut Network) -> Event {
    let start = Instant::now();
    loop {
        if let Some(event) = peer.receive() {
            return event;
        }
        assert!(start.elapsed() < Duration::from_secs(2), "missing event");
        thread::sleep(TICK);
    }
}

#[test]
fn lobby_over_loopback() -> io::Result<()> {
    let listener = TcpListener::bind((Ipv4Addr::LOCALHOST, 0))?;
    let address = listener.local_addr()?;
    let (server, client) = Server::start(listener)?;
    let mut host = Network::spawn("Host", Some((server, None)), Some(client))?;
    assert_eq!(next(&mut host), Event::Connected(HOST));
    assert_eq!(next(&mut host), Event::Joined(HOST, "Host".into()));
    let join = |name| {
        Network::spawn(
            name,
            None,
            Some(Connection::new(TcpStream::connect(address)?)?),
        )
    };
    let mut a = join("Alice")?;
    assert!(!a.send(HOST, &[1]));
    assert_eq!(next(&mut a), Event::Connected(2));
    assert_eq!(next(&mut a), Event::Joined(HOST, "Host".into()));
    assert_eq!(next(&mut a), Event::Joined(2, "Alice".into()));
    assert_eq!(next(&mut host), Event::Joined(2, "Alice".into()));
    let mut b = join("Bob")?;
    assert_eq!(next(&mut b), Event::Connected(3));
    for _ in 0..3 {
        next(&mut b);
    }
    assert_eq!(next(&mut a), Event::Joined(3, "Bob".into()));
    assert_eq!(next(&mut host), Event::Joined(3, "Bob".into()));

    assert!(!a.send(HOST, &[0; 1025]));
    assert!(a.send(HOST, &[1]));
    assert_eq!(next(&mut host), Event::Message(2, vec![1]));
    assert!(host.send(OTHERS, &[2, 0, 255]));
    for client in [&mut a, &mut b] {
        assert_eq!(next(client), Event::Message(HOST, vec![2, 0, 255]));
    }
    assert!(host.send(ALL, &[3]));
    for client in [&mut host, &mut a, &mut b] {
        assert_eq!(next(client), Event::Message(HOST, vec![3]));
    }
    drop(a);
    assert_eq!(next(&mut host), Event::Left(2));
    assert_eq!(next(&mut b), Event::Left(2));
    drop(host);
    assert_eq!(next(&mut b), Event::Disconnected);
    assert!(!b.send(HOST, &[1]));
    assert_eq!(b.receive(), None);
    Ok(())
}
