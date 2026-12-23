#ifndef Client_hpp
#define Client_hpp

#include "Network.hpp"
#include "MessageDispatcher.hpp"

class Client : public Network
{
public:
	Client(bool host, const char* clientName);
	virtual ~Client();

	bool isOpen() const { return mClient != NULL; }
	void processMessages(MessageDispatcher* dispatcher);
	bool send(const ByteArray& package, PlayerId user);

private:
	Client(const Client&);
	Client& operator=(const Client&);

	CgmNetwork* mClient;
	PlayerId mMyID;
};

#endif
