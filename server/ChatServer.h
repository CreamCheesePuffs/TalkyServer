#ifndef SERVER_CHATSERVER_H
#define SERVER_CHATSERVER_H

#include "net/TcpServer.h"
#include "ChatSession.h"
#include <memory>
#include <set>

using namespace net;

class ChatServer final
{
public:
    ChatServer() {}
    ~ChatServer() {}

    ChatServer(const ChatServer&) = delete;
    ChatServer operator=(const ChatServer&) = delete;

    void init(const char* ip, int port, EventLoop* loop);
    void uninit();

    void onConnected(TcpConnectionPtr conn);
    void onDisconnected(TcpConnectionPtr conn);

    bool getSessionByUserId(int32_t userId, std::shared_ptr<ChatSession>& session);

private:
    std::unique_ptr<TcpServer>                _server;
    std::atomic<int>                          _sessionId;
    std::set<std::shared_ptr<ChatSession>>    _sessions;

};

#endif