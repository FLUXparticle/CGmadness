#ifndef Network_hpp
#define Network_hpp

#include "Package.hpp"

class Network
{
public:
	virtual ~Network();
	virtual bool send(const ByteArray& package, PlayerId user) = 0;
};

#endif
