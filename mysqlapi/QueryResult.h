#pragma once

//#include <assert.h>
#include <mysql/mysql.h>
#include <stdint.h>
#include <vector>
#include <map>

#include "Field.h"

class  QueryResult
{
    public:
        typedef std::map<uint32_t, std::string> FieldNames;

        QueryResult(MYSQL_RES* result, uint64_t rowCount, uint32_t fieldCount);
        virtual ~QueryResult();

        virtual bool nextRow();

        uint32_t getField_idx(const std::string& name) const
        {
            for(FieldNames::const_iterator iter = getFieldNames().begin(); iter != getFieldNames().end(); ++iter)
            {
                if(iter->second == name)
                    return iter->first;
            }

            //assert(false && "unknown field name");
            return uint32_t(-1);
        }

        Field* fetch() const { return _currentRow; }

        const Field & operator [] (int index) const
        {
            return _currentRow[index];
        }

        const Field& operator [] (const std::string &name) const
        {
            return _currentRow[getField_idx(name)];
        }

        uint32_t getFieldCount() const { return _fieldCount; }
        uint64_t getRowCount() const { return _rowCount; }
        FieldNames const& getFieldNames() const {return _fieldNames; }

        std::vector<std::string> const& getNames() const {return _fieldNamesVec;}

    private:
        enum Field::DataTypes convertNativeType(enum_field_types mysqlType) const;
    public:
        void endQuery();

    protected:
        Field *                     _currentRow;
        uint32_t                    _fieldCount;
        uint64_t                    _rowCount;
        FieldNames                  _fieldNames;
        std::vector<std::string>    _fieldNamesVec;

        MYSQL_RES*                  _result;
};
