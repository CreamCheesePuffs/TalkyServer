#ifndef SERVER_USERMANAGER_H
#define SERVER_USERMANAGER_H

#include "Msg.h"
#include <stdint.h>
#include <string>
#include <list>
#include <mutex>
#include <set>
#include <atomic>

enum FRIEND_OPERATION : int32_t
{
    FRIEND_OPERATION_ADD    = 0,
    FRIEND_OPERATION_DELETE = 1,
};

struct User
{
    int32_t                userid;
    std::string            username;
    std::string            password;
    std::string            nickname;
    std::list<int32_t>     friends;        
};

class UserManager
{
public:
    UserManager();
    ~UserManager();

    UserManager& operator=(const UserManager& rhs) = delete;
    UserManager(const UserManager&) = delete;

    void init(const std::string& dbServer, const std::string& dbUserName, const std::string& dbPassword, const std::string& dbName);

    bool addUser(const User& user);
    bool addFriend(int32_t userId, int32_t friendId);
    bool deleteFriend(int32_t userId, int32_t friendId);
    bool saveChatMsg(int32_t userId, int32_t friendId, int64_t timestamp, const std::string& msg);
    bool getUserInfoByUsername(const std::string& username, User& userInfo);
    bool isFriend(int32_t userId, int32_t friendId);
    void updateUserRelationshipInMemory(int32_t userId, int32_t friendId, int32_t operation);
    void getFriendList(int32_t userId, std::list<UserInfo>& friendList);

private:
    void loadUsers();
    void loadFriends(int32_t userId, std::list<int32_t>& friends);

    std::atomic<int32_t> _baseUserId;
    std::list<User>      _allUsers;

    std::string          _dbServer;
    std::string          _dbUser;
    std::string          _dbPassword;
    std::string          _dbName;

};


#endif