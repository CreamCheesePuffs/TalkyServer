#include <boost/test/unit_test.hpp>

#include "net/TcpConnection.h"
#include "net/EventLoop.h"
#include "net/EventLoopThread.h"
#include "net/Buffer.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

#include <sys/socket.h>
#include <unistd.h>

using net::Buffer;
using net::EventLoop;
using net::EventLoopThread;
using net::InetAddress;
using net::TcpConnection;
using net::TcpConnectionPtr;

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

} // namespace

BOOST_AUTO_TEST_CASE(testTcpConnectionReadCallback)
{
    int fds[2] = {-1, -1};
    BOOST_REQUIRE_EQUAL(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds), 0);

    EventLoopThread loopThread;
    EventLoop* loop = loopThread.startLoop();

    InetAddress local;
    InetAddress peer;
    TcpConnectionPtr conn(new TcpConnection(loop, "conn", fds[0], local, peer));

    Waiter connected(1);
    Waiter received(1);
    std::string payload;

    conn->setConnectionCallback([&](const TcpConnectionPtr&) { connected.done(); });
    conn->setCloseCallback([&](const TcpConnectionPtr&) {});
    conn->setMessageCallback(
        [&](const TcpConnectionPtr&, Buffer& buffer, Timestamp) {
            payload.assign(buffer.peek(), buffer.peek() + buffer.readableBytes());
            buffer.retrieveAll();
            received.done();
        });

    loop->runInLoop([&]() { conn->connectEstablished(); });
    BOOST_REQUIRE(connected.waitFor(std::chrono::milliseconds(500)));

    const char* msg = "hello";
    BOOST_REQUIRE_EQUAL(::write(fds[1], msg, 5), 5);

    BOOST_CHECK(received.waitFor(std::chrono::milliseconds(500)));
    BOOST_CHECK_EQUAL(payload, "hello");

    loop->runInLoop([&]() { conn->forceClose(); });
    loopThread.stopLoop();

    ::close(fds[1]);
}
