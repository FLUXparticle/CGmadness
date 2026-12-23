#include "Client.hpp"

#include <string>

Client::Client(bool host, const char* clientName) :
	mClient(cgm_open(host, clientName)), mMyID(0)
{
}

Client::~Client()
{
	cgm_close(mClient);
}

bool Client::send(const ByteArray& package, PlayerId user)
{
	return mClient && !package.empty() && cgm_send(mClient, user, &package[0], package.size());
}

void Client::processMessages(MessageDispatcher* dispatcher)
{
	// Limit work per frame. The Rust thread continues while C++ draws the menu.
	NetworkEvent message = {};
	for (int i = 0; mClient && i < 32; ++i)
	{
		switch (cgm_receive(mClient, &message))
		{
		case CGM_CONNECTED:
			mMyID = message.player;
			break;
		case CGM_JOINED:
		{
			std::string name(message.data, message.data + message.size);
			dispatcher->newUser(message.player, message.player == mMyID, name.c_str());
			break;
		}
		case CGM_LEFT:
			dispatcher->userDisconnected(message.player);
			break;
		case CGM_MESSAGE:
		{
			ByteArray data(message.data, message.data + message.size);
			Package package(message.player, data);
			dispatcher->package(package);
			break;
		}
		case CGM_DISCONNECTED:
			dispatcher->serverDisconnected();
			return;
		default:
			return;
		}
	}
}
