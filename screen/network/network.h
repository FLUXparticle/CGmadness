#ifndef CGM_NETWORK_H
#define CGM_NETWORK_H

#ifdef __cplusplus
extern "C" {
#endif

// Rust owns the layout. Use a valid handle on one thread and destroy it once.
// Creation returns NULL on failure. Destroy also accepts NULL.
typedef struct BeaconServer BeaconServer;
typedef struct BeaconClient BeaconClient;

BeaconServer* cgm_server_create(void);
int cgm_server_update(BeaconServer* server); // active clients, or -1 on error
void cgm_server_destroy(BeaconServer* server);

BeaconClient* cgm_client_create(void);
int cgm_client_update(BeaconClient* client); // 0 waiting, 1 found, -1 on error
void cgm_client_destroy(BeaconClient* client);

#ifdef __cplusplus
}
#endif
#endif
