#include "base/AsyncLog.h"
#include "base/Singleton.h"
#include "net/EventLoop.h"
#include "server/ChatServer.h"
#include "mysqlmgr/MysqlManager.h"
#include "server/UserManager.h"
#include <string>


using namespace std;
using namespace net;

EventLoop g_mainLoop;

int main()
{
    CAsyncLog::init();

    LOGI("TalkyServer start");

    if (!Singleton<CMysqlManager>::Instance().init("127.0.0.1", "root", "123456", "talky"))
    {
        LOGE("MysqlManager init failed");
        return -1;
    }

    Singleton<UserManager>::Instance().init("127.0.0.1", "root", "123456", "talky");

    Singleton<ChatServer>::Instance().init("0.0.0.0", 12345, &g_mainLoop);
    g_mainLoop.loop();

    return 0;
}