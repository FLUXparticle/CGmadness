#include "SandboxProxy.hpp"
#include "SandboxProtocol.hpp"

SandboxProxy::SandboxProxy(Network& network) :
	mNetwork(network)
{
}

bool SandboxProxy::sendStage(PlayerId client)
{
	return mNetwork.send(ByteArray(1, SEND_STAGE), client);
}

bool SandboxProxy::loadLevel(PlayerId client, const std::string& name)
{
	ByteArray data(1, LOAD_LEVEL);
	data.insert(data.end(), name.begin(), name.end());
	return mNetwork.send(data, client);
}

bool SandboxProxy::resumeGame(PlayerId client, uint32_t session)
{
	ByteArray data(1, RESUME_GAME);
	data.push_back(uint8_t(session >> 24));
	data.push_back(uint8_t(session >> 16));
	data.push_back(uint8_t(session >> 8));
	data.push_back(uint8_t(session));
	return mNetwork.send(data, client);
}
