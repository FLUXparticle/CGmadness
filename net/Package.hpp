#ifndef Package_hpp
#define Package_hpp

#include "network.h"
#include <vector>

typedef std::vector<uint8_t> ByteArray;

class Package
{
public:
	Package(PlayerId sender, const ByteArray& data);
	PlayerId sender() const { return mSender; }
	const ByteArray& data() const { return mData; }

private:
	PlayerId mSender;
	ByteArray mData;
};

#endif
