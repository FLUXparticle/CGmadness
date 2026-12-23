#include "SandboxGame.hpp"

#include "SandboxProxy.hpp"
#include "net/Client.hpp"

#include "process/Choose.hpp"
#include "process/MainProcess.hpp"
#include "screen/sandbox/ScreenSandboxLobby.hpp"
#include "screen/choose/ScreenChooseInfo.hpp"
#include "LevelLoader.hpp"
#include "utils/Callback.hpp"

#include "screen/sandbox/ScreenSandboxEnd.hpp"
#include "text/text.hpp"
#include "macros.hpp"
#include GL_H
#include <cstdio>

SandboxGame::SandboxGame() :
	mMyID(0), mInRound(false), mMaster(false), mChoosing(false), mLevelReady(false), mConnectionState(STATE_DISCONNECTED), mReason(0)
{
	gScreenSandboxLobby = new ScreenSandboxLobby(this);
	gScreenEnd = new ScreenSandboxEnd(this);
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
	mInRound = false;
	mMyID = 0;
	mLevelLoader->loadLevelByID(0);
	if (!mLevelLoader->name()[0])
		return;

	mClient = new Client(host, mPlayerName.c_str());
	mSandboxProxy = new SandboxProxy(*mClient);
	mConnectionState = mClient->isOpen() ? STATE_CONNECTING : STATE_REFUSED;
	mMaster = host && mClient->isOpen();
	mLevelReady = host;
	mLevelText = host ? mLevelLoader->name() : "";
	Main::setState(this, true);
}

void SandboxGame::resume()
{
	Game::resume();
	changeMyState(PlayerInfo::STATE_PLAYING);
}

void SandboxGame::changeMyState(PlayerInfo::PlayerState state)
{
	mStatus.changeStatusState(mMyID, mStatus.time(), state);
	if (mConnectionState == STATE_CONNECTED)
		mSandboxProxy->changeState(CGM_OTHERS, mStatus.time(), state);
}

void SandboxGame::endAllGames()
{
	if (mMaster && !mSandboxProxy->endGame(CGM_ALL))
		disconnect();
}

void SandboxGame::gotoLobby()
{
	mInRound = false;
	resetGame();
	if (mGameState == STATE_MENU)
		Main::setState(gScreenSandboxLobby, false);
	else
		Main::pushState(gScreenSandboxLobby);
	changeMyState(PlayerInfo::STATE_LOBBY);
}

void SandboxGame::leaveGame()
{
	Main::setState(gScreenEnd, false);
	changeMyState(PlayerInfo::STATE_ABORTED);
}

void SandboxGame::finishedGame()
{
	Main::pushState(gScreenEnd);
	changeMyState(PlayerInfo::STATE_FINISHED);
}

void SandboxGame::update(float interval)
{
	mClient->processMessages(this);
	if (!mInRound)
	{
		if (mGameState == STATE_MENU)
			Game::update(interval);
		return;
	}

	bool wasInPieces = sgoBall.isInPieces();
	Tick lastUpdate = mStatus.ticks();
	Game::update(interval);
	mStatus.update(interval);

	if (mGameState != STATE_RUNNING)
		return;

	if (sgoBall.isInPieces())
	{
		if (!wasInPieces)
			mSandboxProxy->explode(CGM_OTHERS);
		return;
	}

	// Resuming from the pause menu also runs the countdown.
	bool newAttempt = wasInPieces || mStatus.playerMap().at(mMyID).trys == 0;
	if (newAttempt)
	{
		mStatus.incTrys(mMyID, mStatus.time());
		mSandboxProxy->newTry(CGM_OTHERS, mStatus.session(), mStatus.time());
	}

	if (newAttempt || mStatus.ticks() > lastUpdate || sgoBall.hasHitGoal())
		mSandboxProxy->setPosition(CGM_OTHERS, mStatus.session(), mStatus.time(),
		                           sgoBall.pos(), sgoBall.velocity());

	if (sgoBall.hasHitGoal())
		finishedGame();
}

void SandboxGame::drawOtherBalls(bool names) const
{
	if (!mInRound)
		return;

	FOREACH(mStatus.ballMap(), iter)
	{
		if (iter->second.mLastTime < 0)
			continue;
		const NetworkBall& ball = iter->second.mBall;
		ball.drawGameBall();
		if (names)
			ball.drawName();
	}
}

void SandboxGame::draw() const
{
	Game::draw();
	drawOtherBalls(true);
}

void SandboxGame::drawWaterReflection() const
{
	Game::drawWaterReflection();
	drawOtherBalls(false);
}

void SandboxGame::drawBallReflection() const
{
	Game::drawBallReflection();
	drawOtherBalls(false);
}

void SandboxGame::drawHUD(float widthWindow, float heightWindow)
{
	if (mInRound)
	{
		int tenthSecond = (int) (mStatus.time() * 10.0f);
		float scale = 0.06f;
		float widthDefault = widthStrokeText("x:xx.x") * scale;

		char strTime[24];
		snprintf(strTime, sizeof(strTime), "%d:%02d.%01d", tenthSecond / 600,
		         tenthSecond / 10 % 60, tenthSecond % 10);

		glColor3f(1.0f, 1.0f, 0.0f);

		glPushMatrix();
		{
			glTranslatef((widthWindow - widthDefault) / 2.0f, (heightWindow - scale), 0.0f);
			glScalef(scale, scale, scale);

			drawStrokeThickText(strTime);
		}
		glPopMatrix();
	}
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

	mStatus.setName(id, me, name);
	mStatus.setColor(id, me, color);

	if (me)
	{
		mMyID = id;
		mConnectionState = STATE_CONNECTED;
		mMaster = id == CGM_HOST;
		if (!mMaster && !mSandboxProxy->sendStage(CGM_HOST))
			mLevelText = "Send failed";
	}
	else
	{
		// A late joiner learns our state but waits for the next resumeGame.
		const PlayerMap& players = mStatus.playerMap();
		PlayerMap::const_iterator mine = players.find(mMyID);
		if (mine != players.end())
			mSandboxProxy->changeState(id, mine->second.time, mine->second.state);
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
	if (mInRound)
		gotoLobby();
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
	if (sender != CGM_HOST || mInRound)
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
	if (sender != CGM_HOST || !mLevelReady || mInRound || session <= mStatus.session())
		return;

	mStatus.reset(session);
	mInRound = true;
	Main::popState();
}

void SandboxGame::endGame(PlayerId sender)
{
	if (sender == CGM_HOST && mInRound)
		gotoLobby();
}

// Reject invalid timestamps before using them in physics or the results screen.
static bool validTime(float time)
{
	return time >= 0 && time < 1e7f;
}

void SandboxGame::changeState(PlayerId sender, float time, uint32_t state)
{
	if (sender != mMyID && state < PlayerInfo::CNT_PLAYER_STATES && validTime(time))
		mStatus.changeStatusState(sender, time, state);
}

void SandboxGame::newTry(PlayerId sender, uint32_t session, float time)
{
	if (mInRound && validTime(time))
		mStatus.attemptNewTry(sender, session, time);
}

void SandboxGame::setPosition(PlayerId sender, uint32_t session, float time,
    const Vector3& pos, const Vector3& vel)
{
	if (mInRound && validTime(time) && pos.len() < 1e5f && vel.len() < 1e4f)
		mStatus.updatePosition(sender, session, time, pos, vel);
}

void SandboxGame::explode(PlayerId sender)
{
	if (mInRound)
		mStatus.causeExplosion(sender);
}
