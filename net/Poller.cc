#include "Poller.h"
#include "Channel.h"

using namespace net;

bool Poller::hasChannel(Channel* channel) const
{
    auto iter = _channels.find(channel->fd());
    return iter != _channels.end() && iter->second == channel;
}

