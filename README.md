# TalkyServer

TalkyServer 是一个基于 C++17 的即时聊天服务器示例项目，包含自研 Reactor 网络库、聊天会话管理、用户与好友关系管理、离线消息缓存、MySQL 持久化、JSON 消息处理以及 zlib 压缩传输支持。

## 功能特性

- 基于 `epoll` 的 TCP 网络层，包含 `EventLoop`、`Channel`、`Poller`、`TcpServer`、`TcpConnection` 等组件。
- 支持用户注册、登录、好友搜索、添加好友、删除好友、聊天消息和心跳消息。
- 支持好友列表推送、离线通知消息缓存、离线聊天消息缓存。
- 使用 MySQL 保存用户、好友关系和聊天消息。
- 使用 JSON 表达业务数据，使用自定义二进制流封装命令、序号和包体。
- 内置 `jsoncpp-1.9.0` 和 `zlib1.2.11` 源码。

## 目录结构

```text
.
├── base/              # 基础设施：日志、时间戳、单例、协议流、zlib 封装
├── net/               # TCP 网络库：EventLoop、epoll、Buffer、Socket、TcpServer
├── server/            # 聊天服务业务逻辑：会话、用户、消息缓存、协议定义
├── mysqlapi/          # MySQL 底层访问封装
├── mysqlmgr/          # MySQL 管理、表结构检查和数据库任务线程
├── jsoncpp-1.9.0/     # jsoncpp 源码
├── zlib1.2.11/        # zlib 源码
├── test/              # 网络组件测试程序
├── create.sql         # 数据库建表脚本
└── CMakeLists.txt     # 主程序构建脚本
```

## 环境要求

建议在 Linux 或 WSL 环境构建运行。本项目网络层使用 `epoll`，当前 CMake 也默认链接 Linux 路径下的 MySQL client 库。

- CMake 3.10+
- 支持 C++17 的编译器，例如 GCC/G++
- MySQL Server
- MySQL client 开发库，例如 `libmysqlclient`
- pthread
- Boost.Test（仅构建 `test/` 测试程序时需要）

## 快速开始

### 1. 准备 MySQL

默认程序连接参数写在 `server/main.cc`：

```cpp
Singleton<CMysqlManager>::Instance().init("127.0.0.1", "root", "123456", "talky");
Singleton<UserManager>::Instance().init("127.0.0.1", "root", "123456", "talky");
```

运行前请确认本机 MySQL 中存在可用账号，或按需修改代码中的主机、用户名、密码和数据库名。

程序启动时会检查并创建数据库与表结构，也可以手动执行初始化脚本：

```bash
mysql -u root -p < create.sql
```

### 2. 构建

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

如果系统中的 `libmysqlclient.so` 不在 `/usr/lib64/mysql/libmysqlclient.so`，请修改根目录 `CMakeLists.txt` 中的 `MYSQLCLIENT_LIB` 路径。

### 3. 运行

```bash
./build/TalkyServer
```

服务默认监听：

```text
0.0.0.0:12345
```

## 协议概览

客户端请求由 `MsgHeader` 和压缩后的二进制包体组成。当前服务端读取逻辑只处理压缩包体。

### 包头

```cpp
struct MsgHeader
{
    uint32_t compressflag;
    uint32_t originsize;
    uint32_t compresssize;
    char     reserved[16];
};
```

### 二进制包体

解压后包体按以下顺序写入：

```text
int32 cmd
int32 seq
string data
[int32 targetId]  # 仅聊天消息需要
```

`data` 通常是 JSON 字符串。

### 消息类型

| 命令 | 值 | 说明 |
| --- | ---: | --- |
| `msg_type_register` | 1001 | 注册 |
| `msg_type_login` | 1002 | 登录 |
| `msg_type_logout` | 1003 | 登出 |
| `msg_type_search_friend` | 1004 | 搜索好友 |
| `msg_type_operate_friend` | 1005 | 添加或删除好友 |
| `msg_type_chat_msg` | 1006 | 聊天消息 |
| `msg_type_heartbeat` | 1007 | 心跳 |
| `msg_type_get_friendlist` | 1008 | 好友列表推送 |

## 常见业务数据

注册：

```json
{
  "username": "alice",
  "nickname": "Alice",
  "password": "123456"
}
```

登录：

```json
{
  "username": "alice",
  "password": "123456"
}
```

搜索好友：

```json
{
  "username": "bob"
}
```

好友操作：

```json
{
  "type": 0,
  "targetUserId": 2
}
```

好友操作 `type` 取值：

| 值 | 说明 |
| ---: | --- |
| 0 | 添加好友请求 |
| 1 | 添加好友响应 |
| 2 | 删除好友请求 |
| 3 | 删除好友响应 |

聊天消息：

```json
{
  "time": 0,
  "msg": "hello"
}
```

服务端会把聊天消息中的 `time` 改写为服务器时间戳。

## 测试

测试程序在 `test/` 目录下，依赖 Boost.Test：

```bash
cmake -S test -B build-test -DCMAKE_BUILD_TYPE=Debug
cmake --build build-test -j
./build-test/test_talky
```

## 开发提示

- 主程序入口：`server/main.cc`
- 协议命令定义：`server/Msg.h`
- 会话读写与业务分发：`server/ChatSession.cc`
- 数据库和表结构检查：`mysqlmgr/MysqlManager.cc`
- TCP 网络核心：`net/EventLoop.cc`、`net/TcpServer.cc`、`net/TcpConnection.cc`

## License

当前仓库未声明许可证。如需开源发布，请补充合适的 License 文件。
