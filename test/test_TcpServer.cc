#include <boost/test/unit_test.hpp>

#include "net/TcpServer.h"
#include "net/EventLoop.h"
#include "net/EventLoopThread.h"
#include "net/InetAddress.h"
#include "net/SocketsOps.h"
#include "net/Buffer.h"

#include <condition_variable>
#include <mutex>

using namespace net;

namespace {

class Waiter
{
public:
    explicit Waiter(int count) : _count(count) {}

    void done()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        if (_count > 0)
        {
            --_count;
            if (_count == 0)
            {
                _cv.notify_all();
            }
        }
    }

    bool waitFor(std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(_mutex);
        return _cv.wait_for(lock, timeout, [&]() { return _count == 0; });
    }

private:
    int _count;
    std::mutex _mutex;
    std::condition_variable _cv;
};

uint16_t pickFreePort()
{
    socket_t fd = sockets::creatOrDie();
    BOOST_REQUIRE(fd >= 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(0);
    sockets::bindOrDie(fd, addr);

    socklen_t len = sizeof(addr);
    BOOST_REQUIRE(::getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &len) == 0);
    uint16_t port = ntohs(addr.sin_port);

    sockets::closeSocket(fd);
    return port;
}

} // namespace

BOOST_AUTO_TEST_CASE(testTcpServerConnectionMessageAndClose)
{
    EventLoopThread baseThread;
    EventLoop* baseLoop = baseThread.startLoop();

    uint16_t port = pickFreePort();
    InetAddress listenAddr("127.0.0.1", port);

    TcpServer server(baseLoop, listenAddr, "test", true);

    Waiter connectEvents(2);
    Waiter messageEvents(1);
    std::string payload;

    server.setConnectionCallback([&](const TcpConnectionPtr&) {
        connectEvents.done();
    });

    server.setMessageCallback([&](const TcpConnectionPtr&, net::Buffer& buffer, Timestamp) {
        payload.assign(buffer.peek(), buffer.peek() + buffer.readableBytes());
        buffer.retrieveAll();
        messageEvents.done();
    });

    server.start(1);

    socket_t client = sockets::creatOrDie();
    BOOST_REQUIRE_EQUAL(sockets::connect(client, listenAddr.getSockAddrInet()), 0);

    const char* msg = "ping";
    BOOST_REQUIRE_EQUAL(::write(client, msg, 4), 4);

    BOOST_CHECK(messageEvents.waitFor(std::chrono::milliseconds(1000000)));
    BOOST_CHECK_EQUAL(payload, "ping");

    sockets::closeSocket(client);

    BOOST_CHECK(connectEvents.waitFor(std::chrono::milliseconds(1000000)));

    // baseLoop->runInLoop([&]() { baseLoop->quit(); });
    // baseThread.stopLoop();
}

BOOST_AUTO_TEST_CASE(testTcpServerAbnormalClose)
{
    EventLoopThread baseThread;
    EventLoop* baseLoop = baseThread.startLoop();

    uint16_t port = pickFreePort();
    InetAddress listenAddr("127.0.0.1", port);

    TcpServer server(baseLoop, listenAddr, "abnormal", true);
    Waiter connectedOnce(1);
    server.setConnectionCallback([&](const TcpConnectionPtr&) { connectedOnce.done(); });
    server.start(1);

    sleep(1);

    socket_t client = sockets::creatOrDie();
    BOOST_REQUIRE_EQUAL(sockets::connect(client, listenAddr.getSockAddrInet()), 0);
    BOOST_CHECK(connectedOnce.waitFor(std::chrono::milliseconds(500)));

    struct linger lg;
    lg.l_onoff = 1;
    lg.l_linger = 0; // RST close
    ::setsockopt(client, SOL_SOCKET, SO_LINGER, &lg, sizeof(lg));
    sockets::closeSocket(client);

    baseLoop->runInLoop([&]() { baseLoop->quit(); });
    baseThread.stopLoop();
}

