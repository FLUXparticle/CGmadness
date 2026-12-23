#include "Sandbox.hpp"
#include <cstring>

enum { SEND_STAGE = 1, LOAD_LEVEL = 2, RESUME_GAME = 3 };

bool SandboxProxy::sendStage() const
{
    const uint8_t request[] = { SEND_STAGE };
    return cgm_send(network, CGM_HOST, request, sizeof(request));
}

bool SandboxProxy::loadLevel(PlayerId target, const std::string& name) const
{
    std::string packet(1, LOAD_LEVEL);
    packet += name;
    return cgm_send(network, target, reinterpret_cast<const uint8_t*>(packet.data()), packet.size());
}

bool SandboxProxy::resumeGame(uint32_t session) const
{
    const uint8_t packet[] = { RESUME_GAME, uint8_t(session >> 24), uint8_t(session >> 16),
                               uint8_t(session >> 8), uint8_t(session) };
    return cgm_send(network, CGM_ALL, packet, sizeof(packet));
}

void SandboxStub::package(const NetworkEvent& event)
{
    const uint8_t* data = event.data;
    if (event.size == 0 || event.size > sizeof(event.data))
        return;

    if (data[0] == SEND_STAGE && event.size == 1)
        sendStage(event.player);

    // Only the host can choose the level and start a round.
    if (event.player != CGM_HOST)
        return;

    if (data[0] == LOAD_LEVEL && event.size > 1 && event.size <= 256 &&
        !std::memchr(data + 1, 0, event.size - 1))
        loadLevel(std::string(reinterpret_cast<const char*>(data + 1), event.size - 1));

    if (data[0] == RESUME_GAME && event.size == 5)
        resumeGame((uint32_t(data[1]) << 24) | (data[2] << 16) | (data[3] << 8) | data[4]);
}
