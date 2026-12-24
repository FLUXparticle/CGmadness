use std::time::Duration;

#[derive(Default)]
pub struct GameClock {
    simulated_ms: u128,
}

impl GameClock {
    // Match the old integer timer, including its rounding at step boundaries.
    pub fn next_step(&mut self, elapsed: Duration) -> Option<f32> {
        if self.simulated_ms >= elapsed.as_millis() {
            return None;
        }
        self.simulated_ms += 16;
        Some(0.016)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn catches_up_without_discarding_time() {
        let mut clock = GameClock::default();
        for (ms, count) in [(0, 0), (1, 1), (16, 0), (17, 1), (1000, 61), (10_000, 562)] {
            let mut steps = 0;
            while let Some(dt) = clock.next_step(Duration::from_millis(ms)) {
                assert_eq!(dt, 0.016);
                steps += 1;
            }
            assert_eq!(steps, count);
        }
    }
}
