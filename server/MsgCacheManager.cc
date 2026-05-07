#include "MsgCacheManager.h"
#include "base/AsyncLog.h"

MsgCacheManager::MsgCacheManager()
{
}

MsgCacheManager::~MsgCacheManager()
{
}

bool MsgCacheManager::addNotifyMsgCache(int32_t userid, const std::string &cache)
{
    std::lock_guard<std::mutex> guard(_mtNotifyMsgCache);
    NotifyMsgCache nc;
    nc.userid = userid;
    nc.notifymsg.append(cache.c_str(), cache.length());
    ;
    _listNotifyMsgCache.push_back(nc);
    LOGI("append notify msg to cache, userid: %d, , _mapNotifyMsgCache.size(): %d, cache length: %d", userid, _listNotifyMsgCache.size(), cache.length());

    // TODO: 存盘或写入数据库以防止程序崩溃丢失

    return true;
}

void MsgCacheManager::getNotifyMsgCache(int32_t userid, std::list<NotifyMsgCache> &cached)
{
    std::lock_guard<std::mutex> guard(_mtNotifyMsgCache);
    for (auto iter = _listNotifyMsgCache.begin(); iter != _listNotifyMsgCache.end();)
    {
        if (iter->userid == userid)
        {
            cached.push_back(*iter);
            iter = _listNotifyMsgCache.erase(iter);
        }
        else
        {
            iter++;
        }
    }

    LOGI("get notify msg cache, userid: %d, , _mapNotifyMsgCache.size(): %d, cached size: %d", userid, _listNotifyMsgCache.size(), cached.size());
}

bool MsgCacheManager::addChatMsgCache(int32_t userid, const std::string &cache)
{
    std::lock_guard<std::mutex> guard(_mtChatMsgCache);
    ChatMsgCache c;
    c.userid = userid;
    c.chatmsg.append(cache.c_str(), cache.length());
    _listChatMsgCache.push_back(c);
    LOGI("append chat msg to cache, userid: %d, _listChatMsgCache.size(): , cache length: %d", userid, _listChatMsgCache.size(), cache.length());
    // TODO: 存盘或写入数据库以防止程序崩溃丢失

    return true;
}

void MsgCacheManager::getChatMsgCache(int32_t userid, std::list<ChatMsgCache> &cached)
{
    std::lock_guard<std::mutex> guard(_mtChatMsgCache);
    for (auto iter = _listChatMsgCache.begin(); iter != _listChatMsgCache.end();)
    {
        if (iter->userid == userid)
        {
            cached.push_back(*iter);
            iter = _listChatMsgCache.erase(iter);
        }
        else
        {
            iter++;
        }
    }

    LOGI("get chat msg cache, userid: %d, _listChatMsgCache.size(): %d, cached size: %d", userid, _listChatMsgCache.size(), cached.size());
}
