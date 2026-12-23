#ifndef CGM_SANDBOX_HPP
#define CGM_SANDBOX_HPP

#include "network.h"
#include <string>

// Lobby subset of sandbox_complete/sandbox/Sandbox.idl, in its original order.
// The transport supplies the host ID, so method 0 (setMasterUser) is unused.
class SandboxProxy
{
public:
    explicit SandboxProxy(Network* network) : network(network) {}
    bool sendStage() const;
    bool loadLevel(PlayerId target, const std::string& name) const;
    bool resumeGame(uint32_t session) const;

private:
    Network* network;
};

class SandboxStub
{
public:
    virtual ~SandboxStub() {}
    void package(const NetworkEvent& event);

private:
    virtual void sendStage(PlayerId sender) = 0;
    virtual void loadLevel(const std::string& name) = 0;
    virtual void resumeGame(uint32_t session) = 0;
};

#endif
