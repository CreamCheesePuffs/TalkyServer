#ifndef NET_ACCEPTOR_H
#define NET_ACCEPTOR_H


#include "base/Platform.h"
#include "Socket.h"
#include "Channel.h"
#include <functional>

namespace net
{
// class Socket;
// class Channel;
class EventLoop;
class InetAddress;

class Acceptor
{
public:
    using NewConnectionCallback = std::function<void(socket_t sockfd, const InetAddress&)>;

    Acceptor(EventLoop* loop, const InetAddress& listenAddr, bool reuseport);
    ~Acceptor();

    void setNewConnectionCallback(const NewConnectionCallback& cb) { _newConnectionCallback = cb; }

    bool listening() { return _listening; }
    void listen();

private:
    void handleRead();

    Socket       _acceptSocket;
    Channel      _acceptChannel;
    EventLoop*   _loop;
    bool         _listening;
    NewConnectionCallback _newConnectionCallback;

};

} // namespace net




#endif