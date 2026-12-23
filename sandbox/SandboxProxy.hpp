#ifndef SandboxProxy_hpp
#define SandboxProxy_hpp

#include "net/Network.hpp"
#include "math/Vector3.hpp"
#include <string>

class SandboxProxy
{
public:
	explicit SandboxProxy(Network& network);
	bool sendStage(PlayerId client);
	bool loadLevel(PlayerId client, const std::string& name);
	bool resumeGame(PlayerId client, uint32_t session);
	bool endGame(PlayerId client);
	bool changeState(PlayerId client, float time, uint32_t state);
	bool newTry(PlayerId client, uint32_t session, float time);
	bool setPosition(PlayerId client, uint32_t session, float time, const Vector3& pos, const Vector3& vel);
	bool explode(PlayerId client);

private:
	Network& mNetwork;
};

#endif
