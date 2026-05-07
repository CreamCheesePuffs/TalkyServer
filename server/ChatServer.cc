#include "ChatServer.h"
#include "net/TcpServer.h"
#include "net/TcpConnection.h"
#include "base/AsyncLog.h"

using namespace net;

void ChatServer::init(const char* ip, int port, EventLoop* loop)
{
    InetAddress listenAddr(ip, port);
    LOGI("ChatServer::init listenAddr={%s}", listenAddr.toIpPort().c_str());

    _server.reset(new TcpServer(loop, listenAddr, "ChatServer"));
    _server->setConnectionCallback(std::bind(&ChatServer::onConnected, this, std::placeholders::_1));
    _server->start();
}

void ChatServer::uninit()
{
    LOGI("ChatServer::uninit");
    _server->stop();
}

void ChatServer::onConnected(TcpConnectionPtr conn)
{
    if (conn->connected())
    {
        LOGI("ChatServer::onConnected conn={%s}", conn->getName().c_str());
    
        ++_sessionId;
        std::shared_ptr<ChatSession> session = std::make_shared<ChatSession>(conn, _sessionId);
        conn->setMessageCallback(std::bind(&ChatSession::onRead, session.get(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        _sessions.insert(session);
    }
    else
    {
        onDisconnected(conn);
    }
}

void ChatServer::onDisconnected(TcpConnectionPtr conn)
{
    for (auto& _session : _sessions)
    {
        if (_session->getConnection() == conn)
        {
            _sessions.erase(_session);
            break;
        }
    }
}

bool ChatServer::getSessionByUserId(int32_t userId, std::shared_ptr<ChatSession>& session)
{
    for (auto& _session : _sessions)
    {
        if (_session->getUserId() == userId)
        {
            session = _session;
            return true;
        }
    }
    return false;
}
