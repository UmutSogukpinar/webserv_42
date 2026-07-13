#ifndef HTTP_CONSTANTS_HPP
# define HTTP_CONSTANTS_HPP

# include <cstddef>

namespace http
{
    static const std::size_t HEADER_BUFFER_SIZE = 8192;
    static const std::size_t MAX_BODY_SIZE = 10 * 1024 * 1024;

    static const char HEADER_END[] = "\r\n\r\n";
    static const char CONTENT_LENGTH_HEADER[] = "content-length";
    static const char CONTENT_TYPE_HEADER[] = "content-type";
    static const char HOST_HEADER[] = "host";
    static const char TRANSFER_ENCODING_HEADER[] = "transfer-encoding";
    static const char CONNECTION_HEADER[] = "connection";
    static const char COOKIES_HEADER[] = "cookie";

    static const char HTTP_VERSION_1_0[] = "HTTP/1.0";
    static const char HTTP_VERSION_1_1[] = "HTTP/1.1";
    static const char CONNECTION_CLOSE[] = "close";
    static const char CONNECTION_OPEN[] = "keep-alive";
    static const char TRANSFER_ENCODING_CHUNKED[] = "chunked";
}

#endif
