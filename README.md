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

Run `make` from the project root. The game requires a C++ compiler, Perl,
OpenGL, GLUT, GLEW and a Rust toolchain supporting edition 2024. Make runs
Cargo and links the Rust static library into the game. The level converter
remains a standalone C++ program.

Use `make run` to build and start the game in an 800 × 600 window.
Running the executable directly starts it full screen unless you pass
`--windowed`.

#### macOS

Install the Xcode command line tools, Rust and Homebrew, then run
`brew install glew`. In RustRover open the project root and select
**CG Madness (macOS)** in the run configurations. This runs `make -j4 run`.

#### Windows

Use the MSYS2 UCRT64 shell with the UCRT64 builds of GCC, FreeGLUT, GLEW
and Rust. Install the matching `rust-src` package for RustRover code insight.

```bash
pacman -S --needed make perl mingw-w64-ucrt-x86_64-{gcc,freeglut,glew,rust,rust-src}
make run
```

#### Linux

Install the development packages for GLUT, GLU and GLEW in addition to
the build tools, then run `make`.

## Network Game

Select **Network Game → server** on one computer and **Network Game → client**
on another in the same LAN. Press Esc to leave a lobby and release its socket.
C++ calls Rust once per frame through [network.h](screen/network/network.h).
Rust handles discovery and timeouts. The server counts distinct client
addresses that replied within the last five seconds, excluding the host.
This tests LAN presence only. Joining a game and synchronizing players are
still separate steps.

## Rust LAN beacon example

Run the same example on two machines in the same IPv4 broadcast domain.
On the host run `cargo run --example beacon -- server`.
On the other machine run `cargo run --example beacon -- client`.

Both roles bind UDP port 42042. Run only one instance per machine.
The server broadcasts `CGMADNESS/1` once a second. Stop it with Ctrl+C.
The client should report the server missing after five seconds and detect
it again when it restarts. A firewall may block incoming broadcasts.

The example uses the same Rust logic as the game. Each client replies to
the sender with `CGMADNESS/1 CLIENT`. The server prints the active count
when sending a beacon. Run `cargo test` for local loopback tests.
