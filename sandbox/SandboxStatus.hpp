#ifndef SandboxStatus_hpp
#define SandboxStatus_hpp

#include "PlayerInfo.hpp"

class SandboxStatus
{
public:
	SandboxStatus();
	void setName(PlayerId id, const std::string& name);
	void setColor(PlayerId id, const Color3& color);
	void erase(PlayerId id);
	void clear();
	uint32_t nextSession();
	const PlayerMap& playerMap() const { return mPlayerMap; }

private:
	uint32_t mSession;
	PlayerMap mPlayerMap;
};

#endif
