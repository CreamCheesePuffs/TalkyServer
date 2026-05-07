#include "ChatSession.h"
#include "ChatServer.h"
#include "Msg.h"
#include "MsgCacheManager.h"
#include "UserManager.h"
#include "base/AsyncLog.h"
#include "base/Singleton.h"
#include "base/ProtocolStream.h"
#include "base/Zlib.h"
#include "jsoncpp-1.9.0/json.h"
#include <cctype>
#include <cstdlib>

namespace {

void SkipWhitespace(const std::string& s, size_t& i)
{
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) {
        ++i;
    }
}

bool ParseJsonStringLiteral(const std::string& s, size_t& i, std::string& out)
{
    if (i >= s.size() || s[i] != '"') {
        return false;
    }
    ++i;
    out.clear();

    while (i < s.size()) {
        const char ch = s[i++];
        if (ch == '"') {
            return true;
        }

        if (ch == '\\') {
            if (i >= s.size()) {
                return false;
            }
            const char esc = s[i++];
            switch (esc) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default:
                    return false;
            }
            continue;
        }

        out.push_back(ch);
    }

    return false;
}

bool ExtractJsonStringField(const std::string& json, const std::string& key, std::string& value)
{
    size_t i = 0;
    while (i < json.size()) {
        SkipWhitespace(json, i);
        if (i >= json.size()) {
            break;
        }

        if (json[i] != '"') {
            ++i;
            continue;
        }

        std::string currentKey;
        if (!ParseJsonStringLiteral(json, i, currentKey)) {
            return false;
        }

        SkipWhitespace(json, i);
        if (i >= json.size() || json[i] != ':') {
            continue;
        }
        ++i;
        SkipWhitespace(json, i);
        if (i >= json.size()) {
            return false;
        }

        if (json[i] != '"') {
            continue;
        }

        std::string currentValue;
        if (!ParseJsonStringLiteral(json, i, currentValue)) {
            return false;
        }

        if (currentKey == key) {
            value = currentValue;
            return true;
        }
    }

    return false;
}

bool ExtractJsonIntField(const std::string& json, const std::string& key, int32_t& value)
{
    size_t i = 0;
    while (i < json.size()) {
        SkipWhitespace(json, i);
        if (i >= json.size()) {
            break;
        }

        if (json[i] != '"') {
            ++i;
            continue;
        }

        std::string currentKey;
        if (!ParseJsonStringLiteral(json, i, currentKey)) {
            return false;
        }

        SkipWhitespace(json, i);
        if (i >= json.size() || json[i] != ':') {
            continue;
        }
        ++i;
        SkipWhitespace(json, i);
        if (i >= json.size()) {
            return false;
        }

        bool negative = false;
        if (json[i] == '-') {
            negative = true;
            ++i;
        }

        if (i >= json.size() || !std::isdigit(static_cast<unsigned char>(json[i]))) {
            continue;
        }

        int64_t parsed = 0;
        while (i < json.size() && std::isdigit(static_cast<unsigned char>(json[i]))) {
            parsed = parsed * 10 + (json[i] - '0');
            ++i;
        }
        if (negative) {
            parsed = -parsed;
        }

        if (currentKey == key) {
            value = static_cast<int32_t>(parsed);
            return true;
        }
    }

    return false;
}

bool ExtractJsonBoolField(const std::string& json, const std::string& key, bool& value)
{
    size_t i = 0;
    while (i < json.size()) {
        SkipWhitespace(json, i);
        if (i >= json.size()) {
            break;
        }

        if (json[i] != '"') {
            ++i;
            continue;
        }

        std::string currentKey;
        if (!ParseJsonStringLiteral(json, i, currentKey)) {
            return false;
        }

        SkipWhitespace(json, i);
        if (i >= json.size() || json[i] != ':') {
            continue;
        }
        ++i;
        SkipWhitespace(json, i);
        if (i >= json.size()) {
            return false;
        }

        bool parsedValue = false;
        bool parsed = false;
        if (i + 4 <= json.size() && json.compare(i, 4, "true") == 0) {
            parsedValue = true;
            i += 4;
            parsed = true;
        } else if (i + 5 <= json.size() && json.compare(i, 5, "false") == 0) {
            parsedValue = false;
            i += 5;
            parsed = true;
        }

        if (currentKey == key) {
            if (!parsed) {
                return false;
            }
            value = parsedValue;
            return true;
        }
    }

    return false;
}

} // namespace

ChatSession::ChatSession(TcpConnectionPtr conn, int sessionId) :
    TcpSession(conn),
    _sessionId(sessionId)
{

}


ChatSession::~ChatSession()
{

}

void ChatSession::onRead(const TcpConnectionPtr& conn, Buffer& buff, Timestamp receiveTime)
{
    while (true)
    {
        if (buff.readableBytes() < sizeof(MsgHeader))
        {
            return;
        }
        MsgHeader header;
        memcpy(&header, buff.peek(), sizeof(MsgHeader));

        if (header.compressflag)
        {
            if (buff.readableBytes() < header.compresssize + sizeof(MsgHeader))
            {
                return;
            }
            buff.retrieve(sizeof(MsgHeader));
            std::string compressedData = buff.retrieveAsString(header.compresssize);

            std::string msg;
            if (!Decompress(compressedData, msg, header.originsize))
            {
                LOGE("ChatSession::onRead decompress failed, compresssize: %d, originsize: %d", header.compresssize, header.originsize);
                conn->forceClose();
                return;
            }

            processMessage(msg);
        }
        else // 未压缩
        {
            // TODO：暂不支持未压缩数据
        }
    }
}   

void ChatSession::processMessage(const std::string& msg)
{
    BinaryStreamReader reader(msg.data(), msg.size());
    int32_t cmd = 0;
    if (!reader.ReadInt32(cmd))
    {
        LOGE("ChatSession::processMessage read cmd failed");
        return;
    }
    if (!reader.ReadInt32(_seq))
    {
        LOGE("ChatSession::processMessage read seq failed");
        return;
    }

    std::string data;
    size_t len = 0;
    if (!reader.ReadString(&data, 1024, len))
    {
        LOGE("ChatSession::processMessage read data failed");
        return;
    }

    LOGI("ChatSession::processMessage cmd: %d, seq: %d, data: %s", cmd, _seq, data.c_str());
    switch (cmd)
    {
        case msg_type_register:
            processRegister(_seq, data);
            break;
        case msg_type_login:
            processLogin(_seq, data);
            break;
        case msg_type_logout:
            processLogout(_seq, data);
            break;
        case msg_type_search_friend:
            processSearchFriend(_seq, data);
            break;
        case msg_type_operate_friend:
            processOperateFriend(_seq, data);
            break;
        case msg_type_chat_msg:
        {
            int32_t targetId;
            if (!reader.ReadInt32(targetId))
            {
                LOGE("ChatSession::processMessage read targetId failed, sessionId: %d, cmd: %d, seq: %d, dataLen: %zu",
                    _sessionId, cmd, _seq, data.size());
                break;
            }
            processChatMsg(_seq, targetId, data);
            break;
        }
        case msg_type_heartbeat:
            processHeartbeat(_seq, data);
            break;
        default:
            LOGE("ChatSession::processMessage unknown cmd: %d", cmd);
            break;
    }

    ++_seq;
}

void ChatSession::processRegister(int32_t seq, const std::string& data)
{
    std::string userName;
    std::string nickName;
    std::string password;

    if (!ExtractJsonStringField(data, "username", userName))
    {
        LOGE("ChatSession::processRegister parse username failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    if (!ExtractJsonStringField(data, "nickname", nickName))
    {
        LOGE("ChatSession::processRegister parse nickname failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    if (!ExtractJsonStringField(data, "password", password))
    {
        LOGE("ChatSession::processRegister parse password failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    LOGI("ChatSession::processRegister parsed success, seq: %d, username: %s", seq, userName.c_str());

    User userInfo;
    std::string responseData;
    if (Singleton<UserManager>::Instance().getUserInfoByUsername(userName, userInfo))
    {
        responseData = "{\"result\": 1, \"message\": \"用户名已存在!\"}";
    }
    else
    {
        userInfo.username = userName;
        userInfo.nickname = nickName;
        userInfo.password = password;
    
        if (Singleton<UserManager>::Instance().addUser(userInfo))
        {
            responseData = "{\"result\": 0, \"message\": \"注册成功\"}";
        }
        else
        {
            responseData = "{\"result\": 1, \"message\": \"注册失败!\"}";
        }
    }
    LOGI("ChatSession::processRegister responseData: %s", responseData.c_str());
    sendMessage(msg_type_register, seq, responseData);
}

void ChatSession::processLogin(int32_t seq, const std::string& data)
{
    User        userInfo{};
    std::string userName;
    std::string password;
    std::string responseData;

    if (_isLogin)
    {
        responseData = "{\"result\": 1, \"message\": \"用户已登录!\"}";
        sendMessage(msg_type_login, seq, responseData);
        return;
    }

    if (!ExtractJsonStringField(data, "username", userName))
    {
        LOGE("ChatSession::processLogin parse username failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    if (!ExtractJsonStringField(data, "password", password))
    {
        LOGE("ChatSession::processLogin parse password failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    LOGI("ChatSession::processLogin parsed success, seq: %d, username: %s", seq, userName.c_str());

    if (!Singleton<UserManager>::Instance().getUserInfoByUsername(userName, userInfo))
    {
        responseData = "{\"result\": 1, \"message\": \"用户不存在!\"}";
    }
    else if (userInfo.password != password)
    {
        responseData = "{\"result\": 1, \"message\": \"密码错误!\"}";
    }
    else
    {
        _isLogin = true;
        _userInfo.userid = userInfo.userid;
        _userInfo.username = userInfo.username;
        _userInfo.nickname = userInfo.nickname;
        _userInfo.password = userInfo.password;

        char szUserInfo[256] = { 0 };
        snprintf(szUserInfo, sizeof(szUserInfo),
            "{\"result\": 0, \"userid\": %d, \"username\": \"%s\", \"nickname\": \"%s\"}",
            userInfo.userid, userInfo.username.c_str(), userInfo.nickname.c_str());
        responseData = szUserInfo;
    }

    LOGI("ChatSession::processLogin responseData: %s", responseData.c_str());
    sendMessage(msg_type_login, seq, responseData);

    if (_isLogin)
    {
        // 推送好友列表
        std::list<UserInfo> friendList;
        Singleton<UserManager>::Instance().getFriendList(_userInfo.userid, friendList);
        sendMessage(msg_type_get_friendlist, seq, makeFriendListData(friendList));

        //推送离线通知消息
        std::list<NotifyMsgCache> listNotifyCache;
        Singleton<MsgCacheManager>::Instance().getNotifyMsgCache(_userInfo.userid, listNotifyCache);
        for (const auto &iter : listNotifyCache)
        {
            send(iter.notifymsg);
        }

        //推送离线聊天消息
        std::list<ChatMsgCache> listChatCache;
        Singleton<MsgCacheManager>::Instance().getChatMsgCache(_userInfo.userid, listChatCache);
        for (const auto &iter : listChatCache)
        {
            send(iter.chatmsg);
        }
    }
}

void ChatSession::processLogout(int32_t seq, const std::string& data)
{

}

void ChatSession::processSearchFriend(int32_t seq, const std::string& data)
{
    std::string userName;
    std::string responseData;
    if (!ExtractJsonStringField(data, "username", userName))
    {
        LOGE("ChatSession::processSearchFriend parse username failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }
    
    User userInfo;
    if (!Singleton<UserManager>::Instance().getUserInfoByUsername(userName, userInfo))
    {
        responseData = "{\"result\": 1, \"message\": \"用户不存在\"}";
    }
    else
    {
        char szUserInfo[256] = { 0 };
        snprintf(szUserInfo, sizeof(szUserInfo),
            "{ \"result\": 0, \"userid\": %d, \"username\": \"%s\", \"nickname\": \"%s\"}",
            userInfo.userid, userInfo.username.c_str(), userInfo.nickname.c_str());
        responseData = szUserInfo;
    }

    LOGI("ChatSession::processSearchFriend responseData: %s", responseData.c_str());
    sendMessage(msg_type_search_friend, _seq, responseData);
}

void ChatSession::processOperateFriend(int32_t seq, const std::string& data)
{
    int32_t type = 0;
    int32_t targetUserId = 0;
    std::string responseData;

    if (!ExtractJsonIntField(data, "type", type))
    {
        LOGE("ChatSession::processOperateFriend parse type failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    if (!ExtractJsonIntField(data, "targetUserId", targetUserId))
    {
        LOGE("ChatSession::processOperateFriend parse username failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    char szData[256]{0};
    if (type == OPERATE_FRIEND_TYPE_ADD_REQUEST) // 加好友请求，转发到对端
    {
        if (!Singleton<UserManager>::Instance().isFriend(_userInfo.userid, targetUserId))
        {
            snprintf(szData, 256, "{\"type\": %d, \"userid\": %d, \"username\": \"%s\", \"nickname\": \"%s\"}", 
                          OPERATE_FRIEND_TYPE_ADD_REQUEST, _userInfo.userid, _userInfo.username.c_str(), _userInfo.nickname.c_str());
        }
        else
        {
            LOGI("ChatSession::processOperateFriend isFriend failed, userid: %d, targetuserid: %d", _userInfo.userid, targetUserId);
            return;
        }
        LOGI("ChatSession::processOperateFriend add request szData: %s, selfUserId: %d, targetUserId: %d", szData, _userInfo.userid, targetUserId);
    }
    else if (type == OPERATE_FRIEND_TYPE_ADD_RESPONSE)  // 加好友应答，成功则转发到对端，失败则忽略
    {
        /* 拒绝暂时不会响应，返回的响应都是接受的 */
        // bool accept = false;
        // if (!ExtractJsonBoolField(data, "accept", accept))
        // {
        //     LOGI("ChatSession::processOperateFriend parse accept failed, seq: %d, data: %s", seq, data.c_str());
        //     return;
        // }
        // if (accept)
        // {
            if (!Singleton<UserManager>::Instance().addFriend(_userInfo.userid, targetUserId))
            {
                LOGI("ChatSession::processOperateFriend addFriend failed, userid: %d, targetUserId: %d", _userInfo.userid, targetUserId);
                return;
            }

            Singleton<UserManager>::Instance().updateUserRelationshipInMemory(targetUserId, _userInfo.userid, FRIEND_OPERATION_ADD);

            snprintf(szData, 256, "{\"type\": %d, \"userid\": %d, \"username\": \"%s\", \"nickname\": \"%s\"}", 
                            OPERATE_FRIEND_TYPE_ADD_RESPONSE, _userInfo.userid, _userInfo.username.c_str(), _userInfo.nickname.c_str());
        // }
        // else
        // {
        //     LOGI("ChatSession::processOperateFriend accept failed, userid: %d, targetUserId: %d", _userInfo.userid, targetUserId);
        //     return;
        // }
        LOGI("ChatSession::processOperateFriend add response szData: %s, selfUserId: %d, targetUserId: %d", szData, _userInfo.userid, targetUserId);
    }
    else if (type == OPERATE_FRIEND_TYPE_DELETE_REQUEST) // 删除好友，转发到对端
    {
        if (!Singleton<UserManager>::Instance().isFriend(_userInfo.userid, targetUserId))
        {
            LOGI("ChatSession::processOperateFriend isFriend failed, userid: %d, targetUserId: %d", _userInfo.userid, targetUserId);
            return;
        }

        if (!Singleton<UserManager>::Instance().deleteFriend(_userInfo.userid, targetUserId))
        {
            LOGI("ChatSession::processOperateFriend deleteFriend failed, userid: %d, targetUserId: %d", _userInfo.userid, targetUserId);
            return;
        }

        Singleton<UserManager>::Instance().updateUserRelationshipInMemory(targetUserId, _userInfo.userid, FRIEND_OPERATION_DELETE);

        snprintf(szData, 256, "{\"type\": %d, \"userid\": %d, \"username\": \"%s\", \"nickname\": \"%s\"}", 
                            OPERATE_FRIEND_TYPE_DELETE_REQUEST, _userInfo.userid, _userInfo.username.c_str(), _userInfo.nickname.c_str());
    
        LOGI("ChatSession::processOperateFriend delete request szData: %s, selfUserId: %d, targetUserId: %d", szData, _userInfo.userid, targetUserId);
    }

    std::string outbuf;
    BinaryStreamWriter writeStream(&outbuf);
    writeStream.WriteInt32(msg_type_operate_friend);
    writeStream.WriteInt32(seq);
    writeStream.WriteString(szData);
    writeStream.Flush();

    std::shared_ptr<ChatSession> session;
    if (!Singleton<ChatServer>::Instance().getSessionByUserId(targetUserId, session)) // 用户不在线，保存到数据库
    {
        Singleton<MsgCacheManager>::Instance().addNotifyMsgCache(targetUserId, outbuf);
    }
    else
    {
        session->send(outbuf);
    }
}

bool ChatSession::modifyChatMsgClientTimeToServerTime(const std::string& chatInputJson, std::string& chatOutputJson)
{
    /*
        消息格式：
        {
            "time": 2434167,
            "msg": "text1"
        }
    */

    if (chatInputJson.empty())
        return false;

    Json::CharReaderBuilder b;
    std::unique_ptr<Json::CharReader> reader(b.newCharReader());
    Json::Value jsonRoot;
    JSONCPP_STRING errs;
    bool ok = reader->parse(chatInputJson.c_str(), chatInputJson.c_str() + chatInputJson.length(), &jsonRoot, &errs);
    if (!ok || !errs.empty() || !jsonRoot.isObject())
    {
        LOGE("parse simple chat json failed, userid: %d, chatInputJson: %s", _userInfo.userid, chatInputJson.c_str());
        return false;
    }

    if (!jsonRoot["msg"].isString())
    {
        LOGE("invalid simple chat json, msg is required string, userid: %d, chatInputJson: %s", _userInfo.userid, chatInputJson.c_str());
        return false;
    }

    jsonRoot["time"] = static_cast<Json::UInt>(time(NULL));

    Json::StreamWriterBuilder streamWriterBuilder;
    streamWriterBuilder.settings_["indentation"] = "";
    chatOutputJson = Json::writeString(streamWriterBuilder, jsonRoot);

    return true;
}

void ChatSession::processChatMsg(int32_t seq, int32_t targetId, const std::string& data)
{
    std::string serverMsg;
    if (!modifyChatMsgClientTimeToServerTime(data, serverMsg))
    {
        LOGE("ChatSession::processChatMsg modifyChatMsgClientTimeToServerTime failed, seq: %d, data: %s", seq, data.c_str());
        return;
    }

    std::string outbuf;
    BinaryStreamWriter writeStream(&outbuf);
    writeStream.WriteInt32(msg_type_chat_msg);
    writeStream.WriteInt32(seq);
    writeStream.WriteString(serverMsg);
    writeStream.WriteInt32(_userInfo.userid); // sender
    // writeStream.WriteInt32(targetId); // receiver
    writeStream.Flush();

    if (!Singleton<UserManager>::Instance().saveChatMsg(_userInfo.userid, targetId, time(NULL), serverMsg))
    {
        LOGE("ChatSession::processChatMsg saveChatMsg failed, sessionId: %d, targetId: %d, seq: %d, data: %s",
            _sessionId, targetId, seq, serverMsg.c_str());
    }

    std::shared_ptr<ChatSession> session;
    if (!Singleton<ChatServer>::Instance().getSessionByUserId(targetId, session)) // 用户不在线，保存到数据库
    {
        Singleton<MsgCacheManager>::Instance().addChatMsgCache(targetId, serverMsg);
    }
    else
    {
        session->send(outbuf);
    }
}

void ChatSession::processHeartbeat(int32_t seq, const std::string& data)
{
    std::string dummydata;
    sendMessage(msg_type_heartbeat, seq, dummydata);
}

std::string ChatSession::makeFriendListData(const std::list<UserInfo>& friendList)
{
    Json::Value friendListRoot;
    Json::Value friendArray(Json::arrayValue);
    for (const auto& iter : friendList)
    {
        Json::Value friendItem;
        friendItem["userid"] = iter.userid;
        friendItem["username"] = iter.username;
        friendItem["nickname"] = iter.nickname;
        friendArray.append(friendItem);
    }
    friendListRoot["friends"] = friendArray;

    Json::StreamWriterBuilder streamWriterBuilder;
    streamWriterBuilder["indentation"] = "";
    return Json::writeString(streamWriterBuilder, friendListRoot);
}

void ChatSession::sendMessage(int32_t cmd, int32_t seq, const std::string& data)
{
    std::string outbuf;
    BinaryStreamWriter writeStream(&outbuf);
    writeStream.WriteInt32(cmd);
    writeStream.WriteInt32(seq);
    writeStream.WriteString(data);
    writeStream.Flush();

    send(outbuf);
}
