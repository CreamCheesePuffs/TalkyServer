#ifndef NET_EVENTLOOP_H
#define NET_EVENTLOOP_H

#include "base/Platform.h"
#include "base/Timestamp.h"
#include "Poller.h"
#include "TimerQueue.h"
#include "TimerId.h"
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace net
{
class Channel;

class EventLoop
{
public:
    using Functor = std::function<void()>;
    using TimerCallback = TimerQueue::TimerCallback;

    EventLoop();
    ~EventLoop();

    void loop();
    void quit();

    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);

    bool isInLoopThread() const { return _threadId == std::this_thread::get_id(); }
    void setFrameFunctor(const Functor &functor) { _frameFunctor = functor; }

    void wakeup();
    void runInLoop(const Functor& cb);
    void queueInLoop(const Functor& cb);
    void doPendingFunctors();
    void assertInLoopThread()
    {
        if (!isInLoopThread())
        {
            abortNotInLoopThread();
        }
    }
    void abortNotInLoopThread() const;

    void handleRead();

    TimerId runAt(Timestamp time, TimerCallback cb);
    TimerId runEvery(double interval, TimerCallback cb);
    void    cancel(TimerId timerId);

private:
    socket_t createWakedupFd();

    bool                     _looping;
    std::atomic<bool>        _quit;
    bool                     _eventHandling;
    bool                     _callingPendingFunctors;
    ::Timestamp              _pollReturnTime;
    std::thread::id          _threadId;
    std::unique_ptr<Poller>  _poller;
    
    Poller::ChannelList      _activeChannels;
    Channel*                 _currentActiveChannel;

    std::mutex               _mutex;
    std::vector<Functor>     _pendingFunctors;

    Functor                  _frameFunctor;

    std::unique_ptr<Channel>     _wakeupChannel;
    std::unique_ptr<TimerQueue>  _timerQueue;

    socket_t                     _wakeupFd;
};

} // namespace net

#endif // NET_EVENTLOOP_H
