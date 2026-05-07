#ifndef BASE_TIMESTAMP_H
#define BASE_TIMESTAMP_H

#include <cstdint>
#include <string>
#include <algorithm>

class Timestamp
{
public:
    Timestamp() : _microSecondsSinceEpoch(0) {}
    ~Timestamp() = default;

    explicit Timestamp(int64_t microSecondsSinceEpoch)
    {
        _microSecondsSinceEpoch = microSecondsSinceEpoch;
    }

    Timestamp& operator+=(Timestamp lhs)
    {
        _microSecondsSinceEpoch += lhs._microSecondsSinceEpoch;
        return *this;
    }

    Timestamp& operator+=(int64_t lhs)
    {
        _microSecondsSinceEpoch += lhs;
        return *this;
    }

    Timestamp& operator-=(Timestamp lhs)
    {
        _microSecondsSinceEpoch -= lhs._microSecondsSinceEpoch;
        return *this;
    }

    Timestamp& operator-=(int64_t lhs)
    {
        _microSecondsSinceEpoch -= lhs;
        return *this;
    }

    int64_t microSecondsSinceEpoch() const
    {
        return _microSecondsSinceEpoch; 
    }

    bool valid() const
    {
        return _microSecondsSinceEpoch > 0;
    }

    static Timestamp now();
    // string toString() const;
    std::string toFormattedString() const;

    static constexpr int64_t kMicroSecondsPerSecond = 1000 * 1000;

private:
    int64_t _microSecondsSinceEpoch;
};


inline bool operator<(const Timestamp& lhs, const Timestamp& rhs)
{
    return lhs.microSecondsSinceEpoch() < rhs.microSecondsSinceEpoch();
}

inline bool operator>(const Timestamp& lhs, const Timestamp& rhs)
{
    return lhs.microSecondsSinceEpoch() > rhs.microSecondsSinceEpoch();
}

inline bool operator<=(const Timestamp& lhs, const Timestamp& rhs)
{
    return lhs.microSecondsSinceEpoch() <= rhs.microSecondsSinceEpoch();
}

inline bool operator==(const Timestamp& lhs, const Timestamp& rhs)
{
    return lhs.microSecondsSinceEpoch() == rhs.microSecondsSinceEpoch();
}

inline bool operator!=(const Timestamp& lhs, const Timestamp& rhs)
{
    return lhs.microSecondsSinceEpoch() != rhs.microSecondsSinceEpoch();
}

inline Timestamp addTime(Timestamp timestamp, int64_t microseconds)
{
    int64_t delta = microseconds;
    return Timestamp(timestamp.microSecondsSinceEpoch() + delta);
}

#endif // BASE_TIMESTAMP_H