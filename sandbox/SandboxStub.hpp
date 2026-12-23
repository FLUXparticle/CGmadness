#ifndef SandboxStub_hpp
#define SandboxStub_hpp

#include "net/MessageDispatcher.hpp"
#include <string>

class SandboxStub : public MessageDispatcher
{
public:
	void package(const Package& package);

private:
	virtual void sendStage(PlayerId sender) = 0;
	virtual void loadLevel(PlayerId sender, const std::string& name) = 0;
	virtual void resumeGame(PlayerId sender, uint32_t session) = 0;
};

#endif
