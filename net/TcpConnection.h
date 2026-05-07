#ifndef NET_TCPCONNECTION_H
#define NET_TCPCONNECTION_H


#include "base/Platform.h"
#include "Callbacks.h"
#include "Buffer.h"
#include "InetAddress.h"
#include <memory>
#include <string>

namespace net
{
class Buffer;
class EventLoop;
class Socket;
class InetAddress;
class Channel;

class TcpConnection : public std::enable_shared_from_this<TcpConnection>
{
public:
    TcpConnection(EventLoop* loop, 
                  const std::string& name, 
                  socket_t sockfd, 
                  const InetAddress& localAddr, 
                  const InetAddress& peerAddr);
    ~TcpConnection();

    // void send(const char* msg, size_t len);
    // void send(const std::string& message);
    // 
    void shutdown();
    void forceClose();

    // reading or not
    void startRead();
    void stopRead();

    void setConnectionCallback(const ConnectionCallback& callback) { _connectionCallback = callback; }
    void setMessageCallback(const MessageCallback& callback) { _messageCallback = callback; }
    void setWriteCompleteCallback(const WriteCompleteCallback& callback) { _writeCompleteCallback = callback; }
    void setHighWaterMarkCallback(const HighWaterMarkCallback& callback) { _highWaterMarkCallback = callback; }
    void setCloseCallback(const CloseCallback& callback) { _closeCallback = callback; }

    void connectEstablished();
    void connectDestroyed();
    bool connected() { return _state == kConnected; }
    void send(const std::string& msg);
    std::string getName() const { return _name; }
    EventLoop*  getLoop() const { return _loop; }

    static constexpr size_t kHighWaterMark = 64 * 1024 * 1024;

private:
    enum  eState {kDisconnected, kConnecting, kConnected, kDisconnecting};

    void handleRead(Timestamp receiveTime);
    void handleWrite();
    void handleClose();
    void handleError();
    void sendInLoop(const std::string& message);
    void sendInLoop(const void* msg, size_t len);
    void shutdownInLoop();
    void forceCloseInLoop();
    void setTcpNoDelay();

    void startReadInLoop();
    void stopReadInLoop();
    
    void send(const void* msg, size_t len);
    void send(Buffer* buffer);

    void setState(eState state) { _state = state; }

    EventLoop*                 _loop;
    std::string                _name;
    std::unique_ptr<Socket>    _socket;
    std::unique_ptr<Channel>   _channel;
    InetAddress                _localAddr;
    InetAddress                _peerAddr;
    Buffer                     _inputBuffer;
    Buffer                     _outputBuffer;
    size_t                     _highWaterMark;
    // int                        _errorCode;
    eState                     _state;
    
    ConnectionCallback         _connectionCallback;
    MessageCallback            _messageCallback;
    WriteCompleteCallback      _writeCompleteCallback;
    HighWaterMarkCallback      _highWaterMarkCallback;
    CloseCallback              _closeCallback;
    
};

} // namespace net

#endif // NET_TCPCONNECTION_H
