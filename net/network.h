#ifndef CGM_NETWORK_H
#define CGM_NETWORK_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CgmNetwork CgmNetwork;
typedef uint32_t PlayerId;
#define CGM_ALL 0
#define CGM_HOST 1
#define CGM_OTHERS UINT32_MAX

enum { CGM_EMPTY, CGM_CONNECTED, CGM_JOINED, CGM_LEFT, CGM_MESSAGE, CGM_DISCONNECTED };
typedef struct {
    PlayerId player;
    uint32_t size;
    uint8_t data[1024]; // Joined: name without terminator. Message: opaque bytes.
} NetworkEvent;

// Use one handle per session on the game thread. The buffers stay with C++.
CgmNetwork* cgm_open(bool host, const char* name);
bool cgm_send(const CgmNetwork* network, PlayerId target, const uint8_t* data, size_t size);
int32_t cgm_receive(CgmNetwork* network, NetworkEvent* event);
void cgm_close(CgmNetwork* network);

#ifdef __cplusplus
}
#endif
#endif
