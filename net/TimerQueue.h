#ifndef NET_TIMERQUEUE_H
#define NET_TIMERQUEUE_H

#include "Timer.h"
#include "base/Timestamp.h"
#include <vector>
#include <set>
#include <memory>

namespace net
{
class TimerId;
class EventLoop;

class TimerQueue
{
public:
    TimerQueue(EventLoop* loop) :
        _loop(loop),
        _timers() 
    {}

    ~TimerQueue();

    using TimerCallback = Timer::TimerCallback;

    
    // TimerId addTimer(const TimerCallback& cb, Timestamp expiration, int64_t interval, int64_t repeatTimes);
    // TimerId addTimer(const TimerCallback&& cb, Timestamp expiration, int64_t interval, int64_t repeatTimes);
    
    TimerId addTimer(TimerCallback cb, Timestamp when, int interval);
    void    cancel(TimerId timerId);
    // void cancel(TimerId timerId);


    // void removeTimer(TimerId timerId);
    void    doTimer();

private:
    using Entry     = std::pair<Timestamp, Timer*>;
    using TimerList = std::set<Entry>;

    TimerQueue(TimerQueue& rhs) = delete;
    TimerQueue& operator=(TimerQueue& rhs) = delete;

    std::vector<Entry> getExpired(Timestamp now);
    void reset(std::vector<Entry>& expired, Timestamp now);
    void addTimerInLoop(Timer* timer);
    void insert(Timer* timer);
    void cancelInLoop(TimerId timerId);

    EventLoop*      _loop;
    TimerList       _timers;
};

} // namespace net

#endif // NET_TIMERQUEUE_H
