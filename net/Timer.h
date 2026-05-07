#ifndef NET_TIMER_H
#define NET_TIMER_H

#include "base/Timestamp.h"
#include <atomic>
#include <functional>


namespace net
{
class Timer 
{
public:
    using TimerCallback = std::function<void()>;

    Timer(TimerCallback cb, Timestamp expiration, int64_t interval)
        : _callback(std::move(cb)), 
          _expiration(expiration), 
          _interval(interval),
          _repeat(interval > 0), 
          _sequence(++kSequenceNo)
    {}

    void run()
    {
        _callback();
    };

    void restart(Timestamp now);

    Timestamp expiration() const { 
        return _expiration; 
    }
    int64_t repeat() const { 
        return _repeat; 
    }
    int64_t sequence() const { 
        return _sequence; 
    }
     
private:
    TimerCallback               _callback;
    Timestamp                   _expiration;  // 过期时间
    int64_t                     _interval;    // 间隔时间
    bool                        _repeat;
    int64_t                     _sequence;

    static std::atomic<int64_t> kSequenceNo;
}; // class Timer

} // namespace net

#endif // NET_TIMER_H
