#include "MysqlManager.h"
#include <sstream>
#include "../base/AsyncLog.h"
#include "../base/Singleton.h"
#include "MysqlThrdMgr.h"


CMysqlManager::CMysqlManager(void)
{
    //TODO: m_strCharactSet可以放在初始化列表中初始化
    _charset = "utf8mb4";

    // 初始化表
    // 1. t_user
    {
        STableInfo info;
        info._name = "t_user";
        info._fields["f_user_id"] = { "f_user_id", "bigint(20) NOT NULL AUTO_INCREMENT COMMENT '用户ID'", "bigint(20)" };
        info._fields["f_username"] = { "f_username", "varchar(64) NOT NULL COMMENT '用户名'", "varchar(64)" };
        info._fields["f_nickname"] = { "f_nickname", "varchar(64) NOT NULL COMMENT '昵称'", "varchar(64)" };
        info._fields["f_password"] = { "f_password", "varchar(128) NOT NULL COMMENT '密码'", "varchar(128)" };
        info._fields["f_create_time"] = { "f_create_time", "bigint(20) NOT NULL COMMENT '创建时间戳'", "bigint(20)" };

        info._keyString = "PRIMARY KEY (f_user_id), UNIQUE KEY uk_username (f_username)";
        _tableInfos.push_back(info);
    }

    // 2. t_friend
    {
        STableInfo info;
        info._name = "t_friend";
        info._fields["f_id"] = { "f_id", "bigint(20) NOT NULL AUTO_INCREMENT COMMENT '自增ID'", "bigint(20)" };
        info._fields["f_user_id"] = { "f_user_id", "bigint(20) NOT NULL COMMENT '用户ID'", "bigint(20)" };
        info._fields["f_friend_id"] = { "f_friend_id", "bigint(20) NOT NULL COMMENT '好友用户ID'", "bigint(20)" };
        info._fields["f_create_time"] = { "f_create_time", "bigint(20) NOT NULL COMMENT '创建时间戳'", "bigint(20)" };

        info._keyString = "PRIMARY KEY (f_id), UNIQUE KEY uk_user_friend (f_user_id, f_friend_id), KEY idx_user_id (f_user_id)";
        _tableInfos.push_back(info);
    }

    // 3. t_message
    {
        STableInfo info;
        info._name = "t_message";
        info._fields["f_msg_id"] = { "f_msg_id", "bigint(20) NOT NULL AUTO_INCREMENT COMMENT '消息ID'", "bigint(20)" };
        info._fields["f_chat_key"] = { "f_chat_key", "varchar(64) NOT NULL COMMENT '会话键，如 user_1_2 或 notify_2'", "varchar(64)" };
        info._fields["f_sender_id"] = { "f_sender_id", "bigint(20) NOT NULL DEFAULT 0 COMMENT '发送方用户ID，系统可为0'", "bigint(20)" };
        info._fields["f_receiver_id"] = { "f_receiver_id", "bigint(20) NOT NULL COMMENT '接收方用户ID'", "bigint(20)" };
        info._fields["f_msg_type"] = { "f_msg_type", "int(11) NOT NULL DEFAULT 1 COMMENT '消息类型: 1文本 2系统通知 3好友申请 4好友通过'", "int(11)" };
        info._fields["f_content"] = { "f_content", "text NOT NULL COMMENT '消息内容'", "text" };
        info._fields["f_extra"] = { "f_extra", "text DEFAULT NULL COMMENT '扩展信息(JSON字符串)'", "text" };
        info._fields["f_is_read"] = { "f_is_read", "tinyint(4) NOT NULL DEFAULT 0 COMMENT '是否已读: 0未读 1已读'", "tinyint(4)" };
        info._fields["f_status"] = { "f_status", "tinyint(4) NOT NULL DEFAULT 0 COMMENT '消息状态: 0正常 1撤回 2删除'", "tinyint(4)" };
        info._fields["f_send_time"] = { "f_send_time", "bigint(20) NOT NULL COMMENT '发送时间戳'", "bigint(20)" };

        info._keyString = "PRIMARY KEY (f_msg_id), KEY idx_chatkey_time (f_chat_key, f_send_time), KEY idx_receiver_read_time (f_receiver_id, f_is_read, f_send_time), KEY idx_sender_id (f_sender_id)";
        _tableInfos.push_back(info);
    }
}

CMysqlManager::~CMysqlManager(void)
{

}

bool CMysqlManager::init(const char* host, const char* user, const char* pwd, const char* dbname)
{
    _host = host;
    _user = user;
    //数据库密码可能为空
    if (pwd != NULL)
        _password = pwd;
    _database = dbname;

    //注意：检查数据库是否存在时，需要将数据库名称设置为空
    _conn.reset(new CDatabaseMysql());
    if (!_conn->initialize(_host, _user, _password, ""))
    {
        //LOG_FATAL << "CMysqlManager::Init failed, please check params(" << _host << ", " << _user << ", " << _password << ")";
        return false;
    }

    ////////////////////// 1. 检查库是否存在 /////////////////////////
    if (!isDBExist())
    {
        if (!createDB())
        {
            return false;
        }
    }

    //再次确定是否可以连接上数据库
    _conn.reset(new CDatabaseMysql());
    if (!_conn->initialize(_host, _user, _password, _database))
    {
        //LOG_FATAL << "CMysqlManager::Init failed, please check params(" << _host << ", " << _user
        //    << ", " << _password << ", " << _database << ")";
        return false;
    }

    ////////////////////// 2. 检查库中表是否正确 /////////////////////////
    for (size_t i = 0; i < _tableInfos.size(); i++)
    {
        STableInfo table = _tableInfos[i];
        if (!checkTable(table))
        {
            //LOG_FATAL << "CMysqlManager::Init, table check failed : " << table._name;
            return false;
        }
    }
    ////////////////////// 2. 检查库中表是否正确 /////////////////////////

    _conn.reset();
    return true;
}

bool CMysqlManager::isDBExist()
{
    if (NULL == _conn)
    {
        return false;
    }

    QueryResult* pResult = _conn->query("show databases");
    if (NULL == pResult)
    {
        //LOGI << "CMysqlManager::_IsDBExist, no database(" << _database << ")";
        return false;
    }

    Field* pRow = pResult->fetch();
    while (pRow != NULL)
    {
        std::string name = pRow[0].getString();
        if (name == _database)
        {
            //LOGI << "CMysqlManager::_IsDBExist, find database(" << _database << ")";
            pResult->endQuery();
            return true;
        }

        if (pResult->nextRow() == false)
        {
            break;
        }
        pRow = pResult->fetch();
    }

    //LOGI << "CMysqlManager::_IsDBExist, no database(" << _database << ")";
    pResult->endQuery();

    delete pResult;
    return false;
}

bool CMysqlManager::createDB()
{
    if (NULL == _conn)
    {
        return false;
    }

    uint32_t uAffectedCount = 0;
    int nErrno = 0;

    std::stringstream ss;
    ss << "CREATE DATABASE IF NOT EXISTS " << _database
       << " DEFAULT CHARACTER SET " << _charset;
    if (_charset == "utf8mb4")
    {
        ss << " COLLATE utf8mb4_general_ci";
    }
    if (_conn->execute(ss.str().c_str(), uAffectedCount, nErrno))
    {
        if (uAffectedCount == 1 || uAffectedCount == 0)
        {
            //LOGI << "CMysqlManager::_CreateDB, create database " <<
            //    _database << " success";
            return true;
        }
    }
    else
    {
        //LOGE << "CMysqlManager::_CreateDB, create database " << _database << " failed("
        //    << nErrno << ")";
        return false;
    }
    return false;
}

bool CMysqlManager::checkTable(const STableInfo& table)
{
    if (NULL == _conn)
    {
        return false;
    }

    if (table._name.find_first_not_of("\t\r\n ") == std::string::npos)
    {
        //LOGW << "CMysqlManager::_CheckTable, tale info not valid";
        return true;
    }

    std::stringstream ss;
    ss << "desc " << table._name;
    QueryResult* pResult = _conn->query(ss.str());
    if (NULL == pResult)
    {
        //LOGI << "CMysqlManager::_CheckTable, no table" << table._name << ", begin create.....";
        if (createTable(table))
        {
            //LOGI << "CMysqlManager::_CheckTable, " << table._name << ", end create.....";
            return true;
        }
        return false;
    }
    else // 检查字段是否匹配， 暂时只检查是否存在， 还需进一步看类型是否需要修改
    {
        std::map<std::string, std::string> mapOldTable;
        Field* pRow = pResult->fetch();
        while (pRow != NULL)
        {
            std::string name = pRow[0].getString();
            std::string type = pRow[1].getString();
            mapOldTable[name] = type;

            if (pResult->nextRow() == false)
            {
                break;
            }
            pRow = pResult->fetch();
        }

        pResult->endQuery();
        delete pResult;

        for (std::map<std::string, STableField>::const_iterator it = table._fields.begin();
            it != table._fields.end(); ++it)
        {
            STableField field = it->second;

            if (mapOldTable.find(field._name) == mapOldTable.end())
            {
                std::stringstream ss;
                ss << "alter table " << table._name << " add column "
                    << field._name << " " << field._type;

                std::string sql = ss.str();
                if (_conn->execute(sql.c_str()))
                {
                    //LOGI << sql;
                    continue;
                }
                else
                {
                    //LOGE << "CMysqlManager::_CheckTable failed : " << sql;
                    return false;
                }
            }
        }
    }

    return true;
}

bool CMysqlManager::createTable(const STableInfo& table)
{
    if (table._fields.size() == 0)
    {
        //LOGE << "CMysqlManager::_CreateTable, table info not valid, " << table._name;
        return false;
    }

    std::stringstream ss;
    ss << "CREATE TABLE IF NOT EXISTS " << table._name << " (";

    for (std::map<std::string, STableField>::const_iterator it = table._fields.begin();
        it != table._fields.end(); ++it)
    {
        if (it != table._fields.begin())
        {
            ss << ", ";
        }

        STableField field = it->second;
        ss << field._name << " " << field._type;
    }

    if (table._keyString != "")
    {
        ss << ", " << table._keyString;
    }

    ss << ") DEFAULT CHARSET=" << _charset << ", ENGINE=InnoDB;";
    if (_conn->execute(ss.str().c_str()))
    {
        return true;
    }

    LOGE("Create table error, sql: %s", ss.str().c_str());
    return false;
}

