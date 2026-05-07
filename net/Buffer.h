#ifndef NET_BYTE_BUFFER_H
#define NET_BYTE_BUFFER_H

#include "base/Platform.h"
#include <algorithm>
#include <vector>
#include <string>

namespace net
{
/// A buffer class modeled after org.jboss.netty.buffer.ChannelBuffer
///
/// @code
/// +-------------------+------------------+------------------+
/// | prependable bytes |  readable bytes  |  writable bytes  |
/// |                   |     (CONTENT)    |                  |
/// +-------------------+------------------+------------------+
/// |                   |                  |                  |
/// 0      <=      readerIndex   <=   writerIndex    <=     size
/// @endcode
class Buffer
{
public:
    static constexpr size_t kCheapPrepend = 8;
    static constexpr size_t kInitialSize  = 1024;

    Buffer() : _buffer(kCheapPrepend + kInitialSize), 
        _readerIndex(kCheapPrepend), _writerIndex(_readerIndex) {}

    void swap(Buffer& rhs)
    {
        _buffer.swap(rhs._buffer);
        std::swap(_readerIndex, rhs._readerIndex);
        std::swap(_writerIndex, rhs._writerIndex);
    }

    size_t readableBytes() const
    {
        return _writerIndex - _readerIndex;
    }

    size_t writableBytes() const
    {
        return _buffer.size() - _writerIndex;
    }

    size_t prependableBytes() const
    {
        return _readerIndex;
    }

    const char* peek() const
    {
        return begin() + _readerIndex;
    }

    void append(const std::string &str)
    {
        append(str.c_str(), str.size());
    }

    void append(const char* data, size_t len)
    {
        ensureWritableBytes(len);
    
        std::copy(data, data + len, begin() + _writerIndex);
        _writerIndex += len;
    }

    void ensureWritableBytes(size_t len)
    {
        if (writableBytes() < len)
        {
            makeSpace(len);
        }
    }

    // 消费已读取的数据，移动 _readerIndex
    bool retrieve(size_t len)
    {
        if (len > readableBytes())
        {
            return false;
        }
        else if (len < readableBytes())
        {
            _readerIndex += len;
        }
        else
        {
            retrieveAll();
        }
        return true;
    }

    // void retrieveInt64()
    // {
    //     retrieve(sizeof int64_t);
    // }

    // void retrieveInt32()
    // {
    //     retrieve(sizeof int32_t);
    // }

    void retrieveAll()
    {
        _readerIndex = kCheapPrepend;
        _writerIndex = _readerIndex;
    }

    std::string retrieveAllAsString()
    {
        return retrieveAsString(readableBytes());
    }

    std::string retrieveAsString(size_t len)
    {
        std::string result(peek(), len);
        retrieve(len);
        return result;
    }

    // void hasWritten(size_t len)
    // {
    //     _writerIndex += len;
    // }

    ssize_t readFd(socket_t sockfd, int* savedErrno);

private:
    const char* begin() const
    {
        return _buffer.data();
    }

    char* begin()
    {
        return &*_buffer.begin();
    }

    void makeSpace(size_t len)
    {
        if (writableBytes() + prependableBytes() < len + kCheapPrepend) // writableBytes() + prependableBytes() 表示可复用的总空间
        {
            _buffer.resize(_writerIndex + len);
        }
        else
        {
            // move readable data to the front, make space inside buffer
            size_t readable = readableBytes();
            std::copy(begin() + _readerIndex, begin() + _writerIndex, begin() + kCheapPrepend);
            _readerIndex = kCheapPrepend;
            _writerIndex = _readerIndex + readable;
        }
    }

private:
    std::vector<char> _buffer;
    size_t            _readerIndex;
    size_t            _writerIndex;
};

} // namespace net

#endif // NET_BYTE_BUFFER_H
