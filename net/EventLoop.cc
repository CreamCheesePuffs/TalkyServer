#include "EventLoop.h"
#include "Channel.h"
#include "EpollPoller.h"
#include "SocketsOps.h"
#include "base/Timestamp.h"
#include "TimerQueue.h"
#include "TimerId.h"
#include "base/AsyncLog.h"

using namespace net;

const int kPollTimeoutMs = 1;

thread_local EventLoop* loopInThisThread = nullptr;

EventLoop::EventLoop() :
    _looping(false),
    _quit(false),
    _threadId(std::this_thread::get_id())
{
    LOGI("EventLoop::ctor this=%p", this);
#ifndef _WIN32
    _wakeupFd = createWakedupFd();
    _wakeupChannel.reset(new Channel(this, _wakeupFd));
#else
    // Windows platform implementation
#endif

    _timerQueue.reset(new TimerQueue(this));
    _poller.reset(new EpollPoller(this));
    _currentActiveChannel = nullptr;
    
    _wakeupChannel->setReadCallback(
        std::bind(&EventLoop::handleRead, this)
    );
    _wakeupChannel->enableReading();
}

EventLoop::~EventLoop()
{
    LOGI("[EventLoop] dtor this=%p", this);

    _wakeupChannel->disableAll();
    _wakeupChannel->remove();
    sockets::closeSocket(_wakeupFd);

}

socket_t EventLoop::createWakedupFd()
{
#ifdef _WIN32


#else
    socket_t evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (evtfd < 0)
    {
        LOGE("EventLoop::createWakedupFd failed");
    }
    return evtfd;
#endif
}

void EventLoop::quit()
{
    LOGI("[EventLoop] quit requested this=%p", this);
    _quit = true;
    if (!isInLoopThread())
    {
        wakeup();
    }
}

void EventLoop::wakeup()
{
    LOGI("EventLoop::wakeup this=%p", this);

#ifndef _WIN32
    uint64_t one = 1;
    ssize_t n = sockets::write(_wakeupFd, &one, sizeof one);
    if (n != sizeof one) 
    {
        LOGE("EventLoop::wakeup failed");
    }
#endif
}

void EventLoop::runInLoop(const Functor& cb)
{
    LOGI("[EventLoop] runInLoop this=%p inLoopThread=%d", this, isInLoopThread() ? 1 : 0);
    if (isInLoopThread()) 
    {
        cb();
    }
    else 
    {
        queueInLoop(cb);
    }
}

void EventLoop::queueInLoop(const Functor& cb)
{
    {
        std::unique_lock<std::mutex> lock(_mutex);
        _pendingFunctors.push_back(cb);
    }
    if (!isInLoopThread() || _callingPendingFunctors) 
    {
        LOGI("[EventLoop] queueInLoop wakeup this=%p", this);
        wakeup();
    }
}

void EventLoop::updateChannel(Channel* channel)
{
    assertInLoopThread();
    if (channel->ownerLoop() != this)
    {
        return;
    }

    LOGI("[EventLoop] updateChannel this=%p channel=%p fd=%d events=%s",
         this,
         channel,
         channel->fd(),
         channel->eventsToString().c_str());
    _poller->updateChannel(channel);
}

void EventLoop::removeChannel(Channel* channel)
{
    assertInLoopThread();

    if (channel->ownerLoop() != this)
    {
        return;
    }

    LOGI("[EventLoop] removeChannel this=%p channel=%p fd=%d", this, channel, channel->fd());
    _poller->removeChannel(channel);
}

void EventLoop::handleRead()
{
    LOGI("[EventLoop] handleRead wakeup this=%p", this);
#ifndef _WIN32
    uint64_t one = 1;
    ssize_t n = sockets::read(_wakeupFd, &one, sizeof one);
    if (n != sizeof one)
    {
        LOGE("EventLoop::handleRead failed");
    }
#endif
}

void EventLoop::loop()
{
    LOGI("[EventLoop] loop start this=%p", this);

    _looping = true;
    _quit    = false;

    while (!_quit) 
    {
        _timerQueue->doTimer();

        _activeChannels.clear();
        _pollReturnTime = _poller->poll(kPollTimeoutMs, &_activeChannels);
        _eventHandling = true;
        for (Channel* channel : _activeChannels)
        {
            _currentActiveChannel = channel;
            _currentActiveChannel->handleEvent(_pollReturnTime);
        }
        _currentActiveChannel = nullptr;
        _eventHandling = false;

        doPendingFunctors();
    }
    _looping = false;
    LOGI("[EventLoop] loop exit this=%p", this);
}

void EventLoop::doPendingFunctors()
{
    std::vector<Functor> functors;
    _callingPendingFunctors = true;
  
    {
    std::unique_lock<std::mutex> lock(_mutex);
    functors.swap(_pendingFunctors);
    }
  
    for (const Functor& functor : functors)
    {
      functor();
    }
    _callingPendingFunctors = false;
}

TimerId EventLoop::runAt(Timestamp time, TimerCallback cb)
{
  LOGI("[EventLoop] runAt this=%p when=%lld",
       this,
       static_cast<long long>(time.microSecondsSinceEpoch()));
  return _timerQueue->addTimer(std::move(cb), time, 0.0);
}

// TimerId EventLoop::runAfter(double delay, TimerCallback cb)
// {
//      Timestamp time(addTime(Timestamp::now(), delay));
//      return runAt(time, std::move(cb));
// }

TimerId EventLoop::runEvery(double interval, TimerCallback cb)
{
  Timestamp time(addTime(Timestamp::now(), interval));
  LOGI("[EventLoop] runEvery this=%p interval=%f first_when=%lld",
       this,
       interval,
       static_cast<long long>(time.microSecondsSinceEpoch()));
  return _timerQueue->addTimer(std::move(cb), time, interval);
}

void EventLoop::cancel(TimerId timerId)
{
    LOGI("[EventLoop] cancel timer this=%p", this);
    return _timerQueue->cancel(timerId);
}

void EventLoop::abortNotInLoopThread() const
{
    LOGE("EventLoop::abortNotInLoopThread - EventLoop %p was created in threadId=%lu, current thread id=%lu",
         this, _threadId, std::this_thread::get_id());
}
