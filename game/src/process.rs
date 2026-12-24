use crate::process_stack::{StackAction, StackEntry};
use std::{
    cell::RefCell,
    collections::VecDeque,
    ptr::{self, NonNull},
};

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

unsafe extern "C" {
    fn cgm_process_start(p: *mut RawProcess, previous: *mut RawProcess, pushed: bool);
    fn cgm_process_stop(p: *mut RawProcess);
    fn cgm_process_suspend(p: *mut RawProcess);
    fn cgm_process_resume(p: *mut RawProcess);
}

// Only the GLUT thread may submit transitions. Release the queue borrow before
// entering C++ again, since another transition can be requested synchronously.
thread_local! {
    static TASKS: RefCell<VecDeque<StackAction<CppProcess>>> = const { RefCell::new(VecDeque::new()) };
}

impl StackEntry for CppProcess {
    fn start(&mut self, previous: Option<&Self>, pushed: bool) {
        let previous = previous.map_or(ptr::null_mut(), |p| p.0.as_ptr());
        unsafe { cgm_process_start(self.0.as_ptr(), previous, pushed) }
    }
    fn stop(&mut self) {
        unsafe { cgm_process_stop(self.0.as_ptr()) }
    }
    fn suspend(&mut self) {
        unsafe { cgm_process_suspend(self.0.as_ptr()) }
    }
    fn resume(&mut self) {
        unsafe { cgm_process_resume(self.0.as_ptr()) }
    }
    fn next_action() -> Option<StackAction<Self>> {
        TASKS.with_borrow_mut(VecDeque::pop_front)
    }
}

#[unsafe(no_mangle)]
unsafe extern "C" fn cgm_push_state(p: *mut RawProcess) {
    if let Some(process) = unsafe { CppProcess::from_raw(p) } {
        TASKS.with_borrow_mut(|tasks| tasks.push_back(StackAction::Push(process)));
    }
}

#[unsafe(no_mangle)]
unsafe extern "C" fn cgm_set_state(p: *mut RawProcess, flush: bool) {
    if let Some(process) = unsafe { CppProcess::from_raw(p) } {
        let action = if flush {
            StackAction::Flush(process)
        } else {
            StackAction::Set(process)
        };
        TASKS.with_borrow_mut(|tasks| tasks.push_back(action));
    }
}

#[unsafe(no_mangle)]
extern "C" fn cgm_pop_state() {
    TASKS.with_borrow_mut(|tasks| tasks.push_back(StackAction::Pop));
}
