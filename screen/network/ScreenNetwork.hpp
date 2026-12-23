#ifndef ScreenNetwork_hpp
#define ScreenNetwork_hpp

#include "screen/choose/ScreenChooseInfo.hpp"
#include "gui/Label.hpp"
#include "Sandbox.hpp"
#include <map>

class LobbyChooser : public ScreenChooseInfo
{
public:
    LobbyChooser(const Caller& choose, const Caller& cancel);
    void select(int id);
    void draw() const;
};

class ScreenLobby : public Screen, public SandboxStub
{
public:
    ScreenLobby(Screen* menu, bool host);
    void open(const char* name);
    void start(Process* previous, bool push);
    void customUpdate(float interval);
    void stop();

private:
    Screen* menu;
    Network* network;
    bool host, choosing, connected;
    uint32_t session;
    std::map<PlayerId, std::string> players;
    std::string level, statusText, playerText;
    Label title, status, roster;
    Button change, play, back;
    Singleton<LevelLoader> loader;
    LobbyChooser chooser;

    void showStatus(const std::string& text);
    void showPlayers();
    void changeLevel();
    void confirm();
    void cancel();
    void startGame();
    void leave();

    void sendStage(PlayerId sender);
    void loadLevel(const std::string& name);
    void resumeGame(uint32_t session);
};

class ScreenNetwork : public Screen
{
public:
    explicit ScreenNetwork(Screen* mainMenu);
    void update(float interval);

private:
    Screen* mainMenu;
    ScreenLobby serverLobby, clientLobby;
    Button bServer, bClient, bName, bBack;
    bool editing;
    Label nameLabel;
    std::string name, draft, caption;

    void clickButtonServer();
    void clickButtonClient();
    void clickButtonBack();
    void editName();
    void showName();
};

#endif
