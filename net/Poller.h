#ifndef NET_POLLER_H
#define NET_POLLER_H

#include "base/Timestamp.h"
#include <map>
#include <vector>

namespace net
{
class Channel;
class EventLoop;

class Poller
{
public:
    Poller(EventLoop* loop) : _loop(loop) {}
    virtual ~Poller() = default;

    using ChannelList = std::vector<Channel*>;
    using ChannelMap  = std::map<int, Channel*>;

    virtual Timestamp poll(int timeoutMs, ChannelList* activeChannels) = 0;

    virtual void updateChannel(Channel* channel) = 0;
    virtual void removeChannel(Channel* channel) = 0;
    virtual bool hasChannel(Channel* channel) const;

private:
    EventLoop* _loop;
    ChannelMap _channels;
};
}

#endif // NET_POLLER_H
