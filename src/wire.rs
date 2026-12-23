//! TCP liefert einen Bytestrom. Ein Längenfeld trennt die Nachrichten,
//! auch wenn ein read nur einen Teil oder mehrere auf einmal liefert.

use std::io::{self, ErrorKind, Read, Write};
use std::net::TcpStream;

pub const MAX_DATA: usize = 1024;
pub const HELLO: u8 = 1;
pub const JOIN: u8 = 2;
pub const LEFT: u8 = 3;
pub const DATA: u8 = 4;
const HEADER: usize = 7;

#[derive(Clone, Debug, PartialEq)]
pub struct Frame {
    pub kind: u8,
    // Bei DATA steht hier zum Server hin der Empfänger, zurück der Absender.
    pub player: u32,
    pub data: Vec<u8>,
}

impl Frame {
    pub fn new(kind: u8, player: u32, data: &[u8]) -> Self {
        Self {
            kind,
            player,
            data: data.to_vec(),
        }
    }

    fn encode(&self, out: &mut Vec<u8>) {
        out.push(self.kind);
        out.extend(self.player.to_be_bytes());
        out.extend((self.data.len() as u16).to_be_bytes());
        out.extend(&self.data);
    }

    fn take(input: &mut Vec<u8>) -> io::Result<Option<Self>> {
        if input.len() < HEADER {
            return Ok(None);
        }
        let size = u16::from_be_bytes([input[5], input[6]]) as usize;
        if size > MAX_DATA {
            return Err(ErrorKind::InvalidData.into());
        }
        let end = HEADER + size;
        if input.len() < end {
            return Ok(None);
        }
        let player = u32::from_be_bytes(input[1..5].try_into().unwrap());
        let frame = Self::new(input[0], player, &input[HEADER..end]);
        input.drain(..end);
        Ok(Some(frame))
    }
}

pub struct Connection {
    stream: TcpStream,
    input: Vec<u8>,
    output: Vec<u8>,
}

impl Connection {
    pub fn new(stream: TcpStream) -> io::Result<Self> {
        stream.set_nonblocking(true)?;
        stream.set_nodelay(true)?;
        Ok(Self {
            stream,
            input: Vec::new(),
            output: Vec::new(),
        })
    }

    pub fn queue(&mut self, frame: &Frame) {
        // Ein langsamer Empfänger darf den Speicher nicht unbegrenzt füllen.
        if self.output.len() < 65536 {
            frame.encode(&mut self.output);
        }
    }

    pub fn poll(&mut self) -> io::Result<Vec<Frame>> {
        if self.output.len() >= 65536 {
            return Err(ErrorKind::TimedOut.into());
        }
        if !self.output.is_empty() {
            match self.stream.write(&self.output) {
                Ok(0) => return Err(ErrorKind::WriteZero.into()),
                Ok(n) => {
                    self.output.drain(..n);
                }
                Err(e) if e.kind() == ErrorKind::WouldBlock => {}
                Err(e) => return Err(e),
            }
        }

        let mut bytes = [0; 4096];
        match self.stream.read(&mut bytes) {
            Ok(0) => return Err(ErrorKind::UnexpectedEof.into()),
            Ok(n) => self.input.extend(&bytes[..n]),
            Err(e) if e.kind() == ErrorKind::WouldBlock => {}
            Err(e) => return Err(e),
        }

        let mut frames = Vec::new();
        while let Some(frame) = Frame::take(&mut self.input)? {
            frames.push(frame);
        }
        Ok(frames)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn fragmented_and_consecutive_frames() {
        let f = Frame::new(DATA, 42, &[0, 255, 1]);
        let mut bytes = Vec::new();
        f.encode(&mut bytes);
        let last = bytes.pop().unwrap();
        assert_eq!(Frame::take(&mut bytes).unwrap(), None);
        bytes.push(last);
        f.encode(&mut bytes);
        for _ in 0..2 {
            assert_eq!(Frame::take(&mut bytes).unwrap(), Some(f.clone()));
        }
        assert!(bytes.is_empty());
        assert!(Frame::take(&mut vec![255; HEADER]).is_err());
    }
}
