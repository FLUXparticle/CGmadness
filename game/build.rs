use std::{env, fs, path::Path, process::Command};

fn watch_sources(dir: &Path) {
    for entry in fs::read_dir(dir).unwrap() {
        let entry = entry.unwrap();
        let path = entry.path();
        if entry.file_type().unwrap().is_dir() {
            if !matches!(
                path.file_name().unwrap().to_str(),
                Some("target" | "build" | "game")
            ) && !path.file_name().unwrap().to_string_lossy().starts_with('.')
            {
                watch_sources(&path);
            }
        } else if matches!(
            path.extension().and_then(|e| e.to_str()),
            Some("cpp" | "c" | "hpp" | "h" | "pch" | "inc" | "pl")
        ) {
            println!("cargo:rerun-if-changed={}", path.display());
        }
    }
}

fn main() {
    println!("cargo:rerun-if-changed=../Makefile");
    watch_sources(Path::new(".."));
    let status = Command::new("make")
        .current_dir("..")
        .args(["-j4", "build/libcgm_legacy.a"])
        .status()
        .expect("Make and the C++ toolchain must be on PATH");
    assert!(status.success(), "C++ build failed");
    // Rebuild after make clean even when the Rust sources have not changed.
    println!("cargo:rerun-if-changed=../build/libcgm_legacy.a");
    let root = env::current_dir().unwrap();
    println!(
        "cargo:rustc-link-search=native={}/build",
        root.parent().unwrap().display()
    );
    println!("cargo:rustc-link-lib=static=cgm_legacy");
    match env::var("CARGO_CFG_TARGET_OS").unwrap().as_str() {
        "macos" => {
            let prefix = Command::new("brew")
                .args(["--prefix", "glew"])
                .output()
                .ok()
                .filter(|o| o.status.success())
                .map(|o| String::from_utf8(o.stdout).unwrap())
                .unwrap_or("/opt/local".into());
            println!("cargo:rustc-link-search=native={}/lib", prefix.trim());
            for lib in ["c++", "GLEW", "framework=OpenGL", "framework=GLUT"] {
                println!("cargo:rustc-link-lib={lib}");
            }
        }
        "windows" => {
            for lib in ["stdc++", "freeglut", "glu32", "opengl32", "glew32"] {
                println!("cargo:rustc-link-lib={lib}");
            }
        }
        _ => {
            for lib in ["stdc++", "glut", "GLU", "GL", "GLEW"] {
                println!("cargo:rustc-link-lib={lib}");
            }
        }
    }
}
