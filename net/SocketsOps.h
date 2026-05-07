#ifndef NET_UTILS_H
#define NET_UTILS_H

#include "base/Platform.h"
#include <string>

namespace net
{
class InetAddress;

namespace sockets
{
// Socket 创建
socket_t creatOrDie();
socket_t createNonblockOrDie();
void     setNonBlockAndCloseOnExec(socket_t sockfd);

// Socket 操作
void closeSocket(socket_t sockfd);
void shutdownWrite(socket_t sockfd);
void shutdownRead(socket_t sockfd);

// Socket 选项
void bindOrDie(socket_t sockfd, const sockaddr_in& addr);
void listenOrDie(socket_t sockfd);
socket_t accept(socket_t sockfd, sockaddr_in* addr);
int connect(socket_t sockfd, const sockaddr_in& addr);

// Socket 选项设置
void setReuseAddr(socket_t sockfd, bool enable);
void setReusePort(socket_t sockfd, bool enable);
void setTcpNoDelay(socket_t sockfd, bool enable);
void setKeepAlive(socket_t sockfd, bool enable);

// 数据读写
ssize_t read(socket_t sockfd, void* buf, size_t count);
ssize_t readv(socket_t sockfd, struct iovec* iov, int iovcnt);
ssize_t write(socket_t sockfd, const void* buf, size_t count);

// 地址处理
void formateIpPort(sockaddr_in& addr, const std::string& ip, uint16_t& port);
std::string toIpPort(const sockaddr_in& addr);
InetAddress getLocalAddr(socket_t sockfd);
} // namespace sockets
} // namespace net

#endif
