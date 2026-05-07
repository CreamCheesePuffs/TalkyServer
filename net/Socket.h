#ifndef NET_SOCKET_H
#define NET_SOCKET_H

#include "base/Platform.h"

namespace net
{
class InetAddress;

class Socket
{
public:
    Socket(socket_t sockfd) : _sockfd(sockfd) {}
    ~Socket();

    socket_t getSocket() const { return _sockfd; }
    socket_t accept(InetAddress& peeraddr);

    void bindAddress(const InetAddress& addr);
    void listen();
    void shutdownWrite();
    void shutdownRead();
    void setTcpNoDelay(bool enable = true);
    void setReuseAddr(bool enable);
    void setReusePort(bool enable);
    void setKeepAlive(bool enable);

private:
    socket_t _sockfd;
};

} // namespace net

#endif