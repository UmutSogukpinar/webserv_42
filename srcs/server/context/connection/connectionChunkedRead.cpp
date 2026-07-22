#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>

#include "server/context/connection/Connection.hpp"
#include "utils.hpp"

/**
 * @brief Consumes complete chunks until more input is needed or the body ends.
 */
void Connection::parseChunkedBody()
{
    ChunkParseResult result = CHUNK_CONSUMED;

    while (result == CHUNK_CONSUMED)
        result = parseNextChunk();
}

/**
 * @brief Parses and consumes one chunk from the input buffer.
 */
Connection::ChunkParseResult Connection::parseNextChunk()
{
    static const char CRLF[] = "\r\n";
    static const size_t CRLF_LEN = 2;

    const size_t lineEnd = inputBuffer_.find(CRLF);
    if (lineEnd == std::string::npos)
        return (CHUNK_INCOMPLETE);

    size_t chunkSize = 0;
    if (!parseChunkSize(inputBuffer_.substr(0, lineEnd), chunkSize))
        return (CHUNK_ERROR);

    if (!validateChunkBodyLimit(chunkSize))
        return (CHUNK_ERROR);

    const size_t chunkDataStart = lineEnd + CRLF_LEN;
    if (chunkSize == 0)
        return (consumeFinalChunk(chunkDataStart));

    return (consumeChunkData(chunkDataStart, chunkSize));
}

/**
 * @brief Converts a chunk-size line from hexadecimal to size_t.
 */
bool Connection::parseChunkSize(
    const std::string& chunkLine,
    size_t& chunkSize
)
{
    static const int HEX_BASE = 16;

    const size_t extensionPos = chunkLine.find(';');
    const std::string hexSize = chunkLine.substr(0, extensionPos);

    if (hexSize.empty() || hexSize[0] == '-' || hexSize[0] == '+')
    {
        setError(HTTP_BAD_REQUEST);
        return (false);
    }

    char* end = NULL;
    errno = 0;
    const unsigned long parsedSize = strtoul(hexSize.c_str(), &end, HEX_BASE);

    if (errno == ERANGE || end == hexSize.c_str() || *end != '\0' ||
        parsedSize > static_cast<unsigned long>(static_cast<size_t>(-1)))
    {
        setError(HTTP_BAD_REQUEST);
        return (false);
    }

    chunkSize = static_cast<size_t>(parsedSize);
    return (true);
}

/**
 * @brief Enforces the configured request-body limit without integer overflow.
 */
bool Connection::validateChunkBodyLimit(size_t chunkSize)
{
    const size_t bodySize = request_.getBodySize();
    const size_t maxBodySize = getMaxBodyClient();

    if (bodySize > maxBodySize || chunkSize > maxBodySize - bodySize)
    {
        setError(HTTP_PAYLOAD_TOO_LARGE);
        return (false);
    }

    return (true);
}

/**
 * @brief Waits for and consumes the trailer section after the zero chunk.
 */
Connection::ChunkParseResult Connection::consumeFinalChunk(
    size_t chunkDataStart
)
{
    static const char CRLF[] = "\r\n";
    static const size_t CRLF_LEN = 2;

    size_t messageEnd = std::string::npos;

    if (inputBuffer_.compare(chunkDataStart, CRLF_LEN, CRLF) == 0)
        messageEnd = chunkDataStart + CRLF_LEN;
    else
    {
        const size_t trailerEnd = inputBuffer_.find(
            http::HEADER_END,
            chunkDataStart
        );

        if (trailerEnd != std::string::npos)
            messageEnd = trailerEnd + std::strlen(http::HEADER_END);
    }

    if (messageEnd == std::string::npos)
    {
        if (inputBuffer_.size() - chunkDataStart > http::HEADER_BUFFER_SIZE)
        {
            setError(HTTP_HEADERS_TOO_LARGE);
            return (CHUNK_ERROR);
        }
        return (CHUNK_INCOMPLETE);
    }

    inputBuffer_.erase(0, messageEnd);
    state_ = PROCESSING;
    return (CHUNK_FINISHED);
}

/**
 * @brief Validates, appends, and removes one non-final chunk.
 */
Connection::ChunkParseResult Connection::consumeChunkData(
    size_t chunkDataStart,
    size_t chunkSize
)
{
    static const char CRLF[] = "\r\n";
    static const size_t CRLF_LEN = 2;

    if (chunkSize > static_cast<size_t>(-1) - chunkDataStart - CRLF_LEN)
    {
        setError(HTTP_BAD_REQUEST);
        return (CHUNK_ERROR);
    }

    const size_t chunkDataEnd = chunkDataStart + chunkSize;
    const size_t requiredSize = chunkDataEnd + CRLF_LEN;

    if (inputBuffer_.size() < requiredSize)
        return (CHUNK_INCOMPLETE);

    if (inputBuffer_.compare(chunkDataEnd, CRLF_LEN, CRLF) != 0)
    {
        setError(HTTP_BAD_REQUEST);
        return (CHUNK_ERROR);
    }

    request_.appendBody(inputBuffer_.substr(chunkDataStart, chunkSize));
    inputBuffer_.erase(0, requiredSize);
    return (CHUNK_CONSUMED);
}
