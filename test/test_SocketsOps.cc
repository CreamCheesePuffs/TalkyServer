// #define BOOST_TEST_MAIN
// #define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include "net/InetAddress.h"
#include "net/Socket.h"
#include "net/SocketsOps.h"

using namespace net;
using namespace net::sockets;

BOOST_AUTO_TEST_CASE(testInetAddressToIpPort)
{
    InetAddress addr("127.0.0.1", 12345);
    BOOST_CHECK_EQUAL(addr.toIpPort(), "127.0.0.1:12345");
}

BOOST_AUTO_TEST_CASE(testSocketsOpsConnectAccept)
{
    socket_t server = creatOrDie();
    setReuseAddr(server, true);

    sockaddr_in bindAddr{};
    uint16_t port = 0;
    formateIpPort(bindAddr, "127.0.0.1", port);
    bindOrDie(server, bindAddr);
    listenOrDie(server);

    InetAddress local = getLocalAddr(server);
    socket_t client = creatOrDie();
    BOOST_REQUIRE_EQUAL(sockets::connect(client, local.getSockAddrInet()), 0);

    sockaddr_in peerAddr{};
    socket_t connfd = sockets::accept(server, &peerAddr);
    BOOST_REQUIRE(connfd != INVALID_SOCKET);

    const char payload[] = "ok";
    BOOST_REQUIRE_EQUAL(sockets::write(client, payload, sizeof(payload)), (ssize_t)sizeof(payload));

    char buf[8] = {0};
    BOOST_REQUIRE_EQUAL(sockets::read(connfd, buf, sizeof(payload)), (ssize_t)sizeof(payload));
    BOOST_CHECK_EQUAL(std::string(buf), std::string(payload));

    sockets::closeSocket(connfd);
    sockets::closeSocket(client);
    sockets::closeSocket(server);
}

BOOST_AUTO_TEST_CASE(testSocketWrapperAccept)
{
    Socket serverSock(creatOrDie());
    serverSock.setReuseAddr(true);

    InetAddress bindAddr("127.0.0.1", 0);
    serverSock.bindAddress(bindAddr);
    serverSock.listen();

    InetAddress local = getLocalAddr(serverSock.getSocket());
    socket_t client = creatOrDie();
    BOOST_REQUIRE_EQUAL(connect(client, local.getSockAddrInet()), 0);

    InetAddress peer;
    socket_t connfd = serverSock.accept(peer);
    BOOST_REQUIRE(connfd != INVALID_SOCKET);
    BOOST_CHECK(!peer.toIpPort().empty());

    sockets::closeSocket(connfd);
    sockets::closeSocket(client);
}
