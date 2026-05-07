#include "QueryResult.h"
#include "../base/AsyncLog.h"

QueryResult::QueryResult(MYSQL_RES *result, uint64_t rowCount, uint32_t fieldCount)
 : _fieldCount(fieldCount), _rowCount(rowCount)
{
    _result = result;
    _currentRow = new Field[_fieldCount];
    //assert(mCurrentRow);

    MYSQL_FIELD *fields = mysql_fetch_fields(_result);

    for (uint32_t i = 0; i < _fieldCount; i++)
    {
        //TODO: 这个地方要不要判断为NULL？
        if (fields[i].name != NULL)
        {
            _fieldNames[i] = fields[i].name;
            _fieldNamesVec.push_back(fields[i].name);
        }
        else
        {
            _fieldNames[i] = "";
            _fieldNamesVec.push_back("");
        }

        _currentRow[i].setType(convertNativeType(fields[i].type));
    }
}

QueryResult::~QueryResult(void)
{
    endQuery();
}

bool QueryResult::nextRow()
{
    MYSQL_ROW row;

    if (!_result)
        return false;

    row = mysql_fetch_row(_result);
    if (!row)
    {
        endQuery();
        return false;
    }

    unsigned long int *ulFieldLength;
    ulFieldLength = mysql_fetch_lengths(_result);
    for (uint32_t i = 0; i < _fieldCount; i++)
    {
        if(row[i] == NULL)
        {
            _currentRow[i]._isNull = true;
            _currentRow[i].setValue("", 0);
        }
        else
        {
            _currentRow[i]._isNull = false;
            _currentRow[i].setValue(row[i], ulFieldLength[i]);
        }

        _currentRow[i].setName(_fieldNames[i]);
    }

    return true;
}

void QueryResult::endQuery()
{
    if (_currentRow)
    {
        delete [] _currentRow;
        _currentRow = 0;
    }

    if (_result)
    {
        //LOGI << "QueryResult::EndQuery, mysql_free_result";
        mysql_free_result(_result);
        _result = 0;
    }
}

enum Field::DataTypes QueryResult::convertNativeType(enum_field_types mysqlType) const
{
    switch (mysqlType)
    {
        case FIELD_TYPE_TIMESTAMP:
        case FIELD_TYPE_DATE:
        case FIELD_TYPE_TIME:
        case FIELD_TYPE_DATETIME:
        case FIELD_TYPE_YEAR:
        case FIELD_TYPE_STRING:
        case FIELD_TYPE_VAR_STRING:
        case FIELD_TYPE_BLOB:
        case FIELD_TYPE_SET:
        case FIELD_TYPE_NULL:
            return Field::DB_TYPE_STRING;
        case FIELD_TYPE_TINY:

        case FIELD_TYPE_SHORT:
        case FIELD_TYPE_LONG:
        case FIELD_TYPE_INT24:
        case FIELD_TYPE_LONGLONG:
        case FIELD_TYPE_ENUM:
            return Field::DB_TYPE_INTEGER;
        case FIELD_TYPE_DECIMAL:
        case FIELD_TYPE_FLOAT:
        case FIELD_TYPE_DOUBLE:
            return Field::DB_TYPE_FLOAT;
        default:
            return Field::DB_TYPE_UNKNOWN;
    }
}
