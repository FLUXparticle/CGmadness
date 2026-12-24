use crate::{game_clock::GameClock, window};
use std::{
    thread,
    time::{Duration, Instant},
};

use crate::process::Process;

pub fn run(game: &mut impl Process) {
    let start = Instant::now();
    let mut next_frame = start;
    let mut clock = GameClock::default();
    while window::poll_events() {
        let now = Instant::now();
        if now >= next_frame {
            next_frame = now + window::interval();
            while let Some(dt) = clock.next_step(now - start) {
                game.update(dt);
            }
            window::draw(game);
        }

        // Keep the editor's lightmap job moving between frames.
        if !window::idle() {
            let wait = next_frame.saturating_duration_since(Instant::now());
            thread::sleep(wait.min(Duration::from_millis(16)));
        }
    }
}
