use crate::process::Process;
use std::time::Duration;

unsafe extern "C" {
    fn cgm_poll_events() -> bool;
    fn cgm_idle() -> bool;
    fn cgm_interval_ms() -> i32;
    fn cgm_check_freeze();
    fn cgm_aspect() -> f32;
    fn cgm_begin_scene(aspect: f32);
    fn cgm_begin_hud(aspect: f32);
    fn cgm_end_frame();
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

pub fn draw(game: &mut impl Process) {
    unsafe { cgm_check_freeze() };
    let aspect = unsafe { cgm_aspect() };
    if aspect > 0.0 {
        game.pre_display();
        unsafe { cgm_begin_scene(aspect) };
        game.draw();
        unsafe { cgm_begin_hud(aspect) };
        game.draw_hud(1.0 / aspect, 1.0);
        unsafe { cgm_end_frame() };
    }
}
