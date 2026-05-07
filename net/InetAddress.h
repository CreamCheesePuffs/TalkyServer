#ifndef NET_INETADDRESS_H
#define NET_INETADDRESS_H

#include "base/Platform.h"
#include "SocketsOps.h"
#include <string>

namespace net
{
class InetAddress
{
public:
    InetAddress() = default;
    InetAddress(const sockaddr_in& addr) : _addr(addr) {}
    InetAddress(const std::string& ip, uint16_t port);
    ~InetAddress() = default;

    const sockaddr_in& getSockAddrInet() const { return _addr; }
    void setSockAddrInet(const sockaddr_in& addr) { _addr = addr; }
    std::string toIpPort() const { return sockets::toIpPort(_addr); }

private:
    sockaddr_in _addr{};
};

} // namespace net


#endif