#ifndef NET_CALLBACKS_H
#define NET_CALLBACKS_H

#include "base/Timestamp.h"
#include <memory>
#include <functional>

namespace net
{
class TcpConnection;
class Buffer;
class EventLoop;

using ThreadInitCallback    = std::function<void(EventLoop*)>;

using TcpConnectionPtr      = std::shared_ptr<TcpConnection>;
using ConnectionCallback    = std::function<void(const TcpConnectionPtr&)>;
using MessageCallback       = std::function<void(const TcpConnectionPtr&, Buffer&, Timestamp)>;
using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>;
using HighWaterMarkCallback = std::function<void(const TcpConnectionPtr&, size_t)>;
using CloseCallback         = std::function<void(const TcpConnectionPtr&)>;

} // namespace net

#endif // NET_CALLBACKS_H
