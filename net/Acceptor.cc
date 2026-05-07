#include "Acceptor.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "SocketsOps.h"
#include "base/AsyncLog.h"
 
using namespace net;

Acceptor::Acceptor(EventLoop* loop, const InetAddress& listenAddr, bool reuseport) :
    _loop(loop),
    _acceptSocket(sockets::createNonblockOrDie()),
    _acceptChannel(loop, _acceptSocket.getSocket()),
    _listening(false)
{
    LOGI("[Acceptor] ctor this=%p fd=%d listen=%s",
         this,
         _acceptSocket.getSocket(),
         listenAddr.toIpPort().c_str());
    _acceptSocket.setReuseAddr(true);
    _acceptSocket.setReusePort(reuseport);
    _acceptSocket.bindAddress(listenAddr);
    _acceptChannel.setReadCallback(std::bind(&Acceptor::handleRead, this));

}

Acceptor::~Acceptor()
{
    LOGI("[Acceptor] dtor this=%p fd=%d", this, _acceptSocket.getSocket());
    _acceptChannel.disableAll();
    _acceptChannel.remove();
}

void Acceptor::listen()
{
    // assertInLoop
    LOGI("[Acceptor] listen this=%p fd=%d", this, _acceptSocket.getSocket());
    _listening = true;
    _acceptSocket.listen();
    _acceptChannel.enableReading();
}

void Acceptor::handleRead()
{
    // assertInLoop
    LOGI("[Acceptor] handleRead this=%p", this);
    InetAddress peerAddr;
    socket_t connfd = _acceptSocket.accept(peerAddr);
    if (connfd >= 0)
    {
        LOGI("[Acceptor] accepted fd=%d peer=%s", connfd, peerAddr.toIpPort().c_str());
        if (_newConnectionCallback)
        {
            _newConnectionCallback(connfd, peerAddr);
        }
        else
        {
            LOGW("[Acceptor] no callback, close fd=%d", connfd);
            sockets::closeSocket(connfd);
        }
    }
    else
    {
        LOGE("[Acceptor] accept failed");
    }
}
