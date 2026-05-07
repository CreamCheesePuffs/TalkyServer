#ifndef NET_EVENTLOOPTHREAD_H
#define NET_EVENTLOOPTHREAD_H

#include "Callbacks.h"
#include <functional>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <string>
#include <thread>

namespace net
{
class EventLoop;
class EventLoopThread
{
public:


    EventLoopThread(const ThreadInitCallback& cb = ThreadInitCallback(), 
                    const std::string& name = std::string());
    ~EventLoopThread();

    EventLoop* startLoop();
    void threadFunc();
    void stopLoop();

private:
    EventLoop*                   _loop;
    bool                         _exiting;
    std::unique_ptr<std::thread> _thread;
    std::mutex                   _mutex;
    std::condition_variable      _cond;
    ThreadInitCallback           _threadInitCallback;
    std::string                  _name;

};
}


#endif