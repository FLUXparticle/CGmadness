use std::time::Duration;

unsafe extern "C" {
    fn cgm_poll_events() -> bool;
    fn cgm_idle() -> bool;
    fn cgm_interval_ms() -> i32;
    fn cgm_check_freeze();
    fn cgm_draw_frame();
}

// Only called on the main thread after GLUT initialization.
pub fn poll_events() -> bool {
    unsafe { cgm_poll_events() }
}
pub fn idle() -> bool {
    unsafe { cgm_idle() }
}
pub fn interval() -> Duration {
    Duration::from_millis(unsafe { cgm_interval_ms() } as u64)
}
pub fn draw() {
    unsafe {
        cgm_check_freeze();
        cgm_draw_frame();
    }
}
