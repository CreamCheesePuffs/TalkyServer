#include "TcpConnection.h"
#include "EventLoop.h"
#include "Channel.h"
#include "Socket.h"
#include "SocketsOps.h"
#include "base/Timestamp.h"
#include "base/AsyncLog.h"

using namespace net;

TcpConnection::TcpConnection(EventLoop* loop, 
                             const std::string& name, 
                             socket_t sockfd, 
                             const InetAddress& localAddr, 
                             const InetAddress& peerAddr) :
  _state(kConnecting),
  _loop(loop),
  _name(name),
  _socket(std::make_unique<Socket>(sockfd)),
  _channel(std::make_unique<Channel>(loop, sockfd)),
  _localAddr(localAddr),
  _peerAddr(peerAddr),
  _highWaterMark(64*1024*1024)
{
    LOGI("[TcpConnection] ctor this=%p name=%s fd=%d local=%s peer=%s",
         this,
         _name.c_str(),
         sockfd,
         _localAddr.toIpPort().c_str(),
         _peerAddr.toIpPort().c_str());
    _channel->setReadCallback(std::bind(&TcpConnection::handleRead, this, std::placeholders::_1));
    _channel->setWriteCallback(std::bind(&TcpConnection::handleWrite, this));
    _channel->setCloseCallback(std::bind(&TcpConnection::handleClose, this));
    _channel->setErrorCallback(std::bind(&TcpConnection::handleError, this));

    _socket->setKeepAlive(true);
}

TcpConnection::~TcpConnection()
{
    LOGI("[TcpConnection] dtor this=%p name=%s", this, _name.c_str());
}

void TcpConnection::startRead()
{
    LOGI("[TcpConnection] startRead name=%s", _name.c_str());
    _loop->runInLoop(
        std::bind(&TcpConnection::startReadInLoop, this)
    );
}

void TcpConnection::startReadInLoop()
{
    _loop->assertInLoopThread();
    _channel->enableReading();
}

void TcpConnection::stopRead()
{
    LOGI("[TcpConnection] stopRead name=%s", _name.c_str());
    _loop->runInLoop(
        std::bind(&TcpConnection::stopReadInLoop, this)
    );
}

void TcpConnection::stopReadInLoop()
{
    _loop->assertInLoopThread();
    _channel->disableReading();
}

void TcpConnection::send(const void* msg, size_t len)
{
    send(std::string(static_cast<const char*>(msg)));
}

void TcpConnection::send(const std::string& msg)
{
    LOGI("[TcpConnection] send string name=%s len=%zu", _name.c_str(), msg.size());
    if (_state == kConnected) 
    {
        if (_loop->isInLoopThread()) 
        {
            sendInLoop(msg);
        }
        else
        {
            _loop->runInLoop(std::bind(
                static_cast<void (TcpConnection::*)(const std::string&)>(&TcpConnection::sendInLoop), this, msg
            )); // remark
        }
    }
}

void TcpConnection::send(Buffer* buff)
{
    if (_state == kConnected) 
    {
        if (_loop->isInLoopThread()) 
        {
            sendInLoop(buff->peek(), buff->readableBytes());
            buff->retrieveAll();
        }
        else 
        {
            _loop->runInLoop(std::bind(
                static_cast<void (TcpConnection::*)(const void*, size_t)>(&TcpConnection::sendInLoop), this, (void*)buff->peek(), buff->readableBytes()
            ));
        }
    }
}

void TcpConnection::sendInLoop(const std::string& msg)
{
    sendInLoop(msg.c_str(), msg.size());
}

void TcpConnection::sendInLoop(const void* msg, size_t len)
{
    LOGI("[TcpConnection] sendInLoop name=%s len=%zu", _name.c_str(), len);
    ssize_t writtenBytes = 0;
    size_t  remainingBytes = len;

    bool   faultError = false;

    if (_state == kDisconnected)
    {
        // log
        return;
    }

    // if no thing in output queue, try writing directly.
    if (!_channel->isWriting() && _outputBuffer.readableBytes() == 0) 
    {
        writtenBytes = sockets::write(_channel->fd(), msg, len);

        if (writtenBytes > 0) 
        {
            remainingBytes = len - writtenBytes;
            if (remainingBytes == 0 && _writeCompleteCallback)
            {
                _loop->queueInLoop(std::bind(_writeCompleteCallback, shared_from_this()));
            }
        }
        else 
        {
            writtenBytes = 0;
            if (errno != EWOULDBLOCK) 
            {
                if (errno == EPIPE || errno == ECONNRESET) 
                {
                    faultError = true;
                }
            }
        }
    }

    if (!faultError && remainingBytes) 
    {
        size_t oldLen = _outputBuffer.readableBytes();
        if (oldLen + remainingBytes >= _highWaterMark && 
            oldLen < _highWaterMark &&
            _highWaterMarkCallback) 
        {
            _loop->queueInLoop(std::bind(_highWaterMarkCallback, shared_from_this(), oldLen +  remainingBytes));
        }
        _outputBuffer.append((const char*)(msg) + writtenBytes, remainingBytes);


        if (!_channel->isWriting()) 
        {
            _channel->enableWriting();
        }
    }
}

void TcpConnection::shutdown()
{
    LOGI("[TcpConnection] shutdown name=%s", _name.c_str());
    if (_state == kConnected)
    {
        setState(kDisconnecting);
        _loop->runInLoop(std::bind(
            &TcpConnection::shutdownInLoop, this)
        );
    }
}

void TcpConnection::shutdownInLoop()
{
    _loop->assertInLoopThread();

    if (!_channel->isWriting())
    {
        // we are not writing
        _socket->shutdownWrite();
    }
}

void TcpConnection::forceClose()
{
    LOGI("[TcpConnection] forceClose name=%s", _name.c_str());
    if (_state == kConnecting || _state == kConnected)
    {
        setState(kDisconnecting);
        _loop->queueInLoop(
            std::bind(&TcpConnection::forceCloseInLoop, this)
        );
    }
}

void TcpConnection::forceCloseInLoop()
{
    _loop->assertInLoopThread();

    if (_state == kConnected || _state == kConnecting)
    {
        handleClose();
    }
}

void TcpConnection::setTcpNoDelay()
{
    _socket->setTcpNoDelay(true);
}

void TcpConnection::connectEstablished()
{
    _loop->assertInLoopThread();
    LOGI("[TcpConnection] connectEstablished name=%s", _name.c_str());

    setState(kConnected);
    _channel->enableReading();
    _connectionCallback(shared_from_this());
}

void TcpConnection::connectDestroyed()
{
    _loop->assertInLoopThread();
    LOGI("[TcpConnection] connectDestroyed name=%s", _name.c_str());

    if (_state == kConnected)
    {
        setState(kDisconnected);
        _channel->disableAll();
        _connectionCallback(shared_from_this());
    }
    _channel->remove();
}

void TcpConnection::handleRead(Timestamp receiveTime)
{
    _loop->assertInLoopThread();
    LOGI("[TcpConnection] handleRead name=%s ts=%lld",
         _name.c_str(),
         static_cast<long long>(receiveTime.microSecondsSinceEpoch()));

    // int errno = 0;
    int savedErrno = 0;
    ssize_t n = _inputBuffer.readFd(_channel->fd(), &savedErrno);
    if (n > 0) 
    {
        LOGI("[TcpConnection] read n=%zd name=%s", n, _name.c_str());
        _messageCallback(shared_from_this(), _inputBuffer, receiveTime);
    }
    else if (n == 0) 
    {
        LOGI("[TcpConnection] peer closed name=%s", _name.c_str());
        // _closeCallback(shared_from_this());
        handleClose();
    }
    else 
    {
        LOGE("[TcpConnection] read error name=%s errno=%d", _name.c_str(), savedErrno);
        // if ()
        // log
        handleError();
    }
}

void TcpConnection::handleWrite()
{
    _loop->assertInLoopThread();
    LOGI("[TcpConnection] handleWrite name=%s", _name.c_str());

    if (_channel->isWriting())
    {
        ssize_t n = sockets::write(_socket->getSocket(), _outputBuffer.peek(), _outputBuffer.readableBytes());

        if (n > 0)
        {
            if (_outputBuffer.writableBytes() == 0)
            {
                _channel->disableWriting();
                if (_writeCompleteCallback)
                {
                    _loop->queueInLoop(
                        std::bind(_writeCompleteCallback, shared_from_this())
                    );
                }
                if (_state == kDisconnecting)
                {
                    shutdownInLoop();
                }
            }
        }
        else
        {
            // log 
            // send error

        }
    }
    else
    {
        // log
        // conn down
    }

}

void TcpConnection::handleClose()
{
    _loop->assertInLoopThread();
    LOGI("[TcpConnection] handleClose name=%s", _name.c_str());

    if (_state == kDisconnected || _state == kDisconnecting)
    {
        // log
        return;
    }

    // we don't close fd, leave it to dtor, so we can find leaks easily.
    setState(kDisconnected);
    _channel->disableAll();

    TcpConnectionPtr guardThis(shared_from_this());
    _connectionCallback(guardThis);
    _closeCallback(guardThis);
}

void TcpConnection::handleError()
{
    LOGE("[TcpConnection] handleError name=%s", _name.c_str());
}



