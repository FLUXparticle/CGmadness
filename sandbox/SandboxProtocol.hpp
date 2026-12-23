#ifndef SandboxProtocol_hpp
#define SandboxProtocol_hpp

// Zero-based positions in Sandbox.idl. Rust supplies the master ID (slot 0).
enum { SEND_STAGE = 1, LOAD_LEVEL = 2, RESUME_GAME = 3 };

#endif
