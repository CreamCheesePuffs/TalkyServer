#include "Channel.h"
#include "EventLoop.h"
#include "base/AsyncLog.h"
#include <sstream>

using namespace net;

Channel::Channel(EventLoop* loop, socket_t sockfd) :
    _sockfd(sockfd),
    _loop(loop),
    _events(kNoneEvent),
    _revents(kNoneEvent),
    _index(-1)
{
    LOGI("[Channel] ctor this=%p fd=%d loop=%p", this, _sockfd, _loop);
}

Channel::~Channel()
{
    LOGI("[Channel] dtor this=%p fd=%d", this, _sockfd);
}

void Channel::enableReading()
{
    LOGI("[Channel] enableReading fd=%d", _sockfd);
    _events |= kReadEvent;
    update();
}

void Channel::disableReading()
{
    LOGI("[Channel] disableReading fd=%d", _sockfd);
    _events &= ~kReadEvent;
    update();
}

void Channel::enableWriting()
{
    LOGI("[Channel] enableWriting fd=%d", _sockfd);
    _events |= kWriteEvent;
    update();
}

void Channel::disableWriting()
{
    LOGI("[Channel] disableWriting fd=%d", _sockfd);
    _events &= ~kWriteEvent;
    update();
}

void Channel::disableAll()
{
    LOGI("[Channel] disableAll fd=%d", _sockfd);
    _events = kNoneEvent;
    update();
}

bool Channel::isNoneEvent()
{
    return _events == kNoneEvent;
}

bool Channel::isReading()
{
    return _events & kReadEvent;
}

bool Channel::isWriting()
{
    return _events & kWriteEvent;
}

void Channel::remove()
{
    LOGI("[Channel] remove fd=%d noneEvent=%d", _sockfd, isNoneEvent() ? 1 : 0);
    if (isNoneEvent())
    {
        return;
    }
    _loop->removeChannel(this);
}

void Channel::update()
{
    LOGI("[Channel] update fd=%d events=%s", _sockfd, eventsToString().c_str());
    return _loop->updateChannel(this);
}

void Channel::handleEvent(Timestamp receiveTime)
{
    LOGI("[Channel] handleEvent fd=%d revents=%s ts=%lld",
         _sockfd,
         reventsToString().c_str(),
         static_cast<long long>(receiveTime.microSecondsSinceEpoch()));
    // 1. 首先检查关闭（但要排除有数据的情况）
    if (_revents & POLLHUP && !(_revents & POLLIN))
    {
        // log 
        if (_closeCallback)
        {
            _closeCallback();
        }
    }

    // 2. 检查错误
    if (_revents & (POLLERR | POLLNVAL))
    {
        // log
        if (_errorCallback)
        {
            _errorCallback();
        }
    }

    if (_revents & (POLLIN | POLLPRI | POLLRDHUP)) // 读取完后，下次 poll 会返回只有 HUP，然后关闭
    {
        if (_readCallback)
        {
            _readCallback(receiveTime);
        }
    }

    if (_revents & XPOLLOUT)
    {
        if (_writeCallback)
        {
            _writeCallback();
        }
    }
}

std::string Channel::reventsToString() const
{
    std::ostringstream oss;
    oss << _sockfd << ": ";
    if (_revents & XPOLLIN)
        oss << "IN ";
    if (_revents & XPOLLPRI)
        oss << "PRI ";
    if (_revents & XPOLLOUT)
        oss << "OUT ";
    if (_revents & XPOLLHUP)
        oss << "HUP ";
    if (_revents & XPOLLRDHUP)
        oss << "RDHUP ";
    if (_revents & XPOLLERR)
        oss << "ERR ";
    if (_revents & XPOLLNVAL)
        oss << "NVAL ";

    return oss.str();
}

std::string Channel::eventsToString() const
{
    std::ostringstream oss;
    oss << _sockfd << ": ";
    if (_events & XPOLLIN)
        oss << "IN ";
    if (_events & XPOLLPRI)
        oss << "PRI ";
    if (_events & XPOLLOUT)
        oss << "OUT ";
    return oss.str();
}
