#include "EventLoopThreadPool.h"
#include "EventLoopThread.h"
#include "EventLoop.h"
#include "base/AsyncLog.h"

using namespace net;

EventLoopThreadPool::EventLoopThreadPool() :
    _baseLoop(nullptr),
    _started(false),
    _numThreads(0),
    _next(0)
{
    
}

EventLoopThreadPool::~EventLoopThreadPool()
{

}

void EventLoopThreadPool::init(EventLoop* baseLoop, int numThreads)
{
    LOGI("EventLoopThreadPool::init baseLoop=%p numThreads=%d", baseLoop, numThreads);
    _baseLoop   = baseLoop;
    _numThreads = numThreads;
}

void EventLoopThreadPool::start(const ThreadInitCallback& cb)
{
    if (_baseLoop == nullptr)
    {
        LOGE("EventLoopThreadPool::start baseLoop is nullptr");
        return;
    }

    if (_started)
    {
        LOGE("EventLoopThreadPool::start already started");
        return;
    }

    _started = true;

    for (int i = 0; i < _numThreads; i++)
    {
        std::string name = _name + std::to_string(i);
        std::unique_ptr<EventLoopThread> thread(std::make_unique<EventLoopThread>(cb, name));

        _loops.push_back(thread->startLoop());
        _threads.push_back(std::move(thread));
    }  

    if (_numThreads == 0 && cb)
    {
        cb(_baseLoop);
    }
}

void EventLoopThreadPool::stop()
{
    for (auto& thread : _threads)
    {
        thread->stopLoop();
    }
}

EventLoop* EventLoopThreadPool::getNextLoop()
{
    if (!_started)
    {
        return nullptr;
    }

    if (_loops.empty())
    {
        return nullptr;
    }

    EventLoop* loop = _baseLoop;
    loop = _loops[_next];
    ++_next;

    if (_next >= _loops.size())
    {
        _next = 0;
    }

    return loop;
}
