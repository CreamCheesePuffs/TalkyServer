#pragma once

#include "MysqlTask.h"
#include "MysqlThrd.h"

class CMysqlThrdMgr
{
public:
    CMysqlThrdMgr(void);
    virtual ~CMysqlThrdMgr(void);

public:
    bool init(const std::string& host, const std::string& user, const std::string& pwd, const std::string& dbname);
    bool addTask(uint32_t dwHashID, IMysqlTask* poTask);
    bool addTask(IMysqlTask* poTask)
    {
        return _mysqlThreads[_threadsCount].addTask(poTask);
    }

    inline uint32_t getTableHashID(uint32_t dwHashID) const
    {
        return dwHashID % _threadsCount;
    }

    bool processReplyTask(int32_t nCount);
    static uint32_t getThreadsCount()
    {
        return _threadsCount;
    }

protected:
    static const uint32_t _threadsCount = 9;
    CMysqlThrd            _mysqlThreads[_threadsCount+1];
};


