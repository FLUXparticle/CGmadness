mod game_clock;
mod game_loop;
mod process;
mod process_stack;
mod window;

use process::{CppProcess, RawProcess};
// Link the Rust network exports used by the C++ client.
use cgmadness as _;
use std::{
    env,
    ffi::{CString, c_char, c_int},
    path::Path,
    ptr,
};

unsafe extern "C" {
    fn cgm_init(argc: c_int, argv: *mut *mut c_char) -> *mut RawProcess;
}

fn main() -> std::io::Result<()> {
    let exe = env::current_exe()?;
    let root = exe
        .parent()
        .filter(|dir| dir.join("data/logo.tga").is_file())
        .unwrap_or_else(|| Path::new(env!("CARGO_MANIFEST_DIR")).parent().unwrap());
    env::set_current_dir(root)?;

    // GLUT can rearrange argv and remove its own options.
    let mut args: Vec<_> = env::args()
        .map(|arg| CString::new(arg).unwrap().into_bytes_with_nul())
        .collect();
    let mut argv: Vec<_> = args.iter_mut().map(|arg| arg.as_mut_ptr().cast()).collect();
    argv.push(ptr::null_mut());
    let first = unsafe { CppProcess::from_raw(cgm_init(args.len() as c_int, argv.as_mut_ptr())) }
        .ok_or_else(|| std::io::Error::other("Could not initialize GLUT"))?;
    let mut game = process_stack::ProcessStack::new(first);
    game_loop::run(&mut game);
    Ok(())
}
