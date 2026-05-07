#ifndef NET_TIMERID_H
#define NET_TIMERID_H

#include <cstdint>

namespace net
{
class Timer;

class TimerId
{
public:
    TimerId() : _timer(nullptr), _sequence(0) {}

    TimerId(Timer* timer, int64_t sequence) : _timer(timer), _sequence(sequence) {}

    Timer*     getTimer() const { return _timer; }
    int64_t    getSequence() const { return _sequence; }

    friend class TimerQueue;

private:
    Timer*     _timer;
    int64_t    _sequence;
    
};

} // namespace net

#endif // NET_TIMERID_H
