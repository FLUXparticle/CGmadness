#include "SandboxStub.hpp"
#include "SandboxProtocol.hpp"

#include <algorithm>

void SandboxStub::package(const Package& package)
{
	const ByteArray& data = package.data();
	if (data.empty())
		return;

	switch (data[0])
	{
	case SEND_STAGE:
		if (data.size() == 1)
			sendStage(package.sender());
		break;
	case LOAD_LEVEL:
		if (data.size() > 1 && data.size() <= 256 &&
		    std::find(data.begin() + 1, data.end(), 0) == data.end())
			loadLevel(package.sender(), std::string(data.begin() + 1, data.end()));
		break;
	case RESUME_GAME:
		if (data.size() == 5)
			resumeGame(package.sender(), (uint32_t(data[1]) << 24) |
			           (data[2] << 16) | (data[3] << 8) | data[4]);
		break;
	}
}
