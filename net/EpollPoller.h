#ifndef NET_EPOLLPOLLER_H
#define NET_EPOLLPOLLER_H

#include "Poller.h"
#include "base/Timestamp.h"
#include <vector>
#include <map>
// #include <sys/epoll.h>

struct epoll_event;

namespace net
{
class EventLoop;
class EpollPoller : public Poller
{
public:
    EpollPoller(EventLoop* loop);
    ~EpollPoller() override;

    Timestamp poll(int timeoutMs, ChannelList* activeChannels) override;
    void updateChannel(Channel* channel) override;
    void removeChannel(Channel* channel) override;

private:
    static constexpr int kInitEventListSize = 16;

    using EventList  = std::vector<epoll_event>;
    // using ChannelMap = std::map<int, Channel*>;

    void fillActiveChannels(int numEvents, ChannelList* activeChannels);
    bool update(int operation, Channel* channel);

    int                      _epollfd;
    EventList                _events;
    ChannelMap               _channels;
    // EventLoop*               _loop;

};
} // namespace net

#endif // NET_EPOLLPOLLER_H