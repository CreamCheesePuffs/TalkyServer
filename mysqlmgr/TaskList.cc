#include "TaskList.h"
#include <string.h>
#include "../base/AsyncLog.h"

CTaskList::CTaskList() : _readIndex(0), _writeIndex(0)
{
    memset(_taskNodes, 0, sizeof(_taskNodes));
}

CTaskList::~CTaskList(void)
{
    for (int i = 0; i < MAX_TASK_NUM; i++)
    {
        delete _taskNodes[i];
    }
}

bool CTaskList::push(IMysqlTask* poTask)
{

    uint16_t usNextIndex = static_cast<uint16_t>((_writeIndex + 1) % MAX_TASK_NUM);
    if (usNextIndex == _readIndex)
    {
        // getchar();
        //LOGE << "mysql task list full (read : " << _readIndex << ", write : " << _writeIndex << ")";
        return false;
    }

    _taskNodes[_writeIndex] = poTask;
    _writeIndex = usNextIndex;

    return true;
}

IMysqlTask* CTaskList::pop()
{
    if (_writeIndex == _readIndex)
    {
        return NULL;
    }
    IMysqlTask* pTask = _taskNodes[_readIndex];
    _readIndex = static_cast<uint16_t>((_readIndex + 1) % MAX_TASK_NUM);

    return pTask;
}


