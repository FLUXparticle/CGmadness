#include "SandboxProxy.hpp"
#include "SandboxProtocol.hpp"
#include <cstring>

// Four-byte words in network byte order, including the bits of each float.
static void putInt(ByteArray& data, uint32_t value)
{
	data.push_back(uint8_t(value >> 24));
	data.push_back(uint8_t(value >> 16));
	data.push_back(uint8_t(value >> 8));
	data.push_back(uint8_t(value));
}

static void putFloat(ByteArray& data, float value)
{
	uint32_t bits;
	static_assert(sizeof(bits) == sizeof(value), "32-bit float required");
	std::memcpy(&bits, &value, sizeof(bits));
	putInt(data, bits);
}

static void putVector(ByteArray& data, const Vector3& v)
{
	putFloat(data, v.x);
	putFloat(data, v.y);
	putFloat(data, v.z);
}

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
	putInt(data, session);
	return mNetwork.send(data, client);
}

bool SandboxProxy::endGame(PlayerId client)
{
	return mNetwork.send(ByteArray(1, END_GAME), client);
}

bool SandboxProxy::changeState(PlayerId client, float time, uint32_t state)
{
	ByteArray data(1, CHANGE_STATE);
	putFloat(data, time);
	putInt(data, state);
	return mNetwork.send(data, client);
}

bool SandboxProxy::newTry(PlayerId client, uint32_t session, float time)
{
	ByteArray data(1, NEW_TRY);
	putInt(data, session);
	putFloat(data, time);
	return mNetwork.send(data, client);
}

bool SandboxProxy::setPosition(PlayerId client, uint32_t session, float time,
    const Vector3& pos, const Vector3& vel)
{
	ByteArray data(1, SET_POSITION);
	putInt(data, session);
	putFloat(data, time);
	putVector(data, pos);
	putVector(data, vel);
	return mNetwork.send(data, client);
}

bool SandboxProxy::explode(PlayerId client)
{
	return mNetwork.send(ByteArray(1, EXPLODE), client);
}
