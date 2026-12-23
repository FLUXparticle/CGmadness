#include "ScreenNetwork.hpp"

#include "hw/keyboard.hpp"
#include "process/Editor.hpp"
#include "utils/Callback.hpp"

#include <sstream>

static void center(Label& label, float y, const char* text, float size = 0.7f)
{
    label = Label(0, y, size, false, text);
    label.position.x = -label.width / 2;
    label.emphasize = 0;
}

ScreenNetwork::ScreenNetwork(Screen* mainMenu) :
    mainMenu(mainMenu), serverLobby(this, true), clientLobby(this, false),
    bServer(5, METHOD_CALLBACK(ScreenNetwork, clickButtonServer), "server", 's'),
    bClient(4, METHOD_CALLBACK(ScreenNetwork, clickButtonClient), "client", 'c'),
    bName(3, METHOD_CALLBACK(ScreenNetwork, editName), "name", 'n'),
    bBack(1, METHOD_CALLBACK(ScreenNetwork, clickButtonBack), "back", KEY_ESC),
    editing(false), name("Player")
{
    showName();
    addItem(&nameLabel);
    addItem(&bServer);
    addItem(&bClient);
    addItem(&bName);
    addItem(&bBack);
}

void ScreenNetwork::showName()
{
    caption = editing ? "Name: " + draft + "_" : "Name: " + name;
    center(nameLabel, 6.5f, caption.c_str());
}

void ScreenNetwork::editName()
{
    editing = true;
    draft.clear();
    showName();
}

void ScreenNetwork::update(float interval)
{
    if (!editing)
    {
        Screen::update(interval);
        return;
    }
    unsigned char ch = getLastChar();
    if (!wasKeyPressed(ch))
        return;
    if (ch == KEY_ENTER || ch == KEY_ESC)
    {
        if (ch == KEY_ENTER && !draft.empty())
            name = draft;
        editing = false;
    }
    else if (ch == KEY_DELETE || ch == '\b')
    {
        if (!draft.empty())
            draft.erase(draft.size() - 1);
    }
    else if (draft.size() < 16 && ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
             (ch >= '0' && ch <= '9') || (ch == ' ' && !draft.empty())))
        draft += ch;
    showName();
}

void ScreenNetwork::clickButtonServer() { serverLobby.open(name.c_str()); }
void ScreenNetwork::clickButtonClient() { clientLobby.open(name.c_str()); }
void ScreenNetwork::clickButtonBack() { Main::setState(mainMenu, false); }

// Keep the main menu's background process and the TCP session alive during preview.
LobbyChooser::LobbyChooser(const Caller& choose, const Caller& cancel) : ScreenChooseInfo(choose)
{
    bBack.mClick = cancel;
}

void LobbyChooser::select(int id)
{
    gseLevel.value = id;
    Main::setState(this, false);
}

void LobbyChooser::draw() const
{
    drawEditorField();
    ScreenChooseInfo::draw();
}

ScreenLobby::ScreenLobby(Screen* menu, bool host) :
    menu(menu), network(NULL), host(host), choosing(false), connected(false), session(0),
    change(3, METHOD_CALLBACK(ScreenLobby, changeLevel), "change level", 'c'),
    play(2, METHOD_CALLBACK(ScreenLobby, startGame), "start", 's'),
    back(1, METHOD_CALLBACK(ScreenLobby, leave), "disconnect", KEY_ESC),
    chooser(METHOD_CALLBACK(ScreenLobby, confirm), METHOD_CALLBACK(ScreenLobby, cancel))
{
    center(title, 6.5f, host ? "Server" : "Client", 1);
    addItem(&title);
    addItem(&status);
    addItem(&roster);
    if (host)
    {
        addItem(&change);
        addItem(&play);
    }
    addItem(&back);
}

void ScreenLobby::open(const char* name)
{
    players.clear();
    level.clear();
    session = 0;
    connected = false;
    network = cgm_open(host, name);
    showPlayers();
    showStatus(!network ? "Network error" : host ? "Starting..." : "Waiting for server...");
    if (host && network)
    {
        loader->loadLevelByID(0);
        level = loader->name();
    }
    Main::setState(this, false);
}

void ScreenLobby::start(Process* previous, bool push)
{
    Screen::start(previous, push);
    choosing = false;
}

void ScreenLobby::stop()
{
    if (!choosing)
    {
        cgm_close(network);
        network = NULL;
        loader->loadLevelByID(-1);
    }
}

void ScreenLobby::leave() { Main::setState(menu, false); }

void ScreenLobby::showStatus(const std::string& text)
{
    statusText = text;
    center(status, 5.4f, statusText.c_str());
}

void ScreenLobby::showPlayers()
{
    std::ostringstream line;
    line << "Players: " << players.size();
    for (std::map<PlayerId, std::string>::const_iterator i = players.begin(); i != players.end(); ++i)
        line << "  " << i->second << (i->first == CGM_HOST ? "*" : "");
    playerText = line.str();
    center(roster, 4.3f, playerText.c_str(), 0.6f);
}

void ScreenLobby::customUpdate(float)
{
    if (!network)
        return;
    NetworkEvent event = {};
    for (int i = 0; i < 32; ++i)
    {
        switch (cgm_receive(network, &event))
        {
        case CGM_CONNECTED:
            connected = true;
            if (host)
                showStatus(level.empty() ? "Level missing" : "Level: " + level);
            else
                showStatus(SandboxProxy(network).sendStage() ? "Connected" : "Send failed");
            break;
        case CGM_JOINED:
            players[event.player].assign(reinterpret_cast<const char*>(event.data), event.size);
            showPlayers();
            break;
        case CGM_LEFT:
            players.erase(event.player);
            showPlayers();
            break;
        case CGM_MESSAGE:
            package(event);
            break;
        case CGM_DISCONNECTED:
            connected = false;
            players.clear();
            showPlayers();
            showStatus("Disconnected");
            return;
        default:
            return;
        }
    }
}

void ScreenLobby::changeLevel()
{
    if (!connected || loader->maxID() < 0)
        return;
    choosing = true;
    chooser.select(level.empty() ? 0 : loader->getIdByName(level.c_str()));
}

void ScreenLobby::confirm()
{
    level = loader->name();
    if (level.empty() || !SandboxProxy(network).loadLevel(CGM_OTHERS, level))
        showStatus("Cannot share level");
    else
        showStatus("Level: " + level);
    Main::setState(this, false);
}

void ScreenLobby::cancel()
{
    loader->loadLevelByID(loader->getIdByName(level.c_str()));
    Main::setState(this, false);
}

void ScreenLobby::startGame()
{
    if (connected && !level.empty() && !SandboxProxy(network).resumeGame(++session))
        showStatus("Send failed");
}

void ScreenLobby::sendStage(PlayerId sender)
{
    if (host && !level.empty() && !SandboxProxy(network).loadLevel(sender, level))
        showStatus("Send failed");
}

void ScreenLobby::loadLevel(const std::string& name)
{
    const int id = loader->getIdByName(name.c_str());
    loader->loadLevelByID(id);
    level = loader->name();
    showStatus(level.empty() ? "Level missing" : "Level: " + level);
}

void ScreenLobby::resumeGame(uint32_t round)
{
    // Protocol test only. The game simulation will take over here later.
    std::ostringstream text;
    text << "Start " << round << " - " << level;
    showStatus(level.empty() ? "Level missing" : text.str());
}
