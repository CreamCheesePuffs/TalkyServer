#include "UserManager.h"
#include "base/AsyncLog.h"
#include "mysqlmgr/MysqlManager.h"
#include <algorithm>
#include <sstream>

using namespace std;

UserManager::UserManager()
{

}

UserManager::~UserManager()
{

}

void UserManager::init(const std::string& dbServer, const std::string& dbUserName, const std::string& dbPassword, const std::string& dbName)
{
    _dbServer   = dbServer;
    _dbUser     = dbUserName;
    _dbPassword = dbPassword;
    _dbName     = dbName;

    loadUsers();
    for (auto& user : _allUsers)
    {
        loadFriends(user.userid, user.friends);
    }

}

void UserManager::loadUsers()
{
    std::unique_ptr<CDatabaseMysql> pConn = std::make_unique<CDatabaseMysql>();
    if (!pConn->initialize(_dbServer, _dbUser, _dbPassword, _dbName))
    {
        LOGE("UserManager::LoadUsersFromDb failed, please check params: dbserver: %s, dbusername: %s, , dbpassword: %s, dbname: %s",
            _dbServer.c_str(), _dbUser.c_str(), _dbPassword.c_str(), _dbName.c_str());
        return;
    }

    std::unique_ptr<QueryResult> pResult(pConn->query("SELECT f_user_id, f_username, f_nickname, f_password FROM t_user ORDER BY f_user_id DESC"));
    if (!pResult)
    {
        LOGI("UserManager::_Query error, dbname: %s", _dbName.c_str());
        return;
    }

    while (true)
    {
        Field* pRow = pResult->fetch();
        if (pRow == NULL)
        {
            break;
        }

        uint64_t userId = pRow[0].getUInt64();
        std::string username = pRow[1].getString();
        std::string nickname = pRow[2].getString();
        std::string password = pRow[3].getString();
        
        LOGI("UserManager::loadUsers userId: %d, username: %s, nickname: %s, password: %s", userId, username.c_str(), nickname.c_str(), password.c_str());

        User user;
        user.userid = userId;
        user.username = username;
        user.nickname = nickname;
        user.password = password;
        _allUsers.push_back(user);

        if (!pResult->nextRow())
        {
            break;
        }
    }

    LOGI("UserManager::loadUsers success, total users: %d", _allUsers.size());
}

void UserManager::loadFriends(int32_t userId, std::list<int32_t>& friends)
{
    std::unique_ptr<CDatabaseMysql> pConn = std::make_unique<CDatabaseMysql>();
    if (!pConn->initialize(_dbServer, _dbUser, _dbPassword, _dbName))
    {
        LOGE("UserManager::loadFriends failed, please check params: dbserver: %s, dbusername: %s, , dbpassword: %s, dbname: %s",
            _dbServer.c_str(), _dbUser.c_str(), _dbPassword.c_str(), _dbName.c_str());
        return;
    }

    std::ostringstream sql;
    sql << "SELECT f_user_id, f_friend_id FROM t_friend "
           "WHERE f_user_id = " << userId << " OR f_friend_id = " << userId;
    std::unique_ptr<QueryResult> pResult(pConn->query(sql.str()));
    if (!pResult)
    {
        LOGI("UserManager::Query error, dbname: %s", _dbName.c_str());
        return;
    }

    while (true)
    {
        Field* pRow = pResult->fetch();
        if (pRow == NULL)
            break;

        int32_t friendid1 = pRow[0].getInt32();
        int32_t friendid2 = pRow[1].getInt32();

        if (friendid1 == userId)
        {
            friends.push_back(friendid2);
            LOGI("userId=%d, friendid=%d", userId, friendid2);
        }
        else
        {
            friends.push_back(friendid1);
            LOGI("userId=%d, friendid=%d", userId, friendid1);            
        }
       
        if (!pResult->nextRow())
        {
            break;
        }
    }

}

bool UserManager::addUser(const User& user)
{
    std::unique_ptr<CDatabaseMysql> pConn = std::make_unique<CDatabaseMysql>();
    if (!pConn->initialize(_dbServer, _dbUser, _dbPassword, _dbName))
    {
        LOGE("UserManager::addUser failed, please check params: dbserver: %s, dbusername: %s, , dbpassword: %s, dbname: %s",
            _dbServer.c_str(), _dbUser.c_str(), _dbPassword.c_str(), _dbName.c_str());
        return false;
    }
    
    std::ostringstream sql;
    sql << "INSERT INTO t_user (f_username, f_nickname, f_password, f_create_time) VALUES ('"
        << user.username << "', '" << user.nickname << "', '" << user.password << "', "
        << static_cast<int64_t>(time(NULL)) << ")";
    if (!pConn->execute(sql.str().c_str()))
    {
        LOGE("UserManager::addUser failed, sql: %s", sql.str().c_str());

        return false;
    }
    User cachedUser = user;
    cachedUser.userid = static_cast<int32_t>(pConn->getInsertID());
    LOGI("UserManager::addUser success, userId: %d, username: %s, nickname: %s, password: %s",
        cachedUser.userid, cachedUser.username.c_str(), cachedUser.nickname.c_str(), cachedUser.password.c_str());

    _allUsers.push_back(cachedUser);

    return true;
}

bool UserManager::addFriend(int32_t userId, int32_t friendId)
{
    int32_t smallerId = userId < friendId ? userId : friendId;
    int32_t largerId = userId > friendId ? userId : friendId;

    std::unique_ptr<CDatabaseMysql> pConn = std::make_unique<CDatabaseMysql>();
    if (!pConn->initialize(_dbServer, _dbUser, _dbPassword, _dbName))
    {
        LOGE("UserManager::addUser failed, please check params: dbserver: %s, dbusername: %s, , dbpassword: %s, dbname: %s",
            _dbServer.c_str(), _dbUser.c_str(), _dbPassword.c_str(), _dbName.c_str());
        return false;
    }
    
    std::ostringstream sql;
    sql << "INSERT INTO t_friend (f_user_id, f_friend_id, f_create_time) VALUES ("
        << smallerId << ", " << largerId << ", " << static_cast<int64_t>(time(NULL)) << ")";
    if (!pConn->execute(sql.str().c_str()))
    {
        LOGE("UserManager::addFriend failed, sql: %s", sql.str().c_str());
        return false;
    }

    updateUserRelationshipInMemory(userId, friendId, FRIEND_OPERATION_ADD);
    return true;
}

bool UserManager::deleteFriend(int32_t userId, int32_t friendId)
{
    int32_t smallerId = userId < friendId ? userId : friendId;
    int32_t largerId = userId > friendId ? userId : friendId;

    std::unique_ptr<CDatabaseMysql> pConn = std::make_unique<CDatabaseMysql>();
    if (!pConn->initialize(_dbServer, _dbUser, _dbPassword, _dbName))
    {
        LOGE("UserManager::addUser failed, please check params: dbserver: %s, dbusername: %s, , dbpassword: %s, dbname: %s",
            _dbServer.c_str(), _dbUser.c_str(), _dbPassword.c_str(), _dbName.c_str());
        return false;
    }

    std::ostringstream sql;
    sql << "DELETE FROM t_friend WHERE f_user_id = " << smallerId << " AND f_friend_id = " << largerId;
    if (!pConn->execute(sql.str().c_str()))
    {
        LOGE("UserManager::deleteFriend failed, sql: %s", sql.str().c_str());
        return false;
    }

    updateUserRelationshipInMemory(userId, friendId, FRIEND_OPERATION_DELETE);
    LOGI("UserManager::deleteFriend success, userId: %d, friendId: %d", userId, friendId);

    return true;
}

void UserManager::updateUserRelationshipInMemory(int32_t userId, int32_t friendId, int32_t operation)
{

    if (operation == FRIEND_OPERATION_ADD)
    {
        for (auto& user : _allUsers)
        {
            if (user.userid == userId)
            {
                user.friends.push_back(friendId);
            }
            if (user.userid == friendId)
            {
                user.friends.push_back(userId);
            }
        }
    }
    else if (operation == FRIEND_OPERATION_DELETE)
    {
        for (auto& user : _allUsers)
        {
            if (user.userid == userId)
            {
                user.friends.remove(friendId);
            }
            if (user.userid == friendId)
            {
                user.friends.remove(userId);
            }
        }
    }
}

bool UserManager::saveChatMsg(int32_t userId, int32_t friendId, int64_t timestamp, const std::string& msg)
{
    // todo

    return true;
}

bool UserManager::getUserInfoByUsername(const std::string& username, User& user)
{
    for (auto& cachedUser : _allUsers)
    {
        if (cachedUser.username == username)
        {
            user = cachedUser;
            return true;
        }
    }
    return false;
}

bool UserManager::isFriend(int32_t userId, int32_t friendId)
{
    for (auto& user : _allUsers)
    {
        if (user.userid == userId)
        {
            return std::find(user.friends.begin(), user.friends.end(), friendId) != user.friends.end();
        }
    }
    return false;
}

void UserManager::getFriendList(int32_t userId, std::list<UserInfo>& friendList)
{
    friendList.clear();

    auto userIter = std::find_if(_allUsers.begin(), _allUsers.end(),
        [userId](const User& user) {
            return user.userid == userId;
        });
    if (userIter == _allUsers.end())
    {
        return;
    }

    for (int32_t friendId : userIter->friends)
    {
        auto friendIter = std::find_if(_allUsers.begin(), _allUsers.end(),
            [friendId](const User& user) {
                return user.userid == friendId;
            });
        if (friendIter == _allUsers.end())
        {
            continue;
        }

        UserInfo friendInfo{};
        friendInfo.userid = friendIter->userid;
        friendInfo.username = friendIter->username;
        friendInfo.nickname = friendIter->nickname;
        friendList.push_back(friendInfo);
    }
}