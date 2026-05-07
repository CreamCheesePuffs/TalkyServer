#include "Socket.h"
#include "InetAddress.h"
#include "SocketsOps.h"

using namespace net;

Socket::~Socket()
{
    sockets::closeSocket(_sockfd);
}

void Socket::bindAddress(const InetAddress& addr)
{
    sockets::bindOrDie(_sockfd, addr.getSockAddrInet());
}

void Socket::listen()
{
    sockets::listenOrDie(_sockfd);
}

socket_t Socket::accept(InetAddress& peeraddr)
{
    sockaddr_in addr{0};

    socket_t connfd = sockets::accept(_sockfd, &addr);
    if (connfd != INVALID_SOCKET)
    {
        peeraddr.setSockAddrInet(addr);
    }
    return connfd;
}

void Socket::shutdownWrite()
{
    sockets::shutdownWrite(_sockfd);
}

void Socket::shutdownRead()
{
    sockets::shutdownRead(_sockfd);
}

void Socket::setTcpNoDelay(bool enable)
{
    sockets::setTcpNoDelay(_sockfd, enable);
}

void Socket::setReuseAddr(bool enable)
{
    sockets::setReuseAddr(_sockfd, enable);
}

void Socket::setReusePort(bool enable)
{
    sockets::setReusePort(_sockfd, enable);
}

void Socket::setKeepAlive(bool enable)
{
    sockets::setKeepAlive(_sockfd, enable);
}
