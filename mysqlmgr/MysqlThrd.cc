#include "MysqlThrd.h"
#include <functional> //for std::bind
#include "../base/AsyncLog.h"


CMysqlThrd::CMysqlThrd(void)
{
    _terminate = false;

    _started = false;
    _conn = NULL;
}

CMysqlThrd::~CMysqlThrd(void)
{
}

void CMysqlThrd::Run()
{
    mainLoop();
    uninit();

    if (NULL != _thread)
    {
        _thread->join();
    }
}

bool CMysqlThrd::start(const std::string& host, const std::string& user, const std::string& pwd, const std::string& dbname)
{
    _conn = new CDatabaseMysql();

    if (NULL == _conn)
    {
        //LOG_FATAL << "CMysqlThrd::Start, Cannot open database";
        return false;
    }

    if (_conn->initialize(host, user, pwd, dbname) == false)
    {
        return false;
    }

    return init();
}

void CMysqlThrd::stop()
{
    if (_terminate)
    {
        return;
    }
    _terminate = true;
    _thread->join();
}

bool CMysqlThrd::init()
{
    if (_started)
    {
        return true;
    }

    // 启动线程
    _thread.reset(new std::thread(std::bind(&CMysqlThrd::mainLoop, this)));

    {
        std::unique_lock<std::mutex> lock(_mutex);
        while (_started == false)
        {
            _cond.wait(lock);
        }
    }

    return true;
}

void CMysqlThrd::uninit()
{
    //_conn->Close();
}

void CMysqlThrd::mainLoop()
{
    _started = true;

    {
        std::unique_lock<std::mutex> lock(_mutex);
        _cond.notify_all();
    }

    IMysqlTask* poTask;

    while (!_terminate)
    {
        if (NULL != (poTask = _taskQueue.pop()))
        {
            poTask->execute(_conn);
            _replyTaskQueue.push(poTask);
            continue;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}
