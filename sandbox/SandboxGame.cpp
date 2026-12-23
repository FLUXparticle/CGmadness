#include "SandboxGame.hpp"

#include "SandboxProxy.hpp"
#include "net/Client.hpp"

#include "process/Choose.hpp"
#include "process/MainProcess.hpp"
#include "screen/sandbox/ScreenSandboxLobby.hpp"
#include "screen/choose/ScreenChooseInfo.hpp"
#include "LevelLoader.hpp"
#include "utils/Callback.hpp"

#include <sstream>

SandboxGame::SandboxGame() :
	mMaster(false), mChoosing(false), mLevelReady(false), mConnectionState(STATE_DISCONNECTED), mReason(0)
{
	gScreenSandboxLobby = new ScreenSandboxLobby(this);
	gScreenChooseInfo = new ScreenChooseInfo(METHOD_CALLBACK(SandboxGame, levelChosen));
	gScreenChooseInfo->setBack(METHOD_CALLBACK(SandboxGame, disconnect));
	mChoose = new Choose(gScreenChooseInfo);
}

SandboxGame::~SandboxGame()
{
}

void SandboxGame::start(Process* previous, bool push)
{
	mChoosing = false;
	Game::start(previous, push);
	Main::pushState(gScreenSandboxLobby);
}

void SandboxGame::stop()
{
	Game::stop();

	// This branch has stop() without the old 'next' argument.
	// Keep the TCP client alive only when switching to mChoose.
	if (!mChoosing)
		closeClient();
}

void SandboxGame::closeClient()
{
	mSandboxProxy = NULL;
	mClient = NULL;
	mLevelLoader->loadLevelByID(-1);
}

void SandboxGame::setPlayerName(const std::string& name)
{
	mPlayerName = name;
}

void SandboxGame::chooseLevel()
{
	mChoosing = true;
	Main::setState(mChoose, true);
}

void SandboxGame::levelChosen()
{
	mLevelText = mLevelLoader->name();
	Main::setState(this, true);
	if (!mSandboxProxy->loadLevel(CGM_OTHERS, mLevelText))
		mLevelText = "Send failed";
}

void SandboxGame::startAllGames()
{
	if (mConnectionState == STATE_CONNECTED && !mSandboxProxy->resumeGame(CGM_ALL, mStatus.nextSession()))
		mLevelText = "Send failed";
}

void SandboxGame::disconnect()
{
	// Back in the old level chooser also returned to the main menu.
	// SandboxGame has already stopped in that case.
	if (mChoosing)
	{
		mChoosing = false;
		closeClient();
	}
	Singleton<MainProcess> main;
	Main::setState(main, true);
}

void SandboxGame::startServer()
{
	// Rust starts the server and connects its local player via localhost.
	startClient(true);
}

void SandboxGame::startClient()
{
	startClient(false);
}

void SandboxGame::startClient(bool host)
{
	mStatus.clear();
	mLevelLoader->loadLevelByID(0);
	if (!mLevelLoader->name()[0])
		return;

	mClient = new Client(host, mPlayerName.c_str());
	mSandboxProxy = new SandboxProxy(*mClient);
	mConnectionState = mClient->isOpen() ? STATE_CONNECTING : STATE_REFUSED;
	mMaster = false;
	mLevelReady = host;
	mLevelText = host ? mLevelLoader->name() : "";
	Main::setState(this, true);
}

void SandboxGame::update(float interval)
{
	mClient->processMessages(this);
	Game::update(interval);
}

void SandboxGame::newUser(PlayerId id, bool me, const char* name)
{
	// Preserve the old color sequence with consecutive IDs starting at 1.
	int number = (id - 1) & 0x7fff;
	int base = number % 6 + 1;
	int depth = number / 6;
	int scale = 0;
	for (int x = depth; x; x >>= 1)
		++scale;
	int one = 1 << scale;
	int frac = (one - 1) ^ ((depth << 1) ^ one);
	float f = (float)frac / one;
	Color3 color(f * (base & 1), f * ((base >> 1) & 1), f * ((base >> 2) & 1));

	mStatus.setName(id, name);
	mStatus.setColor(id, color);

	if (me)
	{
		mConnectionState = STATE_CONNECTED;
		mMaster = id == CGM_HOST;
		if (!mMaster && !mSandboxProxy->sendStage(CGM_HOST))
			mLevelText = "Send failed";
	}
}

void SandboxGame::userDisconnected(PlayerId id)
{
	mStatus.erase(id);
}

void SandboxGame::serverDisconnected()
{
	mConnectionState = STATE_DISCONNECTED;
	mMaster = false;
	mStatus.clear();
	mLevelText.clear();
}

void SandboxGame::sendStage(PlayerId sender)
{
	if (mMaster && !mSandboxProxy->loadLevel(sender, mLevelLoader->name()))
		mLevelText = "Send failed";
}

void SandboxGame::loadLevel(PlayerId sender, const std::string& name)
{
	if (sender != CGM_HOST)
		return;

	int id = mLevelLoader->getIdByName(name.c_str());
	if (id < 0)
	{
		mLevelReady = false;
		mLevelText = "Level missing";
		return;
	}

	Game::stop();
	mLevelLoader->loadLevelByID(id);
	if (!mLevelLoader->name()[0])
		mLevelLoader->loadLevelByID(0);
	Game::start(NULL, false);
	mLevelReady = name == mLevelLoader->name();
	mLevelText = mLevelReady ? name : "Level missing";
}

void SandboxGame::resumeGame(PlayerId sender, uint32_t session)
{
	if (sender != CGM_HOST || !mLevelReady)
		return;

	// Protocol test only. Do not start the single-player simulation.
	std::ostringstream text;
	text << "Start " << session << " - " << mLevelLoader->name();
	mLevelText = text.str();
}
