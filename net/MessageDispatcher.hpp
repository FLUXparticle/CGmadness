#ifndef MessageDispatcher_hpp
#define MessageDispatcher_hpp

#include "Package.hpp"

class MessageDispatcher
{
public:
	virtual ~MessageDispatcher();
	virtual void newUser(PlayerId id, bool me, const char* name) = 0;
	virtual void userDisconnected(PlayerId id) = 0;
	virtual void serverDisconnected() = 0;
	virtual void package(const Package& package) = 0;
};

#endif
