#ifndef SERVER_TCPSSESSION_H
#define SERVER_TCPSSESSION_H

#include "net/TcpConnection.h"

using namespace net;

class TcpSession
{
public:
    TcpSession(TcpConnectionPtr conn);
    ~TcpSession();

    TcpSession(const TcpSession&) = delete;
    TcpSession& operator=(const TcpSession&) = delete;

    TcpConnectionPtr getConnection()
    {
        if (_conn.expired())
            return nullptr;
        return _conn.lock();
    }

    void send(const std::string& msg);
    void send(const char* msg, int32_t len);

private:
    std::weak_ptr<TcpConnection> _conn;
};


#endif