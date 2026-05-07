#ifndef NET_TCPSERVER_H
#define NET_TCPSERVER_H

#include "base/Platform.h"
#include "Callbacks.h"
#include "InetAddress.h"
#include <map>
#include <string>
#include <memory>
#include <atomic>

namespace net
{
class Acceptor;
class EventLoop;
class EventLoopThreadPool;

class TcpServer
{
public:
    TcpServer(EventLoop* loop, 
              const InetAddress& listenAddr, 
              const std::string& nameArg,
              bool  reuseport = true);
    ~TcpServer();

    void start(int workerThreadCount = 4);
    void stop();
    void setConnectionCallback(const ConnectionCallback& cb) { _connectionCallback = cb; }
    void setMessageCallback(const MessageCallback& cb) { _messageCallback = cb; }
    void setWriteCompleteCallback(const WriteCompleteCallback& cb) { _writeCompleteCallback = cb; }
    void setThreadInitCallback(const ThreadInitCallback& cb) { _threadInitCallback = cb; }



private:
    
    void removeConnection(const TcpConnectionPtr& conn);
    void removeConnectionInLoop(const TcpConnectionPtr& conn);
    void newConnection(socket_t sockfd, const InetAddress& peerAddr);
    void newConnectionInLoop(socket_t sockfd, const InetAddress& peerAddr);

    using ConnectionMap = std::map<std::string, TcpConnectionPtr>;

    EventLoop*                           _loop;
    const std::string                    _name;
    const std::string                    _hostport;

    std::unique_ptr<Acceptor>            _acceptor;
    std::unique_ptr<EventLoopThreadPool> _eventLoopThreadPool;
    ConnectionCallback                   _connectionCallback;
    MessageCallback                      _messageCallback;
    WriteCompleteCallback                _writeCompleteCallback;
    ThreadInitCallback                   _threadInitCallback;

    std::atomic<bool>                    _started;
    int                                  _nextConnId;
    ConnectionMap                        _connections;
};

} // namespace net

#endif // NET_TCPSERVER_H
