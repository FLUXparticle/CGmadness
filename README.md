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

Run `cargo run` from the project root to start in an 800 × 600 window.
Use `cargo run -- --fullscreen` for full screen. The game requires Rust
(edition 2024), Make, Perl, a C++ compiler, OpenGL, FreeGLUT (Apple GLUT
on macOS), GLU and GLEW.

Cargo runs [game/build.rs](game/build.rs) to build the legacy C++ archive
with Make. The [Rust game loop](game/src/game_loop.rs) polls GLUT and runs
all pending 16 ms simulation steps. The [process stack](game/src/process_stack.rs)
updates each process before applying queued transitions. C++ owns the process
objects and renders the scene and HUD. Window events and OpenGL stay on the
main thread.

`make run` forwards to Cargo. `make` also builds the standalone C++ level
converter and copies the game into the project root. Use `make convert-cgm`
for the converter alone. Run `cargo test --workspace --all-targets` for the
network, clock and process tests.

#### macOS

Install the Xcode command line tools, Rust and Homebrew, then run
`brew install glew`. In RustRover open the project root and select
**CG Madness (macOS)** in the run configurations. This runs `make -j4 run`.

#### Windows

Use the MSYS2 UCRT64 shell with the UCRT64 builds of GCC, FreeGLUT, GLEW
and Rust. Keep the UCRT64 tools and DLLs on PATH. Install the matching `rust-src` package for RustRover code insight.

```bash
pacman -S --needed make perl mingw-w64-ucrt-x86_64-{gcc,freeglut,glew,rust,rust-src}
cargo run
```

#### Linux

Install the development packages for FreeGLUT, GLU and GLEW in addition to
the build tools, then run `cargo run`.

## Network Game

Select **Network Game**, enter a player name and choose **continue**.
The game remembers your name until you quit. Choose **server** on one
computer and **client** on another in the same LAN. The client discovers
the server via UDP broadcast and connects over TCP, both on port 42042.

The host can select **change level**, use the arrow keys and confirm with
**choose**. Clients can join during selection. The host processes pending
level requests once it returns to the lobby. A new client may receive the
same level twice, once by broadcast and once in reply to its request.
**Back** from level selection and **disconnect** from the lobby return
to the main menu.

**Start** begins a round for the players in the lobby. Late joiners see
who is playing and wait for the next round. Each player controls their
own ball. Balls can pass through each other. Use the arrow keys to roll,
Space to jump and Enter to retry.

Reach the goal or press Esc and choose **give up** to see the results.
The host can select **lobby** to end the round for everyone, including
players still on the course.

### Code layout

The C++ lobby follows `sandbox_complete` (01319ee9). The menu screens live
in [screen/sandbox](screen/sandbox). [SandboxGame](sandbox/SandboxGame.cpp)
runs underneath the lobby and calls `Client::processMessages(this)` each frame.
[SandboxProxy](sandbox/SandboxProxy.cpp) and [SandboxStub](sandbox/SandboxStub.cpp)
implement the lobby and game methods from [Sandbox.idl](sandbox/Sandbox.idl) by hand.
The IDL documents the original method order. It is not a build input for
a generator. [Client](net/Client.cpp) calls the [Rust interface](net/network.h)
for discovery, TCP connections, player IDs, routing and event queues.

### Rust protocol test

Either side can use the standalone Rust example to test discovery, level
selection and the start signal. Use two game instances to test ball movement.

```bash
cargo run --example beacon -- server Alice
cargo run --example beacon -- client Bob
```

On the server, enter `1` or `2` to select a test level and `s` to send the
start signal. Enter `q` on either side to quit. Run `cargo test` for loopback tests.
