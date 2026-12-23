use super::*;

#[test]
fn discovery_over_loopback() -> io::Result<()> {
    // Freie lokale Ports verwenden, damit der Test keine LAN-Partie stört.
    let socket = UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?;
    socket.set_read_timeout(Some(Duration::from_secs(2)))?;
    let address = socket.local_addr()?;
    let mut client = BeaconClient::from_socket(socket);
    let server = UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?;
    let sender = server.local_addr()?;

    server.send_to(b"CGMADNESS/2", address)?;
    assert_eq!(client.poll()?, None);
    server.send_to(BEACON, address)?;
    assert_eq!(client.poll()?, Some(sender));

    // Ab jetzt wie im Spiel ohne Warten lesen.
    client.socket.set_nonblocking(true)?;
    assert_eq!(client.poll()?, Some(sender));
    let (_, seen) = client.last_seen.unwrap();
    assert_eq!(client.visible_server(seen + INTERVAL), Some(sender));
    assert_eq!(client.visible_server(seen + TIMEOUT), None);
    Ok(())
}

#[test]
fn server_counts_distinct_replies_and_expires_them() -> io::Result<()> {
    let socket = UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?;
    socket.set_read_timeout(Some(Duration::from_secs(2)))?;
    let address = socket.local_addr()?;
    let mut server = BeaconServer::from_socket(socket);
    let mut client = BeaconClient::from_socket(UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?);
    client
        .socket
        .set_read_timeout(Some(Duration::from_secs(2)))?;
    let other = UdpSocket::bind((Ipv4Addr::LOCALHOST, 0))?;
    let now = Instant::now();

    // Auch der eigene Broadcast kann beim Server ankommen.
    server.socket.send_to(BEACON, address)?;
    server.receive_reply(now)?;
    assert_eq!(server.client_count(), 0);

    for _ in 0..2 {
        server.socket.send_to(BEACON, client.socket.local_addr()?)?;
        assert_eq!(client.poll()?, Some(address));
        server.receive_reply(now)?;
        assert_eq!(server.client_count(), 1);
    }
    other.send_to(REPLY, address)?;
    server.receive_reply(now + INTERVAL)?;
    assert_eq!(server.client_count(), 2);

    server.socket.set_nonblocking(true)?;
    server.receive_reply(now + TIMEOUT)?;
    assert_eq!(server.client_count(), 1);
    server.receive_reply(now + TIMEOUT + INTERVAL)?;
    assert_eq!(server.client_count(), 0);
    Ok(())
}
