#pragma once

#include <condition_variable>
#include <thread>

#include "../mysqlapi/DatabaseMysql.h"
#include "MysqlTask.h"
#include "TaskList.h"

class CMysqlThrd
{
public:
    CMysqlThrd(void);
    ~CMysqlThrd(void);

    void Run();

    bool start(const std::string& host, const std::string& user, const std::string& pwd, const std::string& dbname);
    void stop();
    bool addTask(IMysqlTask* poTask)
    {
        return _taskQueue.push(poTask);
    }

    IMysqlTask* getReplyTask(void)
    {
        return _replyTaskQueue.pop();
    }

protected:
    bool init();
    void mainLoop();
    void uninit();

private:
    bool                                 _terminate;
    std::unique_ptr<std::thread>         _thread;
    bool                                 _started;
    CDatabaseMysql* _conn;
    CTaskList                            _taskQueue;
    CTaskList                            _replyTaskQueue;

    std::mutex                           _mutex;
    std::condition_variable              _cond;
};
