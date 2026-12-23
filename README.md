# CGmadness
###### a Marble Madness clone

CGmadness is based on the classic game Marble Madness. It is running on OpenGL and uses current CG techniques like light maps, bump-mapping and reflection shader. It also has an editor where you can create your own levels.

## Hooks

If you plan to jump aroung in your clone of this repository, you should install this `post-checkout` hook in your `.git/hooks` directory.

```
#!/bin/sh

if [ "$(git-diff --name-status "$1" "$2" | egrep '\.cp?p?$' | sed 's/^..//;s/\.c.*//' | uniq -d)" ]
then
	echo "cleaning .deps/" >&2
	rm -rf .deps/ >/dev/null
fi
```

## Build

Build is tested on Linux and MacOS X. But should work on Windows, too, with [Cygwin](https://www.cygwin.com/) or [MinGW](http://www.mingw.org/).

#### Ubuntu 14.04 to 16.04

```
sudo apt-get install build-essential freeglut3-dev libglew-dev libglu1-mesa-dev
make
```

#### MacOS X

install [Homebrew](http://brew.sh/)

```
brew install gcc glew
make
```

## Rust LAN beacon example

Run the same example on two machines in the same IPv4 broadcast domain.
On the host run `cargo run --example beacon -- server`.
On the other machine run `cargo run --example beacon -- client`.

Both roles bind UDP port 42042. Run only one instance per machine.
The server broadcasts `CGMADNESS/1` once a second. Stop it with Ctrl+C.
The client should report the server missing after five seconds and detect
it again when it restarts. A firewall may block incoming broadcasts.

The example simulates a game loop. Later the C++ menu can own one Rust
instance per screen through an opaque handle. Call `update()` or `poll()`
once per frame and release the handle when leaving the screen. The client
returns the last visible address even between packets. A beacon only
announces a server. Joining a game is a separate step.

Run `cargo test` for a loopback test on one machine. The C++ game still
builds independently with `make`.
