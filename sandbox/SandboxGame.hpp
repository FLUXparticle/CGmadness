#ifndef SandboxGame_hpp
#define SandboxGame_hpp

#include "process/Game.hpp"
#include "SandboxStub.hpp"
#include "SandboxStatus.hpp"
#include "utils/Singleton.hpp"

class SandboxGame : public Game, public SandboxStub
{
public:
	SandboxGame();
	virtual ~SandboxGame();

	void start(Process* previous, bool push);
	void stop();
	void update(float interval);

	void setPlayerName(const std::string& name);
	void chooseLevel();
	void levelChosen();
	void startAllGames();
	void disconnect();

	void startServer();
	void startClient();

	const std::string& playerName() const { return mPlayerName; }
	const PlayerMap& playerMap() const { return mStatus.playerMap(); }
	const bool& master() const { return mMaster; }
	const ConnectionState& connectionState() const { return mConnectionState; }
	const int& reason() const { return mReason; }
	const std::string& levelText() const { return mLevelText; }

	void newUser(PlayerId id, bool me, const char* name);
	void userDisconnected(PlayerId id);
	void serverDisconnected();

private:
	void startClient(bool host);
	void closeClient();
	void sendStage(PlayerId sender);
	void loadLevel(PlayerId sender, const std::string& name);
	void resumeGame(PlayerId sender, uint32_t session);

	SmartPointer<class Client> mClient;
	SmartPointer<class SandboxProxy> mSandboxProxy;
	SmartPointer<class ScreenSandboxLobby> gScreenSandboxLobby;
	SmartPointer<class ScreenChooseInfo> gScreenChooseInfo;
	SmartPointer<class Choose> mChoose;
	Singleton<class LevelLoader> mLevelLoader;

	std::string mPlayerName;
	std::string mLevelText;
	SandboxStatus mStatus;
	bool mMaster;
	bool mChoosing;
	bool mLevelReady;
	ConnectionState mConnectionState;
	int mReason;
};

#endif
