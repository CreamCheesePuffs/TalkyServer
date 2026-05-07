#ifndef _WIN32

#include "EpollPoller.h"
#include "Channel.h"
#include "SocketsOps.h"

using namespace net;

namespace
{
    const int kNew = -1;
    const int kAdded = 1;
    const int kDeleted = 2;
}

EpollPoller::EpollPoller(EventLoop* loop) :
    Poller(loop),
    _epollfd(::epoll_create1(EPOLL_CLOEXEC)),
    _events(kInitEventListSize) 
{
    if (_epollfd < 0)
    {
        // log
    }
}

EpollPoller::~EpollPoller()
{
    sockets::closeSocket(_epollfd);
}

Timestamp EpollPoller::poll(int timeoutMs, ChannelList *activeChannels)
{
    // log
    int eventsNum = ::epoll_wait(_epollfd, 
                                 _events.data(), 
                                 _events.size(),
                                 timeoutMs);
    int savedErrno = errno;
    Timestamp nowTime(Timestamp::now());
    if (eventsNum > 0)
    {
        // log 
        fillActiveChannels(eventsNum, activeChannels);
        if (eventsNum == _events.size())
        {
            _events.resize(_events.size() * 2);
        }
    }
    else if (eventsNum == 0)
    {
        // log
    }
    else
    {
        if (savedErrno != EINTR)
        {
            // log
        }
    }
    return nowTime;
}

void EpollPoller::fillActiveChannels(int eventsNum, ChannelList* activeChannels)
{
    // assertInLoop
    for (int i = 0; i < eventsNum; i++)
    {
        Channel* channel = (Channel*)_events[i].data.ptr;
        // int fd = channel->fd();
        // auto iter = _channels.find(fd);
        // if (iter != _channels.end() || iter->second != channel)
        // {
        //     return;
        // }
        channel->set_revents(_events[i].events);
        activeChannels->push_back(channel);
    }
}

void EpollPoller::updateChannel(Channel* channel)
{
    // assertInLoop
    int index = channel->index();
    // log
    if (index == kNew || index == kDeleted)
    {
        int fd = channel->fd();
        if (index == kNew)
        {
            if (_channels.find(fd) != _channels.end())
            {
                // LOG_ERROR("fd = %d is already in _channels", fd);
                return;
            }
            _channels[fd] = channel;
        }
        else // kDeleted
        {
            if (_channels.find(fd) == _channels.end())
            {
                return;
            }

            if (_channels[fd] != channel)
            {
                return;
            }
        }
        channel->set_index(kAdded);
        update(XEPOLL_CTL_ADD, channel);
    }
    else // kAdded
    {
        int fd = channel->fd();
        if (_channels.find(fd) == _channels.end())
        {
            return;
        }
        
        if (_channels[fd] != channel)
        {
            return;
        }

        if (index != kAdded)
        {
            return;
        }
        
        if (channel->isNoneEvent())
        {
            channel->set_index(kDeleted);
            update(XEPOLL_CTL_DEL, channel);
        }
        else
        {
            update(XEPOLL_CTL_MOD, channel);
        }
    }
}

void EpollPoller::removeChannel(Channel* channel) // ?   什么时候remove，什么时候仅更新index为kDel
{
    int index = channel->index();
    int fd = channel->fd();
    // log

    if (_channels.find(fd) == _channels.end() || _channels[fd] != channel ||
        !channel->isNoneEvent()) // ? 为什么要判断isNoneEvent()
    {
        return;
    }

    if (index != kAdded || index != kDeleted) // KDeleted ? why
    {
        return;
    }

    _channels.erase(fd);
    if (index == kAdded)
    {
        update(XEPOLL_CTL_DEL, channel);
    }

    channel->set_index(kNew);
}

bool EpollPoller::update(int operation, Channel* channel)
{
    epoll_event event{};
    event.events = channel->events();
    event.data.ptr = channel;

    int fd = channel->fd();
    if (::epoll_ctl(_epollfd, operation, fd, &event) < 0)
    {
        // log
    
        return false;
    }
    return true;
    
}

#endif // _WIN32