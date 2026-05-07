#ifndef SERVER_MSG_CACHE_MANAGER_H
#define SERVER_MSG_CACHE_MANAGER_H

#include <list>
#include <stdint.h>
#include <string>
#include <mutex> 

struct NotifyMsgCache
{
    int32_t     userid;
    std::string notifymsg;  
};

struct ChatMsgCache
{
    int32_t     userid;
    std::string chatmsg;
};

class 
MsgCacheManager final
{
public:
    MsgCacheManager();
    ~MsgCacheManager();

    MsgCacheManager(const MsgCacheManager& rhs) = delete;
    MsgCacheManager& operator =(const MsgCacheManager& rhs) = delete;

    bool addNotifyMsgCache(int32_t userid, const std::string& cache);
    void getNotifyMsgCache(int32_t userid, std::list<NotifyMsgCache>& cached);

    bool addChatMsgCache(int32_t userid, const std::string& cache);
    void getChatMsgCache(int32_t userid, std::list<ChatMsgCache>& cached);


private:
    std::list<NotifyMsgCache>       _listNotifyMsgCache;    //通知类消息缓存，比如加好友消息
    std::mutex                      _mtNotifyMsgCache;
    std::list<ChatMsgCache>         _listChatMsgCache;      //聊天消息缓存
    std::mutex                      _mtChatMsgCache;
};


#endif
