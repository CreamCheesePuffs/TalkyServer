#ifndef NET_CHANNEL_H
#define NET_CHANNEL_H

// #include "base/Platform.h"
#include "base/Platform.h"
#include "base/Timestamp.h"
#include <functional>
#include <memory>

namespace net
{
class EventLoop;
class Channel
{
public:
    Channel(EventLoop* loop, socket_t sockfd);
    ~Channel();

    using EventCallback = std::function<void()>;
    using ReadEventCallback = std::function<void(Timestamp)>;

    void handleEvent(Timestamp receiveTime);

    void setReadCallback (ReadEventCallback callback)    { _readCallback  = std::move(callback); }
    void setWriteCallback(EventCallback     callback)    { _writeCallback = std::move(callback); }
    void setCloseCallback(EventCallback     callback)    { _closeCallback = std::move(callback); }
    void setErrorCallback(EventCallback     callback)    { _errorCallback = std::move(callback); }
    
    socket_t    fd() const { return _sockfd; }
    int         index() const { return _index; }
    int         events() const { return _events; }
    EventLoop*  ownerLoop() const { return _loop; }
    void        set_index(int index) { _index = index; }
    void        set_revents(int revents) { _revents = revents; }
    
    bool isNoneEvent();
    bool isReading();
    bool isWriting();

    void enableReading();
    void disableReading();
    void enableWriting();
    void disableWriting();
    void disableAll();
    void update();
    void remove();

    std::string reventsToString() const;
    std::string eventsToString() const;

private:
    static constexpr int kNoneEvent   = 0;
    static constexpr int kReadEvent   = POLLIN;
    static constexpr int kWriteEvent  = POLLOUT;

    socket_t          _sockfd;
    EventLoop*        _loop;

    int               _events;
    int               _revents;
    int               _index;

    ReadEventCallback _readCallback;
    EventCallback     _writeCallback;
    EventCallback     _closeCallback;
    EventCallback     _errorCallback;

};
} // namespace net
#endif // NET_CHANNEL_H