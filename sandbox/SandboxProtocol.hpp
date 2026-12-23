#ifndef SandboxProtocol_hpp
#define SandboxProtocol_hpp

// Zero-based positions in Sandbox.idl. Rust supplies the master ID (slot 0).
enum {
	SEND_STAGE = 1, LOAD_LEVEL, RESUME_GAME, END_GAME,
	CHANGE_STATE, NEW_TRY, SET_POSITION, EXPLODE
};

#endif
