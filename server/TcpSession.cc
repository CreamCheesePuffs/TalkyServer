#include "TcpSession.h"
#include "net/TcpConnection.h"
#include "Msg.h"
#include "base/AsyncLog.h"
#include "base/ProtocolStream.h"
#include "base/Zlib.h"

TcpSession::TcpSession(TcpConnectionPtr conn) : _conn(conn) 
{

}

TcpSession::~TcpSession()
{

}

void TcpSession::send(const std::string& msg)
{
    send(msg.c_str(), msg.size());
}

void TcpSession::send(const char* msg, int32_t len)
{
    std::string originalMsg(msg, len);
    std::string compressedMsg;

    if (!Compress(originalMsg, compressedMsg))
    {
        LOGE("TcpSession::send Compress failed, originalMsg: %s", originalMsg.c_str());
        return;
    }

    MsgHeader header;
    header.compressflag = 1;
    header.originsize = originalMsg.size();
    header.compresssize = compressedMsg.size();

    std::string outbuf;
    outbuf.append(reinterpret_cast<char*>(&header), sizeof(header));
    outbuf.append(compressedMsg);

    if (_conn.expired())
    {
        LOGI("TcpSession::send conn expired");
        return;
    }

    auto conn = _conn.lock();
    if (conn)
    {
        conn->send(outbuf);
    }
}
