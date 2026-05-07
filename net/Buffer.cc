#include "Buffer.h"
#include "SocketsOps.h"

using namespace net;

#define EXTRA_BUF_SIZE 65535

ssize_t Buffer::readFd(socket_t sockfd, int* savedErrno)
{
    char extraBuff[EXTRA_BUF_SIZE];
    int  writeableSize = writableBytes();

#ifdef _WIN32
    ssize_t size = sockets::read(sockfd, extraBuff, EXTRA_BUF_SIZE);
#else
    struct iovec vec[2];
    vec[0].iov_base = begin() + _writerIndex;
    vec[0].iov_len  = writeableSize;
    vec[1].iov_base = extraBuff;
    vec[1].iov_len  = EXTRA_BUF_SIZE;
    // when there is enough space in this buffer, don't read into extrabuf.
    // when extrabuf is used, we read 128k-1 bytes at most.
    int iovcnt = (writeableSize < EXTRA_BUF_SIZE) ? 2 : 1;
    ssize_t size = sockets::readv(sockfd, vec, iovcnt);
#endif
 
    if (size < 0)
    {
#ifdef _WIN32
        *savedErrno = WSAGetLastError();
#else
        *savedErrno = errno;
#endif
    }
    else
    {
#ifdef _WIN32
        append(extraBuff, size);
#else
        if (size <= writeableSize)
        {
            _writerIndex += size;
        }
        else
        {
            _writerIndex = _buffer.size();
            append(extraBuff, size - writeableSize);
        }
#endif
    }
    return size;
}
