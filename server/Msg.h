#pragma once

#include <cstdint>
#include <string>

#pragma pack(push, 1)
//协议头
struct MsgHeader
{
    uint32_t  compressflag;     //压缩标志，如果为1，则启用压缩，反之不启用压缩
    uint32_t  originsize;       //包体压缩前大小
    uint32_t  compresssize;     //包体压缩后大小
    char      reserved[16];
};
#pragma pack(pop)

struct UserInfo {
    int32_t      userid;
    std::string  username;
    std::string  nickname;
    std::string  password;
};

enum msg_type : int32_t 
{
    msg_type_register       = 1001,
    msg_type_login          = 1002,
    msg_type_logout         = 1003,
    msg_type_search_friend  = 1004,
    msg_type_operate_friend = 1005,
    msg_type_chat_msg       = 1006,
    msg_type_heartbeat      = 1007,
    msg_type_get_friendlist = 1008,
};
