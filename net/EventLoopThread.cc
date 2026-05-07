#include "EventLoopThread.h"
#include "EventLoop.h"

using namespace net;


EventLoopThread::EventLoopThread(const ThreadInitCallback& cb, const std::string& name) :
    _loop(nullptr),
    _exiting(false),
    _name(name),
    _threadInitCallback(cb)
    // _thread(std::make_unique<std::thread>(std::bind(&EventLoopThread::threadFunc, this)))
{

}

EventLoopThread::~EventLoopThread()
{
    _exiting = true;

    if (_loop != nullptr)
    {
        _loop->quit();
        _thread->join();
    }
}

EventLoop* EventLoopThread::startLoop()
{
    // _thread.reset(new std::thread(&EventLoopThread::threadFunc, this));
    _thread = std::make_unique<std::thread>(&EventLoopThread::threadFunc, this);
    {
        std::unique_lock<std::mutex> lock(_mutex);
        while (_loop == nullptr) 
        {
            _cond.wait(lock);
        }
    }

    return _loop;
}

void EventLoopThread::stopLoop()
{
    if (!_exiting && _loop != nullptr)
    {
        _loop->quit();
    }
    _thread->join();
}

void EventLoopThread::threadFunc()
{
    EventLoop loop;

    if (_threadInitCallback)
    {
        _threadInitCallback(&loop);
    }

    {
        std::unique_lock<std::mutex> lock(_mutex);
        _loop = &loop;
        _cond.notify_all();
    }
    loop.loop();
    _loop = nullptr;
}
