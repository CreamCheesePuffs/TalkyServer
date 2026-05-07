#ifndef NET_EVENTLOOPTHREADPOOL_H
#define NET_EVENTLOOPTHREADLOOP_H

#include "Callbacks.h"
#include <vector>
#include <memory>
#include <string>

namespace net
{
class EventLoop;
class EventLoopThread;

class EventLoopThreadPool
{
public:
    EventLoopThreadPool();
    ~EventLoopThreadPool();

    void       init(EventLoop* baseloop, int numThreads);
    void       start(const ThreadInitCallback& cb = ThreadInitCallback());
    void       stop();
    EventLoop* getNextLoop();

private:
    using EventLoopList = std::vector<EventLoop*>;
    using EventLoopThreadList = std::vector<std::unique_ptr<EventLoopThread>>;

    EventLoop*            _baseLoop;
    std::string           _name;
    bool                  _started;
    int                   _numThreads;
    int                   _next;
  
    EventLoopList         _loops;
    EventLoopThreadList   _threads;
};

} // namespace net

#endif
