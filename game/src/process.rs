use std::ptr::NonNull;

pub trait Process {
    fn update(&mut self, dt: f32);
    fn pre_display(&mut self);
    fn draw(&self);
    fn draw_hud(&mut self, width: f32, height: f32);
}

#[repr(C)]
pub struct RawProcess {
    _private: [u8; 0],
}

unsafe extern "C" {
    fn cgm_process_update(p: *mut RawProcess, dt: f32);
    fn cgm_process_pre_display(p: *mut RawProcess);
    fn cgm_process_draw(p: *const RawProcess);
    fn cgm_process_draw_hud(p: *mut RawProcess, width: f32, height: f32);
}

// Non-owning and confined to the GLUT thread. Never delete the C++ object here.
pub struct CppProcess(NonNull<RawProcess>);

impl CppProcess {
    /// Safety: C++ must keep the process alive for all uses on the game thread.
    pub unsafe fn from_raw(p: *mut RawProcess) -> Option<Self> {
        NonNull::new(p).map(Self)
    }
}

impl Process for CppProcess {
    fn update(&mut self, dt: f32) {
        unsafe { cgm_process_update(self.0.as_ptr(), dt) }
    }

    fn pre_display(&mut self) {
        unsafe { cgm_process_pre_display(self.0.as_ptr()) }
    }

    fn draw(&self) {
        unsafe { cgm_process_draw(self.0.as_ptr()) }
    }

    fn draw_hud(&mut self, width: f32, height: f32) {
        unsafe { cgm_process_draw_hud(self.0.as_ptr(), width, height) }
    }
}
