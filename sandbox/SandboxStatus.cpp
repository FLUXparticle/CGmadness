#include "SandboxStatus.hpp"

SandboxStatus::SandboxStatus() : mSession(0)
{
}

void SandboxStatus::setName(PlayerId id, const std::string& name)
{
	mPlayerMap[id].name = name;
}

void SandboxStatus::setColor(PlayerId id, const Color3& color)
{
	mPlayerMap[id].color = color;
}

void SandboxStatus::erase(PlayerId id)
{
	mPlayerMap.erase(id);
}

void SandboxStatus::clear()
{
	mPlayerMap.clear();
	mSession = 0;
}

uint32_t SandboxStatus::nextSession()
{
	return ++mSession;
}
