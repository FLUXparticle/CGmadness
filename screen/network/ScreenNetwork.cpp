#include "ScreenNetwork.hpp"

#include "hw/keyboard.hpp"
#include "utils/Callback.hpp"

#include <cstdio>

ScreenNetwork::ScreenNetwork(Screen* mainMenu) :
    mainMenu(mainMenu), serverLobby(ScreenLobby::SERVER), clientLobby(ScreenLobby::CLIENT)
{
    bServer = Button(6.0f, METHOD_CALLBACK(ScreenNetwork, clickButtonServer), "server", 's');
    addItem(&bServer);

    bClient = Button(4.0f, METHOD_CALLBACK(ScreenNetwork, clickButtonClient), "client", 'c');
    addItem(&bClient);

    bBack = Button(1.0f, METHOD_CALLBACK(ScreenNetwork, clickButtonBack), "back", KEY_ESC);
    addItem(&bBack);
}

void ScreenNetwork::clickButtonServer()
{
    Main::setState(&serverLobby, false);
}

void ScreenNetwork::clickButtonClient()
{
    Main::setState(&clientLobby, false);
}

void ScreenNetwork::clickButtonBack()
{
    // After leaving a lobby, mPrevious points to that lobby.
    Main::setState(mainMenu, false);
}

ScreenLobby::ScreenLobby(Role role) :
    role(role), server(NULL), client(NULL),
    title(0, 6, 1, false, role == SERVER ? "Server" : "Client"),
    back(1, METHOD_CALLBACK(Screen, popScreen), "back", KEY_ESC)
{
    title.position.x = -title.width / 2;
    addItem(&title);
    addItem(&status);
    addItem(&back);
}

void ScreenLobby::showStatus(const char* text)
{
    status = Label(0, 4, 0.8f, false, text);
    status.position.x = -status.width / 2;
    status.emphasize = 0;
}

void ScreenLobby::start(Process* previous, bool push)
{
    Screen::start(previous, push);
    if (role == SERVER)
        server = cgm_server_create();
    else
        client = cgm_client_create();

    lastStatus = -2;
    showStatus(server || client ? "Starting..." : "Cannot open UDP port");
}

void ScreenLobby::customUpdate(float interval)
{
    if (!server && !client)
        return;

    int value = server ? cgm_server_update(server) : cgm_client_update(client);
    if (value == lastStatus)
        return;
    lastStatus = value;

    if (value < 0)
        showStatus("Network error");
    else if (server)
    {
        std::snprintf(count, sizeof(count), "Clients: %d", value);
        showStatus(count);
    }
    else
        showStatus(value ? "Server found" : "Waiting for server...");
}

void ScreenLobby::stop()
{
    cgm_server_destroy(server);
    cgm_client_destroy(client);
    server = NULL;
    client = NULL;
}
