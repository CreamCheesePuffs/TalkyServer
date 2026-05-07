#pragma once

#include "MysqlTask.h"
#include <stdint.h>

#define MAX_TASK_NUM 1000

class CTaskList
{
public:
    CTaskList();
    ~CTaskList(void);

    bool push(IMysqlTask* poTask);                  // �߼��߳��޸� 
    IMysqlTask* pop();				                // ���ݿ��߳��޸� 

private:
	uint16_t            _readIndex;               // ���ݿ��߳��޸� 
	uint16_t            _writeIndex;              // �߼��߳��޸�
    IMysqlTask*         _taskNodes[MAX_TASK_NUM];
};



