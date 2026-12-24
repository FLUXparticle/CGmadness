use crate::{game_clock::GameClock, window};
use std::{
    thread,
    time::{Duration, Instant},
};

unsafe extern "C" {
    fn cgm_update(dt: f32);
}

pub fn run() {
    let start = Instant::now();
    let mut next_frame = start;
    let mut clock = GameClock::default();
    while window::poll_events() {
        let now = Instant::now();
        if now >= next_frame {
            next_frame = now + window::interval();
            while let Some(dt) = clock.next_step(now - start) {
                unsafe { cgm_update(dt) };
            }
            window::draw();
        }

        // Keep the editor's lightmap job moving between frames.
        if !window::idle() {
            let wait = next_frame.saturating_duration_since(Instant::now());
            thread::sleep(wait.min(Duration::from_millis(16)));
        }
    }
}
