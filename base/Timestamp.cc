#include "Timestamp.h"
#include <chrono>
#include <ctime>
#include <iostream>

Timestamp Timestamp::now() {
    int64_t current_micros = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    Timestamp timestamp(current_micros);

    return timestamp;
}

std::string Timestamp::toFormattedString() const {
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    
    std::tm tm_buf;
    #ifdef _WIN32
        localtime_s(&tm_buf, &tt);
    #else
        localtime_r(&tt, &tm_buf);
    #endif
    
    char buffer[40];
    std::strftime(buffer, sizeof(buffer), 
                 "[%Y-%m-%d %H:%M:%S]", &tm_buf);

    return buffer;
}


