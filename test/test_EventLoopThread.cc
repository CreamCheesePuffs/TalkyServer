#include <boost/test/unit_test.hpp>

#include "net/EventLoop.h"
#include "net/EventLoopThread.h"
#include "net/EventLoopThreadPool.h"

#include <condition_variable>
#include <mutex>

using net::EventLoop;
using net::EventLoopThread;
using net::EventLoopThreadPool;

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

BOOST_AUTO_TEST_CASE(testEventLoopThreadRuns)
{
    EventLoopThread thread;
    EventLoop* loop = thread.startLoop();

    Waiter waiter(1);
    loop->runInLoop([&]() {
        waiter.done();
        loop->quit();
    });

    BOOST_CHECK(waiter.waitFor(std::chrono::milliseconds(500)));
    thread.stopLoop();
}

BOOST_AUTO_TEST_CASE(testStartWithZeroThreads)
{
    EventLoop baseLoop;
    EventLoopThreadPool pool;

    bool called = false;
    pool.init(&baseLoop, 0);
    pool.start([&](EventLoop* loop) {
        called = (loop == &baseLoop);
    });

    BOOST_CHECK(called);
    BOOST_CHECK(pool.getNextLoop() == nullptr);
}

BOOST_AUTO_TEST_CASE(testRoundRobinLoops)
{    
    EventLoop baseLoop;
    EventLoopThreadPool pool;

    pool.init(&baseLoop, 2);
    pool.start();

    EventLoop* loopA = pool.getNextLoop();
    EventLoop* loopB = pool.getNextLoop();
    EventLoop* loopC = pool.getNextLoop();

    BOOST_REQUIRE(loopA != nullptr);
    BOOST_REQUIRE(loopB != nullptr);
    BOOST_CHECK(loopA != loopB);
    BOOST_CHECK(loopC == loopA);

    pool.stop();
}
