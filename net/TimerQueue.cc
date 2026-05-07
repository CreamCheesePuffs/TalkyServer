#include "TimerQueue.h"
#include "EventLoop.h"
#include "TimerId.h"
#include "Timer.h"
#include "base/AsyncLog.h"

using namespace net;

TimerQueue::~TimerQueue()
{
    for (auto& iter : _timers)
    {
        delete iter.second;
    }
}

void TimerQueue::doTimer()
{
    _loop->assertInLoopThread();

    Timestamp now(Timestamp::now());
    std::vector<Entry> expired = getExpired(now);

    for (auto& iter : expired)
    {
        iter.second->run();
    }
    reset(expired, now);
}

std::vector<TimerQueue::Entry> TimerQueue::getExpired(Timestamp now)
{
    std::vector<Entry> expired;
    for (auto iter = _timers.begin(); iter != _timers.end(); )
    {
        if (iter->first <= now)
        {
            LOGI("[TimerQueue] expired timer when=%lld now=%lld",
                 static_cast<long long>(iter->first.microSecondsSinceEpoch()),
                 static_cast<long long>(now.microSecondsSinceEpoch()));
            expired.push_back(*iter);
            iter = _timers.erase(iter);
        }
        else
        {
            break;
        }
    }
    return expired;
}

void TimerQueue::reset(std::vector<Entry>& expired, Timestamp now)
{
    for (auto& entry : expired)
    {
        if (entry.second->repeat())
        {
            entry.second->restart(now);
            insert(entry.second);
        }
        else
        {
            delete entry.second;
        }
    }   
}

/*
TimerId TimerQueue::addTimer(const TimerCallback& cb, Timestamp expiration, int64_t interval, int64_t repeatTimes)
{
    std::unique_ptr<Timer> timer = std::make_unique<Timer>(cb, expiration, interval, repeatTimes); 
    int64_t sequence = timer->getSequence();
    TimerId timerId(timer.get(), sequence);

    _loop->runInLoop(std::bind(&TimerQueue::addTimerInLoop, this, std::move(timer)));
    return 
}

TimerId TimerQueue::addTimer(const TimerCallback&& cb, Timestamp expiration, int64_t interval, int64_t repeatTimes) {
    std::unique_ptr<Timer> timer = std::make_unique<Timer>(std::move(cb), expiration, interval, repeatTimes); 
    int64_t sequence = timer->getSequence();
    TimerId timerId(timer.get(), sequence);
    _loop->runInLoop(std::bind(&TimerQueue::addTimerInLoop, this, std::move(timer)));
    return TimerId(timer.get(), timer->sequence());
}
*/

TimerId TimerQueue::addTimer(TimerCallback cb, Timestamp when, int interval)
{
    Timer* timer = new Timer(cb, when, interval);
    _loop->runInLoop(std::bind(&TimerQueue::addTimerInLoop, this, timer));
    
    return TimerId(timer, timer->sequence());
}

void TimerQueue::addTimerInLoop(Timer* timer)
{
    insert(timer);
}

void TimerQueue::insert(Timer* timer)
{
    _loop->assertInLoopThread();

    Timestamp when = timer->expiration();
    _timers.insert(Entry(when, timer));
}

void TimerQueue::cancel(TimerId timerId)
{
    _loop->runInLoop(std::bind(&TimerQueue::cancelInLoop, this, timerId));
}

void TimerQueue::cancelInLoop(TimerId timerId)
{
    _loop->assertInLoopThread();

    Timer* timer = timerId.getTimer();
    for (auto iter = _timers.begin(); iter != _timers.end(); ++iter)
    {
        if (iter->second == timer)
        {
            _timers.erase(iter);
            
            delete timer;
            break;
        }
    }
}
