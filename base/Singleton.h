#ifndef BASE_SINGLETON_H
#define BASE_SINGLETON_H

template<typename T>
class Singleton
{
public:
    static T& Instance()
    {
        static T instance;
        return instance;
    }

private:
    Singleton() = default;
    ~Singleton() = default;
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
};


#endif