#ifndef SERVER_CHATSESSION_H
#define SERVER_CHATSESSION_H

#include "TcpSession.h"
#include "Msg.h"
#include "net/Buffer.h"
#include "net/Callbacks.h"
#include <cstdint>
#include <list>
#include <string>

using namespace net;

enum OPERATE_FRIEND_TYPE : int32_t
{
    OPERATE_FRIEND_TYPE_ADD_REQUEST = 0,
    OPERATE_FRIEND_TYPE_ADD_RESPONSE = 1,
    OPERATE_FRIEND_TYPE_DELETE_REQUEST = 2,
    OPERATE_FRIEND_TYPE_DELETE_RESPONSE = 3,
};

class ChatSession : public TcpSession
{
public:
    ChatSession(TcpConnectionPtr conn, int sessionId);
    ~ChatSession();

    void onRead(const TcpConnectionPtr& conn, Buffer& buff, Timestamp receiveTime);


    int32_t getUserId() const { return _userInfo.userid; }
    const   std::string& getUsername() const { return _userInfo.username; }
    const   std::string& getNickname() const { return _userInfo.nickname; }
    bool    isLogin() const { return _isLogin; }

private:
    void processMessage(const std::string& msg);
    void processRegister(int32_t seq, const std::string& data);
    void processLogin(int32_t seq, const std::string& data);
    void processLogout(int32_t seq, const std::string& data);
    void processSearchFriend(int32_t seq, const std::string& data);
    void processOperateFriend(int32_t seq, const std::string& data);
    void processChatMsg(int32_t seq, int32_t targetId, const std::string& data);
    void processHeartbeat(int32_t seq, const std::string& data);
    std::string makeFriendListData(const std::list<UserInfo>& friendList);
    void sendMessage(int32_t cmd, int32_t seq, const std::string& data);
    bool modifyChatMsgClientTimeToServerTime(const std::string& clientMsg, std::string& serverMsg);

    int          _sessionId;
    int32_t      _seq = 0;
    UserInfo     _userInfo;
    bool         _isLogin = false;

};


#endif