#ifndef SandboxStub_hpp
#define SandboxStub_hpp

#include "net/MessageDispatcher.hpp"
#include "math/Vector3.hpp"
#include <string>

class SandboxStub : public MessageDispatcher
{
public:
	void package(const Package& package);

private:
	virtual void sendStage(PlayerId sender) = 0;
	virtual void loadLevel(PlayerId sender, const std::string& name) = 0;
	virtual void resumeGame(PlayerId sender, uint32_t session) = 0;
	virtual void endGame(PlayerId sender) = 0;
	virtual void changeState(PlayerId sender, float time, uint32_t state) = 0;
	virtual void newTry(PlayerId sender, uint32_t session, float time) = 0;
	virtual void setPosition(PlayerId sender, uint32_t session, float time, const Vector3& pos, const Vector3& vel) = 0;
	virtual void explode(PlayerId sender) = 0;
};

#endif
