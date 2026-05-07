#include "Field.h"

Field::Field() : _type(DB_TYPE_UNKNOWN)
{
    _isNull = false;
}

Field::Field(Field &f)
{
    _value = f._value;
    _fieldName = f._fieldName;

    _type = f.getType();
}

Field::Field(const char *value, enum Field::DataTypes type) : _type(type)
{
    _value = value;
}

Field::~Field()
{
}

void Field::setValue(const char *value, size_t uLen)
{
    //_value = value;
    _value.assign(value, uLen);
}
