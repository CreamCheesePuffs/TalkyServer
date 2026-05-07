#define BOOST_TEST_MAIN
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include "net/Buffer.h"

#include <string>

using net::Buffer;

namespace {

std::string readAll(Buffer& buf)
{
    const char* data = buf.peek();
    size_t len = buf.readableBytes();
    std::string out(data, data + len);
    buf.retrieveAll();
    return out;
}

} // namespace

BOOST_AUTO_TEST_CASE(testBufferInitialState)
{
    Buffer buf;
    BOOST_CHECK_EQUAL(buf.readableBytes(), 0u);
    BOOST_CHECK_EQUAL(buf.writableBytes(), Buffer::kInitialSize);
    BOOST_CHECK_EQUAL(buf.prependableBytes(), Buffer::kCheapPrepend);
}

BOOST_AUTO_TEST_CASE(testBufferAppendRetrieve)
{
    Buffer buf;
    const std::string payload(200, 'x');
    buf.append(payload);

    std::string appended(buf.peek(), buf.peek() + buf.readableBytes());
    BOOST_CHECK_EQUAL(appended, payload);
    BOOST_CHECK_EQUAL(buf.readableBytes(), payload.size());
    BOOST_CHECK_EQUAL(buf.writableBytes(), Buffer::kInitialSize - payload.size());

    BOOST_CHECK(buf.retrieve(50));
    BOOST_CHECK_EQUAL(buf.readableBytes(), payload.size() - 50);
    BOOST_CHECK_EQUAL(buf.prependableBytes(), Buffer::kCheapPrepend + 50);

    std::string remaining = readAll(buf);
    BOOST_CHECK_EQUAL(remaining, payload.substr(50));
    BOOST_CHECK_EQUAL(buf.readableBytes(), 0u);
    BOOST_CHECK_EQUAL(buf.writableBytes(), Buffer::kInitialSize);
}

BOOST_AUTO_TEST_CASE(testBufferMakeSpaceAndDataIntegrity)
{
    Buffer buf;
    std::string a(600, 'a');
    std::string b(400, 'b');

    buf.append(a);
    BOOST_CHECK(buf.retrieve(500));
    buf.append(b);

    std::string expected = std::string(100, 'a') + b;
    std::string actual(buf.peek(), buf.peek() + buf.readableBytes());
    BOOST_CHECK_EQUAL(actual, expected);

    buf.retrieveAll();
    BOOST_CHECK_EQUAL(buf.readableBytes(), 0u);
    BOOST_CHECK_EQUAL(buf.prependableBytes(), Buffer::kCheapPrepend);
}
