#pragma once

#include <memory>
#include <map>
#include <vector>

#include "../mysqlapi/DatabaseMysql.h"

#define MAXCMDLEN 8192

struct STableField
{
    STableField(){}
    STableField(std::string strName,std::string strType,std::string strIndex):
        _name(strName),
        _type(strType),
        _desc(strIndex)
    {
    }
    std::string _name;
    std::string _type;
    std::string _desc;
};

struct STableInfo
{
    STableInfo(){}
    STableInfo(std::string strName)
        :_name(strName)
    {
    }
    std::string _name;
    std::map<std::string,STableField> _fields;
    std::string _keyString;
};

class CMysqlManager
{
public:
    CMysqlManager(void);
    virtual ~CMysqlManager(void);

public:
    bool init(const char* host, const char* user, const char* pwd, const char* dbname);

    std::string getHost() { return _host; }
    std::string getUser() { return _user; }
    std::string getPwd() { return _password; }
    std::string getDBName() { return _database; }
    std::string getCharSet() { return _charset;  }

private:
    bool isDBExist();
    bool createDB();
    bool checkTable(const STableInfo& table);
    bool createTable(const STableInfo& table);
    bool updateTable(const STableInfo& table);

protected:
    std::shared_ptr<CDatabaseMysql>     _conn;

    std::string                         _host;
    std::string                         _user;
    std::string                         _password;
    std::string                         _database;
    std::string                         _charset;

    std::vector<STableInfo>             _tableInfos;
};

