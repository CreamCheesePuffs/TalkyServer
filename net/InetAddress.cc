#include "InetAddress.h"
#include "SocketsOps.h"
#include <string>

using namespace net;

InetAddress::InetAddress(const std::string& ip, uint16_t port)
{
    sockets::formateIpPort(_addr, ip, port);
}