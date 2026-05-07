#ifndef BASE_PLATFORM_H
#define BASE_PLATFORM_H

#ifdef _WIN32

#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdint.h>

using socket_t = SOCKET;
using ssize_t  = int64_t;  // Windows 没有 ssize_t，使用 int64_t 替代

// SOCKET_ERROR 和 INVALID_SOCKET 已在 winsock2.h 中定义，无需重新定义

#define  XPOLLIN         1      // 0x0001 - 有普通数据可读（对应 Linux POLLIN）
#define  XPOLLPRI        2      // 0x0002 - 有紧急/带外数据可读（对应 Linux POLLPRI）
#define  XPOLLOUT        4      // 0x0004 - 可以写入数据（对应 Linux POLLOUT）
#define  XPOLLERR        8      // 0x0008 - 发生错误（对应 Linux POLLERR，只能出现在 revents）
#define  XPOLLHUP        16     // 0x0010 - 连接挂起/关闭（对应 Linux POLLHUP，只能出现在 revents）
#define  XPOLLNVAL       32     // 0x0020 - 文件描述符无效（对应 Linux POLLNVAL，只能出现在 revents）
#define  XPOLLRDHUP      8192   // 0x2000 - 对端关闭写端/半关闭（对应 Linux POLLRDHUP，需要 _GNU_SOURCE）

#else

#define SOCKET_ERROR   (-1)
#define INVALID_SOCKET (-1)

using socket_t = int;

#include <arpa/inet.h>       // IP地址转换函数(inet_pton, inet_ntop, htonl, ntohl等)
#include <netinet/in.h>      // Internet地址族定义( sockaddr_in, IPPROTO_TCP, INADDR_ANY等)
#include <netinet/tcp.h>     // TCP协议相关(TCP_NODELAY, TCP_KEEPIDLE等选项)
#include <netdb.h>           // 网络数据库操作(gethostbyname, getaddrinfo等)
#include <sys/socket.h>      // 套接字基础API(socket, bind, listen, accept等)

#include <unistd.h>          // POSIX标准函数(read, write, close, fork等)
#include <stdint.h>          // 固定宽度整数类型(int8_t, uint32_t等)
#include <inttypes.h>        // 格式化输入输出宏(PRIu64, SCNd32等)
#include <endian.h>          // 字节序转换函数(htobe16, le64toh等)
#include <errno.h>           // 错误码定义(errno, EAGAIN, ECONNREFUSED等)

#include <poll.h>            // poll系统调用
#include <sys/select.h>      // select系统调用
#include <sys/epoll.h>       // epoll系统调用(Linux特有)
#include <sys/eventfd.h>     // eventfd系统调用(事件通知文件描述符)

#include <dirent.h>          // 目录操作(opendir, readdir, closedir等)
#include <sys/stat.h>        // 文件状态(fstat, mkdir, 文件权限等)
#include <sys/uio.h>         // 分散/聚集IO(readv, writev, iovec结构)
#include <fcntl.h>           // 文件控制操作(open, fcntl, O_RDONLY等标志)

#include <sys/time.h>        // 时间相关(gettimeofday, timeval结构)
#include <signal.h>          // 信号处理(signal, sigaction, SIGINT等)

#include <sys/types.h>       // 基本系统数据类型(pid_t, size_t等)
#include <sys/syscall.h>     // 直接系统调用(syscall函数)

#define  XPOLLIN         POLLIN      // 0x0001 - 有普通数据可读（来自系统 POLLIN）
#define  XPOLLPRI        POLLPRI     // 0x0002 - 有紧急/带外数据可读（来自系统 POLLPRI）
#define  XPOLLOUT        POLLOUT     // 0x0004 - 可以写入数据（来自系统 POLLOUT）
#define  XPOLLERR        POLLERR     // 0x0008 - 发生错误（来自系统 POLLERR，只能出现在 revents）
#define  XPOLLHUP        POLLHUP     // 0x0010 - 连接挂起/关闭（来自系统 POLLHUP，只能出现在 revents）
#define  XPOLLNVAL       POLLNVAL    // 0x0020 - 文件描述符无效（来自系统 POLLNVAL，只能出现在 revents）
#define  XPOLLRDHUP      POLLRDHUP   // 0x2000 - 对端关闭写端/半关闭（来自系统 POLLRDHUP，需要 _GNU_SOURCE）

// epoll 控制操作宏定义
#define  XEPOLL_CTL_ADD  EPOLL_CTL_ADD  // 添加文件描述符到 epoll
#define  XEPOLL_CTL_DEL  EPOLL_CTL_DEL  // 从 epoll 中删除文件描述符
#define  XEPOLL_CTL_MOD  EPOLL_CTL_MOD  // 修改 epoll 中的文件描述符

#endif // _WIN32

#endif // BASE_PLATFORM_H
