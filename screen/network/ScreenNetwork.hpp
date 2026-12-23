#ifndef ScreenNetwork_hpp
#define ScreenNetwork_hpp

#include "screen/Screen.hpp"
#include "gui/Button.hpp"
#include "gui/Label.hpp"
#include "network.h"

class ScreenLobby : public Screen
{
public:
    enum Role { SERVER, CLIENT };
    explicit ScreenLobby(Role role);
    void start(Process* previous, bool push);
    void customUpdate(float interval);
    void stop();

private:
    Role role;
    BeaconServer* server;
    BeaconClient* client;
    Label title, status;
    Button back;
    int lastStatus;
    char count[32];

    void showStatus(const char* text);
};

class ScreenNetwork : public Screen
{
public:
    explicit ScreenNetwork(Screen* mainMenu);

private:
    Screen* mainMenu;
    ScreenLobby serverLobby, clientLobby;
    Button bServer, bClient, bBack;

    void clickButtonServer();
    void clickButtonClient();
    void clickButtonBack();
};

#endif
