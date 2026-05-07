#pragma once

#include <algorithm>
#include <string>
#include <cstdint>

inline void toLowerString(std::string& str)
{
    for(size_t i = 0; i < str.size(); i++)
    {
        if(str[i] >= 'A' && str[i] <= 'Z')
        {
            str[i] = str[i] + ('a' - 'A');
        }
    }
}

class Field
{
    public:

        enum DataTypes
        {
            DB_TYPE_UNKNOWN = 0x00,
            DB_TYPE_STRING  = 0x01,
            DB_TYPE_INTEGER = 0x02,
            DB_TYPE_FLOAT   = 0x03,
            DB_TYPE_BOOL    = 0x04
        };

        Field();
        Field(Field &f);
        Field(const char *value, enum DataTypes type);

        ~Field();

        enum DataTypes getType() const { return _type; }

        std::string getString() const { return  _value; }
        std::string getCppString() const
        {
            return  _value;                    // std::string s = 0 have undefine result in C++
        }
        float getFloat() const { return static_cast<float>(atof( _value.c_str())); }
        bool getBool() const { return  atoi(_value.c_str()) > 0; }
        int32_t getInt32() const { return  static_cast<int32_t>(atol(_value.c_str())); }
        uint8_t getUInt8() const { return  static_cast<uint8_t>(atol(_value.c_str())); }
        uint16_t getUInt16() const { return  static_cast<uint16_t>(atol(_value.c_str())); }
        int16_t getInt16() const { return  static_cast<int16_t>(atol(_value.c_str())); }
        uint32_t getUInt32() const { return  static_cast<uint32_t>(atol(_value.c_str())); }
        uint64_t getUInt64() const
        {
            uint64_t value = 0;
            value = atoll(_value.c_str());
            return value;
        }

        void setType(enum DataTypes type) { _type = type; }

        void setValue(const char* value, size_t uLen);
        void setName(const std::string& strName)
        {
            _fieldName = strName;
            toLowerString(_fieldName);
        }
        const std::string& getName()
        {
            return _fieldName;
        }

        bool isNULL()
        {
            return _isNull;
        }

        template<typename T>
        void convertValue(T& value);

    public:
        bool                 _isNull;

    private:
        std::string          _value;
        std::string          _fieldName;
        enum DataTypes       _type;


};
