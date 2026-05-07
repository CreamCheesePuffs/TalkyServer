#include "TcpServer.h"
#include "Acceptor.h"
#include "EventLoop.h"
#include "EventLoopThreadPool.h"
#include "InetAddress.h"
#include "TcpConnection.h"
#include "base/AsyncLog.h"
#include <memory>
#include <string>

using namespace net;

TcpServer::TcpServer(EventLoop* loop, 
                     const InetAddress& listenAddr, 
                     const std::string& name,
                     bool  reuseport) :
    _loop(loop),
    _name(name),
    _hostport(listenAddr.toIpPort()),
    _acceptor(std::make_unique<Acceptor>(_loop, listenAddr, reuseport)),
    _started(false),
    _nextConnId(1)
{
    LOGI("[TcpServer] ctor this=%p name=%s listen=%s", this, _name.c_str(), _hostport.c_str());
    _acceptor->setNewConnectionCallback(std::bind(&TcpServer::newConnection, this, std::placeholders::_1, std::placeholders::_2));
}

TcpServer::~TcpServer()
{
    LOGI("[TcpServer] dtor this=%p name=%s", this, _name.c_str());
    stop();
}

void TcpServer::start(int workerThreadCount)
{
    LOGI("[TcpServer] start this=%p workers=%d", this, workerThreadCount);
    if (_started)
    {
        LOGW("[TcpServer] already started this=%p", this);
        return;
    }

    _eventLoopThreadPool.reset(new EventLoopThreadPool());
    _eventLoopThreadPool->init(_loop, workerThreadCount);
    _eventLoopThreadPool->start();

    _loop->runInLoop(std::bind(&Acceptor::listen, _acceptor.get()));

    _started = true;
}

void TcpServer::stop()
{
    LOGI("[TcpServer] stop this=%p started=%d conn_count=%zu",
         this,
         _started ? 1 : 0,
         _connections.size());
    if (!_started)
    {
        return;
    }

    for (auto it : _connections)
    {
        TcpConnectionPtr conn = it.second;
        it.second.reset();
        conn->getLoop()->runInLoop(std::bind(&TcpConnection::connectDestroyed, conn));
        conn.reset();
    }
}

void TcpServer::newConnection(socket_t sockfd, const InetAddress& peerAddr)
{
    _loop->assertInLoopThread();
    LOGI("[TcpServer] newConnection this=%p fd=%d peer=%s",
         this,
         sockfd,
         peerAddr.toIpPort().c_str());

    EventLoop* loop = _eventLoopThreadPool->getNextLoop();
    std::string connName = _hostport + "#" + std::to_string(_nextConnId);
    _nextConnId++;

    InetAddress localAddr(sockets::getLocalAddr(sockfd));
    TcpConnectionPtr conn(new TcpConnection(loop, connName, sockfd, localAddr, peerAddr));

    _connections[connName] = conn;
    LOGI("[TcpServer] add connection name=%s total=%zu", connName.c_str(), _connections.size());
    conn->setConnectionCallback(_connectionCallback);
    conn->setMessageCallback(_messageCallback);
    conn->setWriteCompleteCallback(_writeCompleteCallback);
    conn->setCloseCallback(std::bind(&TcpServer::removeConnection, this, std::placeholders::_1));

    loop->runInLoop(std::bind(&TcpConnection::connectEstablished, conn)); // todo
}

void TcpServer::removeConnection(const TcpConnectionPtr& conn)
{
    // _loop->assertInLoopThread();
    LOGI("[TcpServer] removeConnection schedule this=%p name=%s",
         this,
         conn->getName().c_str());
    _loop->runInLoop(std::bind(&TcpServer::removeConnectionInLoop, this, conn));
}

void TcpServer::removeConnectionInLoop(const TcpConnectionPtr& conn)
{
    _loop->assertInLoopThread();
    LOGI("[TcpServer] removeConnectionInLoop this=%p name=%s",
         this,
         conn->getName().c_str());
    size_t n = _connections.erase(conn->getName());
    
    if (n != 1)
    {
        LOGE("[TcpServer] remove failed name=%s erased=%zu", conn->getName().c_str(), n);
        return;
    }
    LOGI("[TcpServer] remove success name=%s remain=%zu",
         conn->getName().c_str(),
         _connections.size());

    EventLoop* ioLoop = conn->getLoop();
    ioLoop->queueInLoop(std::bind(&TcpConnection::connectDestroyed, conn));
}
