#include "Timer.h"

using namespace net;

std::atomic<int64_t> Timer::kSequenceNo = 0;

void Timer::restart(Timestamp now)
{
    if (_repeat)
    {
        _expiration = addTime(now, _interval);
    }
    else
    {
        _expiration = Timestamp::now();
    }
}
