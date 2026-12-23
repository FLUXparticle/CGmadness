#include "SandboxStub.hpp"
#include "SandboxProtocol.hpp"

#include <algorithm>
#include <cstring>

static uint32_t getInt(const uint8_t* p)
{
	return (uint32_t(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

static float getFloat(const uint8_t* p)
{
	uint32_t bits = getInt(p);
	float value;
	std::memcpy(&value, &bits, sizeof(value));
	return value;
}

static Vector3 getVector(const uint8_t* p)
{
	return Vector3(getFloat(p), getFloat(p + 4), getFloat(p + 8));
}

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
			resumeGame(package.sender(), getInt(&data[1]));
		break;
	case END_GAME:
		if (data.size() == 1)
			endGame(package.sender());
		break;
	case CHANGE_STATE:
		if (data.size() == 9)
			changeState(package.sender(), getFloat(&data[1]), getInt(&data[5]));
		break;
	case NEW_TRY:
		if (data.size() == 9)
			newTry(package.sender(), getInt(&data[1]), getFloat(&data[5]));
		break;
	case SET_POSITION:
		if (data.size() == 33)
			setPosition(package.sender(), getInt(&data[1]), getFloat(&data[5]),
			            getVector(&data[9]), getVector(&data[21]));
		break;
	case EXPLODE:
		if (data.size() == 1)
			explode(package.sender());
		break;
	}
}
