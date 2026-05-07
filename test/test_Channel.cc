// #define BOOST_TEST_MAIN
// #define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include "net/Channel.h"
#include "net/EventLoop.h"
#include "base/Timestamp.h"

#include <poll.h>

using net::Channel;
using net::EventLoop;

BOOST_AUTO_TEST_CASE(testHandleEventCallbacks)
{
    EventLoop loop;
    Channel channel(&loop, 0);

    int readCount = 0;
    int writeCount = 0;
    int closeCount = 0;
    int errorCount = 0;

    channel.setReadCallback([&](Timestamp) { ++readCount; });
    channel.setWriteCallback([&]() { ++writeCount; });
    channel.setCloseCallback([&]() { ++closeCount; });
    channel.setErrorCallback([&]() { ++errorCount; });

    channel.set_revents(POLLIN | POLLOUT);
    channel.handleEvent(Timestamp::now());

    BOOST_CHECK_EQUAL(readCount, 1);
    BOOST_CHECK_EQUAL(writeCount, 1);
    BOOST_CHECK_EQUAL(closeCount, 0);
    BOOST_CHECK_EQUAL(errorCount, 0);

    channel.set_revents(POLLERR | POLLNVAL);
    channel.handleEvent(Timestamp::now());

    BOOST_CHECK_EQUAL(errorCount, 1);

    channel.set_revents(POLLHUP);
    channel.handleEvent(Timestamp::now());

    BOOST_CHECK_EQUAL(closeCount, 1);
}

