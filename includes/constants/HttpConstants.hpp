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

    namespace response
    {
        static const char LINE_END[] = "\r\n";
        static const char FIELD_SEPARATOR[] = ": ";
        static const char STATUS_SEPARATOR[] = " ";
        static const char ALLOW_HEADER[] = "Allow";
        static const char LOCATION_HEADER[] = "Location";
        static const char CONTENT_LENGTH_HEADER[] = "Content-Length";
        static const char CONTENT_TYPE_HEADER[] = "Content-Type";
        static const char CONNECTION_HEADER[] = "Connection";
        static const char SET_COOKIE_HEADER[] = "Set-Cookie";
        static const char EMPTY_CONTENT_LENGTH[] = "0";
    }

    namespace mime
    {
        static const char HTML[] = "text/html";
        static const char DEFAULT_TYPE[] = "application/octet-stream";

        struct TypeEntry
        {
            const char* extension;
            const char* contentType;
        };

        static const TypeEntry TYPES[] =
        {
            {"html", HTML},
            {"htm",  HTML},
            {"css",  "text/css"},
            {"js",   "application/javascript"},
            {"json", "application/json"},
            {"txt",  "text/plain"},
            {"png",  "image/png"},
            {"jpg",  "image/jpeg"},
            {"jpeg", "image/jpeg"},
            {"gif",  "image/gif"},
            {"svg",  "image/svg+xml"},
            {"ico",  "image/x-icon"},
            {"pdf",  "application/pdf"}
        };

        static const std::size_t TYPE_COUNT = sizeof(TYPES) / sizeof(TYPES[0]);
    }
}

#endif
