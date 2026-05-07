#include "DatabaseMysql.h"
#include <fstream>
#include <stdarg.h>
#include <string.h>

#include "../base/AsyncLog.h"

CDatabaseMysql::CDatabaseMysql(void)
{
    //_mysql = new MYSQL;
    _mysql = NULL;
    _initialized = false;
}

CDatabaseMysql::~CDatabaseMysql(void)
{
    if (_mysql != NULL)
    {
        if (_initialized)
        {
            mysql_close(_mysql);
        }

        //delete _mysql;
    }
}


bool CDatabaseMysql::initialize(const std::string& host, const std::string& user, const std::string& pwd, const std::string& dbname)
{
    //LOGI << "CDatabaseMysql::Initialize, begin...";

    //ClearStoredResults();
    if (_initialized)
    {
        mysql_close(_mysql);
    }

    _mysql = mysql_init(_mysql);
    _mysql = mysql_real_connect(_mysql, host.c_str(), user.c_str(), pwd.c_str(), dbname.c_str(), 0, NULL, 0);

    //ClearStoredResults();

    //LOGI << "mysql info: host=" << host << ", user=" << user << ", password=" << pwd << ", dbname=" << dbname;

    _dbInfo.strDBName = dbname;
    _dbInfo.strHost = host;
    _dbInfo.strUser = user;
    _dbInfo.strPwd = pwd;

    if (_mysql)
    {
        //LOGI << "_mysql address " << (long)_mysql;
        //LOGI << "CDatabaseMysql::Initialize, set names utf8";
        mysql_query(_mysql, "set names utf8");
        //mysql_query(_mysql, "set names latin1");
        _initialized = true;
        return true;
    }
    else
    {
        //LOGE << "Could not connect to MySQL database at " << host.c_str()
        //    << ", " << mysql_error(_mysql);
        mysql_close(_mysql);
        return false;
    }

    //LOGI << "CDatabaseMysql::Initialize, init failed!";
    return false;
}

//TODO: 这个函数要区分一下空数据集和出错两种情况
QueryResult* CDatabaseMysql::query(const char* sql)
{
    if (!_mysql)
    {
        //LOGI << "CDatabaseMysql::Query, mysql is disconnected!";
        if (false == initialize(_dbInfo.strHost, _dbInfo.strUser,
            _dbInfo.strPwd, _dbInfo.strDBName))
        {
            return NULL;
        }
    }

    if (!_mysql)
        return 0;

    MYSQL_RES* result = 0;
    uint64_t rowCount = 0;
    uint32_t fieldCount = 0;

    {
        //LOGI << sql;
        int iTempRet = mysql_real_query(_mysql, sql, strlen(sql));
        if (iTempRet)
        {
            unsigned int uErrno = mysql_errno(_mysql);
            //LOGI << "CDatabaseMysql::Query, mysql is abnormal, errno : " << uErrno;
            if (CR_SERVER_GONE_ERROR == uErrno)
            {
                //LOGI << "CDatabaseMysql::Query, mysql is disconnected!";
                if (false == initialize(_dbInfo.strHost, _dbInfo.strUser,
                    _dbInfo.strPwd, _dbInfo.strDBName))
                {
                    return NULL;
                }
                //LOGI << sql;
                iTempRet = mysql_real_query(_mysql, sql, strlen(sql));
                if (iTempRet)
                {
                    //LOGE << "SQL: " << sql ;
                    //LOGE << "query ERROR: " << mysql_error(_mysql);
                }
            }
            else
            {
                //LOGE << "SQL: " << sql ;
                //LOGE << "query ERROR: " << mysql_error(_mysql);
                return NULL;
            }
        }

        //LOGI << "call mysql_store_result";
        result = mysql_store_result(_mysql);

        rowCount = mysql_affected_rows(_mysql);
        fieldCount = mysql_field_count(_mysql);
        // end guarded block
    }

    if (!result)
        return NULL;

    //  if (!rowCount)
    //  {
          //LOGI << "call mysql_free_result";
    //      mysql_free_result(result);
    //      return NULL;
    //  }

    QueryResult* queryResult = new QueryResult(result, rowCount, fieldCount);

    queryResult->nextRow();

    return queryResult;
}

QueryResult* CDatabaseMysql::pquery(const char* format, ...)
{
    if (!format) return NULL;

    va_list ap;
    char szQuery[MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (res == -1)
    {
        //LOGE << "SQL Query truncated (and not execute) for format: " << format;
        return NULL;
    }

    return query(szQuery);
}

bool CDatabaseMysql::execute(const char* sql)
{
    if (!_mysql)
        return false;

    {
        int iTempRet = mysql_query(_mysql, sql);
        if (iTempRet)
        {
            unsigned int uErrno = mysql_errno(_mysql);
            //LOGI << "CDatabaseMysql::Query, mysql is abnormal, errno : " << uErrno;
            if (CR_SERVER_GONE_ERROR == uErrno)
            {
                //LOGI << "CDatabaseMysql::Query, mysql is disconnected!";
                if (false == initialize(_dbInfo.strHost, _dbInfo.strUser, _dbInfo.strPwd, _dbInfo.strDBName))
                {
                    return false;
                }
                //LOGI << sql;
                iTempRet = mysql_real_query(_mysql, sql, strlen(sql));
                if (iTempRet)
                {
                    LOGE("sql error: %s, sql: %s", mysql_error(_mysql), sql);
                    //LOGE << "query ERROR: " << mysql_error(_mysql);
                }
            }
            else
            {
                //LOGE << "SQL: " << sql;
                //LOGE << "query ERROR: " << mysql_error(_mysql);
                LOGE("sql error: %s, sql: %s", mysql_error(_mysql), sql);
            }
            return false;
        }
    }

    return true;
}

bool CDatabaseMysql::execute(const char* sql, uint32_t& uAffectedCount, int& nErrno)
{
    if (!_mysql)
        return false;

    {
        int iTempRet = mysql_query(_mysql, sql);
        if (iTempRet)
        {
            unsigned int uErrno = mysql_errno(_mysql);
            //LOGE << "CDatabaseMysql::Query, mysql is abnormal, errno : " << uErrno;
            if (CR_SERVER_GONE_ERROR == uErrno)
            {
                //LOGE << "CDatabaseMysql::Query, mysql is disconnected!";
                if (false == initialize(_dbInfo.strHost, _dbInfo.strUser,
                    _dbInfo.strPwd, _dbInfo.strDBName))
                {
                    return false;
                }
                //LOGI << sql;
                iTempRet = mysql_query(_mysql, sql);
                nErrno = iTempRet;
                if (iTempRet)
                {
                    //LOGE << "SQL: " << sql;
                    //LOGE << "query ERROR: " << mysql_error(_mysql);
                }
            }
            else
            {
                //LOGE << "SQL: " << sql;
                //LOGE << "query ERROR: " << mysql_error(_mysql);
            }
            return false;
        }
        uAffectedCount = static_cast<uint32_t>(mysql_affected_rows(_mysql));
    }

    return true;
}

bool CDatabaseMysql::pexecute(const char* format, ...)
{
    if (!format)
        return false;

    va_list ap;
    char szQuery[MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (res == -1)
    {
        //LOGE << "SQL Query truncated (and not execute) for format: " << format;
        return false;
    }

    if (!_mysql)
        return false;

    {
        int iTempRet = mysql_query(_mysql, szQuery);
        if (iTempRet)
        {
            unsigned int uErrno = mysql_errno(_mysql);
            //LOGE << "CDatabaseMysql::Query, mysql is abnormal, errno : " << uErrno;
            if (CR_SERVER_GONE_ERROR == uErrno)
            {
                //LOGE << "CDatabaseMysql::Query, mysql is disconnected!";
                if (false == initialize(_dbInfo.strHost, _dbInfo.strUser,
                    _dbInfo.strPwd, _dbInfo.strDBName))
                {
                    return false;
                }
                //LOGI << szQuery;
                iTempRet = mysql_query(_mysql, szQuery);
                if (iTempRet)
                {
                    //LOGE << "SQL: " << szQuery;
                    //LOGE << "query ERROR: " << mysql_error(_mysql);
                }
            }
            else
            {
                //LOGE << "SQL: " << szQuery;
                //LOGE << "query ERROR: " << mysql_error(_mysql);
            }
            return false;
        }
    }

    return true;
}

void CDatabaseMysql::clearStoredResults()
{
    if (!_mysql)
    {
        return;
    }

    MYSQL_RES* result = NULL;
    while (!mysql_next_result(_mysql))
    {
        if ((result = mysql_store_result(_mysql)) != NULL)
        {
            mysql_free_result(result);
        }
    }
}

uint32_t CDatabaseMysql::getInsertID()
{
    return (uint32_t)mysql_insert_id(_mysql);
}

int32_t CDatabaseMysql::escapeString(char* szDst, const char* szSrc, uint32_t uSize)
{
    if (_mysql == NULL)
    {
        return 0;
    }
    if (szDst == NULL || szSrc == NULL)
    {
        return 0;
    }

    return mysql_real_escape_string(_mysql, szDst, szSrc, uSize);
}
