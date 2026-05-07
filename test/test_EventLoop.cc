#include <boost/test/unit_test.hpp>

#include "net/EventLoop.h"
#include "net/EventLoopThread.h"

#include <atomic>
#include <condition_variable>
#include <mutex>

using net::EventLoop;
using net::EventLoopThread;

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

BOOST_AUTO_TEST_CASE(testRunInLoopFromOtherThread)
{
    EventLoopThread loopThread;
    EventLoop* loop = loopThread.startLoop();

    Waiter waiter(1);
    loop->runInLoop([&]() {
        BOOST_CHECK(loop->isInLoopThread());
        waiter.done();
    });

    BOOST_CHECK(waiter.waitFor(std::chrono::milliseconds(500)));
    loopThread.stopLoop();
}

BOOST_AUTO_TEST_CASE(testQueueInLoopFromOtherThread)
{
    EventLoopThread loopThread;
    EventLoop* loop = loopThread.startLoop();

    Waiter waiter(1);
    loop->queueInLoop([&]() {
        BOOST_CHECK(loop->isInLoopThread());
        waiter.done();
    });

    BOOST_CHECK(waiter.waitFor(std::chrono::milliseconds(500)));
    loopThread.stopLoop();
}

