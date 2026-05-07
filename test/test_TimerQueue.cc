/**
 * TimerQueue 测试用例 - 使用 Boost.Test 框架
 * 用于单独测试 TimerQueue 的功能
 */

#define BOOST_TEST_MODULE TimerQueueTest
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>
#include <boost/test/output_test_stream.hpp>

#include <iostream>
#include <thread>
#include <chrono>
#include <atomic>
#include <vector>
#include <mutex>
#include <algorithm>
#include "net/EventLoop.h"
#include "net/TimerQueue.h"
#include "net/TimerId.h"
#include "base/Timestamp.h"

using namespace net;

namespace
{
void sleepAndDoTimer(TimerQueue& queue, int ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    queue.doTimer();
}
} // namespace

BOOST_AUTO_TEST_SUITE(SimpleTimerQueueTests)

BOOST_AUTO_TEST_CASE(test_one_shot_timer)
{
    EventLoop loop;
    TimerQueue queue(&loop);

    std::atomic<int> fired{0};
    Timestamp when = addTime(Timestamp::now(), 20000); // 20ms
    queue.addTimer([&fired]() { ++fired; }, when, 0);

    sleepAndDoTimer(queue, 40);
    BOOST_CHECK_EQUAL(fired.load(), 1);
}

BOOST_AUTO_TEST_CASE(test_repeating_timer)
{
    EventLoop loop;
    TimerQueue queue(&loop);

    std::atomic<int> fired{0};
    Timestamp when = addTime(Timestamp::now(), 20000); // 20ms
    queue.addTimer([&fired]() { ++fired; }, when, 20000);

    sleepAndDoTimer(queue, 40);
    sleepAndDoTimer(queue, 40);
    sleepAndDoTimer(queue, 40);

    BOOST_CHECK_GE(fired.load(), 2);
}

BOOST_AUTO_TEST_CASE(test_cancel_timer)
{
    EventLoop loop;
    TimerQueue queue(&loop);

    std::atomic<int> fired{0};
    Timestamp when = addTime(Timestamp::now(), 30000); // 30ms
    TimerId id = queue.addTimer([&fired]() { ++fired; }, when, 0);
    queue.cancel(id);

    sleepAndDoTimer(queue, 50);
    BOOST_CHECK_EQUAL(fired.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()

#if 0
// ==================== 旧测试：基于 EventLoop 的复杂场景 ====================

BOOST_FIXTURE_TEST_SUITE(BasicTimerTests, TimerQueueFixture)

BOOST_AUTO_TEST_CASE(test_one_shot_timer)
{
    EventLoop loop;
    std::atomic<bool> testDone(false);

    // 在另一个线程中运行 EventLoop
    std::thread loopThread(
        [&loop, &testDone]()
        {
            // 添加一个1秒后触发的定时器
            Timestamp when = addTime(Timestamp::now(), 1000000); // 1秒 = 1000000微秒
            loop.runInLoop([&loop, when]() { loop.runAt(when, oneShotCallback); });

            // 运行 EventLoop 2秒后退出
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    loop.quit();
                })
                .detach();

            loop.loop();
            testDone = true;
        });

    // 等待测试完成
    loopThread.join();

    // 验证结果
    BOOST_REQUIRE_EQUAL(g_counters.oneShotCount.load(), 1);
    BOOST_TEST_MESSAGE("One-shot timer triggered " << g_counters.oneShotCount.load() << " time(s)");
}

BOOST_AUTO_TEST_CASE(test_repeating_timer)
{
    EventLoop loop;

    std::thread loopThread(
        [&loop]()
        {
            // 添加一个每500毫秒触发一次的定时器
            loop.runInLoop(
                [&loop]()
                {
                    loop.runEvery(500000, timer1Callback); // 500ms = 500000微秒
                });

            // 运行 EventLoop 3秒后退出（应该触发约6次）
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(3));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果（应该触发多次）
    int count = g_counters.timer1Count.load();
    BOOST_TEST_MESSAGE("Repeating timer triggered " << count << " times");
    BOOST_CHECK_GE(count, 5);
    BOOST_CHECK_LE(count, 7);
}

/*
BOOST_AUTO_TEST_CASE(test_run_after)
{
    EventLoop loop;

    std::thread loopThread(
        [&loop]()
        {
            // 使用 runAfter 添加一个1秒后触发的定时器
            loop.runAfter(1000000, oneShotCallback); // 1秒 = 1000000微秒

            // 运行 EventLoop 2秒后退出
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    BOOST_REQUIRE_EQUAL(g_counters.oneShotCount.load(), 1);
    BOOST_TEST_MESSAGE("runAfter timer triggered " << g_counters.oneShotCount.load() << " time(s)");
}
*/

BOOST_AUTO_TEST_SUITE_END()

// ==================== 测试套件：多定时器 ====================

BOOST_FIXTURE_TEST_SUITE(MultipleTimersTests, TimerQueueFixture)

BOOST_AUTO_TEST_CASE(test_multiple_timers)
{
    EventLoop loop;

    std::thread loopThread(
        [&loop]()
        {
            // 添加三个不同间隔的定时器
            loop.runInLoop(
                [&loop]()
                {
                    // Timer1: 每200ms触发
                    loop.runEvery(200000, timer1Callback);

                    // Timer2: 每300ms触发
                    loop.runEvery(300000, timer2Callback);

                    // Timer3: 每500ms触发
                    loop.runEvery(500000, timer3Callback);
                });

            // 运行 EventLoop 2秒后退出
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    int count1 = g_counters.timer1Count.load();
    int count2 = g_counters.timer2Count.load();
    int count3 = g_counters.timer3Count.load();

    BOOST_TEST_MESSAGE("Timer1 triggered " << count1 << " times");
    BOOST_TEST_MESSAGE("Timer2 triggered " << count2 << " times");
    BOOST_TEST_MESSAGE("Timer3 triggered " << count3 << " times");

    // 200ms间隔，2秒内应该触发约10次
    BOOST_CHECK_GE(count1, 8);
    BOOST_CHECK_LE(count1, 12);

    // 300ms间隔，2秒内应该触发约6-7次
    BOOST_CHECK_GE(count2, 5);
    BOOST_CHECK_LE(count2, 8);

    // 500ms间隔，2秒内应该触发约4次
    BOOST_CHECK_GE(count3, 3);
    BOOST_CHECK_LE(count3, 5);
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== 测试套件：定时器管理 ====================

BOOST_FIXTURE_TEST_SUITE(TimerManagementTests, TimerQueueFixture)

BOOST_AUTO_TEST_CASE(test_cancel_timer)
{
    EventLoop loop;
    TimerId timerId;

    std::thread loopThread(
        [&loop, &timerId]()
        {
            // 添加一个每200ms触发的定时器
            loop.runInLoop([&loop, &timerId]() { timerId = loop.runEvery(200000, timer1Callback); });

            // 1秒后取消定时器
            std::thread(
                [&loop, &timerId]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    loop.cancel(timerId);

                    // 再等1秒后退出
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果（应该只触发几次，然后被取消）
    int count = g_counters.timer1Count.load();
    BOOST_TEST_MESSAGE("Timer triggered " << count << " times before cancellation");

    // 1秒内应该触发约5次
    BOOST_CHECK_GE(count, 3);
    BOOST_CHECK_LE(count, 7);

    // 验证取消后不再触发（总时间2秒，但1秒后取消）
    // 如果取消成功，计数应该不会继续增加
}

BOOST_AUTO_TEST_CASE(test_remove_timer)
{
    EventLoop loop;
    TimerId timerId;

    std::thread loopThread(
        [&loop, &timerId]()
        {
            // 添加一个每200ms触发的定时器
            loop.runInLoop([&loop, &timerId]() { timerId = loop.runEvery(200000, timer1Callback); });

            // 1秒后移除定时器
            std::thread(
                [&loop, &timerId]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    loop.cancel(timerId);

                    // 再等1秒后退出
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    int count = g_counters.timer1Count.load();
    BOOST_TEST_MESSAGE("Timer triggered " << count << " times before removal");

    // 1秒内应该触发约5次
    BOOST_CHECK_GE(count, 3);
    BOOST_CHECK_LE(count, 7);
}

BOOST_AUTO_TEST_CASE(test_delayed_add_timer)
{
    EventLoop loop;

    std::thread loopThread(
        [&loop]()
        {
            // 先启动 EventLoop
            std::thread(
                [&loop]()
                {
                    // 等待500ms后添加定时器
                    std::this_thread::sleep_for(std::chrono::milliseconds(500));
                    loop.runInLoop([&loop]() { loop.runEvery(500000, timer1Callback); });

                    // 再等2秒后退出
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    int count = g_counters.timer1Count.load();
    BOOST_TEST_MESSAGE("Delayed timer triggered " << count << " times");

    // 2秒内应该触发约4次
    BOOST_CHECK_GE(count, 3);
    BOOST_CHECK_LE(count, 5);
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== 测试套件：时间精度 ====================

BOOST_FIXTURE_TEST_SUITE(TimingPrecisionTests, TimerQueueFixture)

BOOST_AUTO_TEST_CASE(test_precise_timing)
{
    std::vector<int64_t> triggerTimes;
    std::mutex timesMutex;
    EventLoop loop;

    std::thread loopThread(
        [&loop, &triggerTimes, &timesMutex]()
        {
            Timestamp startTime = Timestamp::now();
            Timestamp when = addTime(startTime, 1000000); // 1秒后触发

            loop.runInLoop(
                [&loop, when, &triggerTimes, &timesMutex, startTime]()
                {
                    loop.runAt(when,
                               [&triggerTimes, &timesMutex, startTime]()
                               {
                                   Timestamp now = Timestamp::now();
                                   int64_t diff = now.microSecondsSinceEpoch() - startTime.microSecondsSinceEpoch();
                                   std::lock_guard<std::mutex> lock(timesMutex);
                                   triggerTimes.push_back(diff);
                               });
                });

            // 运行 EventLoop 2秒后退出
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    BOOST_REQUIRE_GE(triggerTimes.size(), 1);

    int64_t actualDelay = triggerTimes[0];
    int64_t expectedDelay = 1000000; // 1秒 = 1000000微秒
    int64_t error = std::abs(actualDelay - expectedDelay);

    BOOST_TEST_MESSAGE("Expected delay: 1000 ms, Actual delay: " << actualDelay / 1000 << " ms");
    BOOST_TEST_MESSAGE("Error: " << error / 1000 << " ms");

    // 允许50ms的误差
    BOOST_CHECK_LT(error, 50000);
}

BOOST_AUTO_TEST_CASE(test_multiple_precise_timings)
{
    std::vector<int64_t> triggerTimes;
    std::mutex timesMutex;
    EventLoop loop;

    std::thread loopThread(
        [&loop, &triggerTimes, &timesMutex]()
        {
            Timestamp startTime = Timestamp::now();

            // 添加多个不同时间的定时器
            loop.runInLoop(
                [&loop, &triggerTimes, &timesMutex, startTime]()
                {
                    // 500ms后触发
                    loop.runAt(addTime(startTime, 500000),
                               [&triggerTimes, &timesMutex, startTime]()
                               {
                                   Timestamp now = Timestamp::now();
                                   int64_t diff = now.microSecondsSinceEpoch() - startTime.microSecondsSinceEpoch();
                                   std::lock_guard<std::mutex> lock(timesMutex);
                                   triggerTimes.push_back(diff);
                               });

                    // 1000ms后触发
                    loop.runAt(addTime(startTime, 1000000),
                               [&triggerTimes, &timesMutex, startTime]()
                               {
                                   Timestamp now = Timestamp::now();
                                   int64_t diff = now.microSecondsSinceEpoch() - startTime.microSecondsSinceEpoch();
                                   std::lock_guard<std::mutex> lock(timesMutex);
                                   triggerTimes.push_back(diff);
                               });

                    // 1500ms后触发
                    loop.runAt(addTime(startTime, 1500000),
                               [&triggerTimes, &timesMutex, startTime]()
                               {
                                   Timestamp now = Timestamp::now();
                                   int64_t diff = now.microSecondsSinceEpoch() - startTime.microSecondsSinceEpoch();
                                   std::lock_guard<std::mutex> lock(timesMutex);
                                   triggerTimes.push_back(diff);
                               });
                });

            // 运行 EventLoop 2秒后退出
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    BOOST_REQUIRE_EQUAL(triggerTimes.size(), 3);

    // 验证时间顺序和精度
    std::sort(triggerTimes.begin(), triggerTimes.end());

    BOOST_CHECK_CLOSE(static_cast<double>(triggerTimes[0]), 500000.0, 5.0);  // 500ms，允许5%误差
    BOOST_CHECK_CLOSE(static_cast<double>(triggerTimes[1]), 1000000.0, 5.0); // 1000ms，允许5%误差
    BOOST_CHECK_CLOSE(static_cast<double>(triggerTimes[2]), 1500000.0, 5.0); // 1500ms，允许5%误差

    BOOST_TEST_MESSAGE("Timer1 triggered at " << triggerTimes[0] / 1000 << " ms");
    BOOST_TEST_MESSAGE("Timer2 triggered at " << triggerTimes[1] / 1000 << " ms");
    BOOST_TEST_MESSAGE("Timer3 triggered at " << triggerTimes[2] / 1000 << " ms");
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== 测试套件：边界情况 ====================

BOOST_FIXTURE_TEST_SUITE(EdgeCaseTests, TimerQueueFixture)

BOOST_AUTO_TEST_CASE(test_immediate_timer)
{
    EventLoop loop;

    std::thread loopThread(
        [&loop]()
        {
            // 添加一个立即触发的定时器（时间已过）
            Timestamp pastTime = addTime(Timestamp::now(), -1000000); // 1秒前
            loop.runInLoop([&loop, pastTime]() { loop.runAt(pastTime, oneShotCallback); });

            // 运行 EventLoop 1秒后退出
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果（应该立即触发）
    BOOST_CHECK_GE(g_counters.oneShotCount.load(), 1);
    BOOST_TEST_MESSAGE("Immediate timer triggered " << g_counters.oneShotCount.load() << " time(s)");
}

BOOST_AUTO_TEST_CASE(test_very_short_interval)
{
    EventLoop loop;

    std::thread loopThread(
        [&loop]()
        {
            // 添加一个每10ms触发的定时器
            loop.runInLoop(
                [&loop]()
                {
                    loop.runEvery(10000, timer1Callback); // 10ms = 10000微秒
                });

            // 运行 EventLoop 100ms后退出（应该触发约10次）
            std::thread(
                [&loop]()
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    loop.quit();
                })
                .detach();

            loop.loop();
        });

    loopThread.join();

    // 验证结果
    int count = g_counters.timer1Count.load();
    BOOST_TEST_MESSAGE("Short interval timer triggered " << count << " times");

    // 100ms内应该触发约10次，允许一定误差
    BOOST_CHECK_GE(count, 8);
    BOOST_CHECK_LE(count, 12);
}

BOOST_AUTO_TEST_SUITE_END()
#endif
