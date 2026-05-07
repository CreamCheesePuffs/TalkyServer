#include "SocketsOps.h"
#include "InetAddress.h"
#include "base/AsyncLog.h"

using namespace net;

socket_t sockets::creatOrDie()
{
    socket_t sockfd;
#ifdef _WIN32
    sockfd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
#else
    sockfd = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, IPPROTO_TCP);
#endif
    if (sockfd == INVALID_SOCKET)
    {
        // log
    }
    return sockfd;
}

socket_t sockets::createNonblockOrDie()
{
    socket_t sockfd;
#ifdef _WIN32
    sockfd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sockfd == INVALID_SOCKET)
    {
        // log
    }
#else
    sockfd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, IPPROTO_TCP);
    if (sockfd < 0)
    {
        // log
    }
#endif
    return sockfd;
}

void sockets::setNonBlockAndCloseOnExec(socket_t sockfd)
{
#ifdef _WIN32
    u_long mode = 1;
    ::ioctlsocket(sockfd, FIONBIO, &mode);
#else
    int flags = ::fcntl(sockfd, F_GETFL, 0);
    flags |= O_NONBLOCK;
    ::fcntl(sockfd, F_SETFL, flags);
    
    flags = ::fcntl(sockfd, F_GETFL, 0);
    flags |= O_CLOEXEC;
    ::fcntl(sockfd, F_SETFL, flags);
#endif
}

void sockets::closeSocket(socket_t sockfd)
{
    LOGI("[SocketsOps] closeSocket begin fd=%d", sockfd);
#ifdef _WIN32
    ::closesocket(sockfd);
#else
    int ret = ::close(sockfd);
    if (ret != 0)
    {
        LOGE("[SocketsOps] closeSocket failed fd=%d errno=%d", sockfd, errno);
    }
    else
    {
        LOGI("[SocketsOps] closeSocket success fd=%d", sockfd);
    }
#endif
}

void sockets::shutdownWrite(socket_t sockfd)
{
#ifdef _WIN32
    ::shutdown(sockfd, SD_SEND);
#else
    ::shutdown(sockfd, SHUT_WR);
#endif
}

void sockets::shutdownRead(socket_t sockfd)
{
#ifdef _WIN32
    ::shutdown(sockfd, SD_RECEIVE);
#else
    ::shutdown(sockfd, SHUT_RD);
#endif
}

void sockets::bindOrDie(socket_t sockfd, const sockaddr_in& addr)
{
    int ret = ::bind(sockfd, (sockaddr*)&addr, sizeof(addr));
    if (ret < 0)
    {
        // LOG_FATAL << "bind error";
        // exit(1);
        ;
    }
}

void sockets::listenOrDie(socket_t sockfd)
{
    int ret = ::listen(sockfd, SOMAXCONN);
    if (ret < 0)
    {
        // LOG_FATAL << "listen error";
        // exit(1);
        ;
    }
}

socket_t sockets::accept(socket_t sockfd, sockaddr_in* addr)
{
#ifdef _WIN32
    // return ::accept(sockfd, NULL, NULL);

#else
    socklen_t addrlen = sizeof(*addr);
    socket_t  connfd  = ::accept4(sockfd, (sockaddr*)addr, &addrlen, SOCK_NONBLOCK | SOCK_CLOEXEC);
#endif
    if (connfd < 0)
    {
        // LOG_FATAL << "accept error";
        // exit(1);
        ;
    }

    return connfd;
}

int sockets::connect(socket_t sockfd, const sockaddr_in& addr)
{
    return ::connect(sockfd, (sockaddr*)&addr, sizeof(addr));
}

void sockets::setReuseAddr(socket_t sockfd, bool enable)
{
    int flag = enable ? 1 : 0;  
#ifdef _WIN32
    ::setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, (char*)&flag, sizeof(flag));
#else
    ::setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(flag));
#endif
}

void sockets::setReusePort(socket_t sockfd, bool enable)
{
    int flag = enable ? 1 : 0;  
#ifdef _WIN32
    // Linux特有选项
    ;
#else
    ::setsockopt(sockfd, SOL_SOCKET, SO_REUSEPORT, &flag, sizeof(flag));
#endif
}

void sockets::setTcpNoDelay(socket_t sockfd, bool enable)
{
    int flag = enable ? 1 : 0;  
#ifdef _WIN32
    ::setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(flag));
#else
    ::setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag));
#endif
}

void sockets::setKeepAlive(socket_t sockfd, bool enable)
{
    int flag = enable ? 1 : 0;
#ifdef _WIN32
    ::setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, (char*)&flag, sizeof(flag));
#else
    ::setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, &flag, sizeof(flag));
#endif
}

ssize_t sockets::read(socket_t sockfd, void* buf, size_t count)
{
#ifdef _WIN32
    return ::recv(sockfd, (char*)buf, (int)count, 0);
#else
    return ::read(sockfd, buf, count);
#endif
}

ssize_t sockets::readv(socket_t sockfd, struct iovec *iov, int iovcnt)
{
    return ::readv(sockfd, iov, iovcnt);
}

ssize_t sockets::write(socket_t sockfd, const void* buf, size_t count)
{
#ifdef _WIN32
    return ::send(sockfd, (const char*)buf, (int)count, 0);
#else
    return ::write(sockfd, buf, count);
#endif
}

void sockets::formateIpPort(sockaddr_in& addr, const std::string& ip, uint16_t& port)
{
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
}

std::string sockets::toIpPort(const sockaddr_in& addr)
{
    char buf[64] = {0};
    char host[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &addr.sin_addr, host, sizeof(host));
    snprintf(buf, sizeof(buf), "%s:%u", host, ntohs(addr.sin_port));
    return std::string(buf);
}

InetAddress sockets::getLocalAddr(socket_t sockfd)
{
    sockaddr_in localaddr{0};
    socklen_t addrlen = sizeof(localaddr);
    if (::getsockname(sockfd, (sockaddr*)&localaddr, &addrlen) < 0)
    {
        // log error
    }
    return InetAddress(localaddr);
}
