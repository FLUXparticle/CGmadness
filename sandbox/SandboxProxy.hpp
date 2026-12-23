#ifndef SandboxProxy_hpp
#define SandboxProxy_hpp

#include "net/Network.hpp"
#include <string>

class SandboxProxy
{
public:
	explicit SandboxProxy(Network& network);
	bool sendStage(PlayerId client);
	bool loadLevel(PlayerId client, const std::string& name);
	bool resumeGame(PlayerId client, uint32_t session);

private:
	Network& mNetwork;
};

#endif
