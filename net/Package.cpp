#include "Package.hpp"

Package::Package(PlayerId sender, const ByteArray& data) :
	mSender(sender), mData(data)
{
}
