#!/usr/bin/env bash

set -euo pipefail

readonly upload_url="${1:-http://127.0.0.1:18080/uploads/ci-10gb-upload.bin}"
readonly expected_size=$((10 * 1024 * 1024 * 1024))
test_file="$(mktemp "${TMPDIR:-/tmp}/webserv-10gb-upload.XXXXXX")"
response_file="$(mktemp "${TMPDIR:-/tmp}/webserv-10gb-response.XXXXXX")"

cleanup() {
    rm -f -- "$test_file" "$response_file"
}
trap cleanup EXIT

# truncate creates a sparse file: its logical size is 10 GiB, but it consumes
# practically no disk space. curl still advertises the full Content-Length.
truncate -s "$expected_size" "$test_file"

actual_size="$(stat -c '%s' "$test_file")"
if [[ "$actual_size" -ne "$expected_size" ]]; then
    echo "Could not create a logical 10 GiB test file (got $actual_size bytes)." >&2
    exit 1
fi

set +e
http_code="$(curl \
    --silent \
    --show-error \
    --output "$response_file" \
    --write-out '%{http_code}' \
    --max-time 15 \
    --header 'Content-Type: application/octet-stream' \
    --header 'Expect: 100-continue' \
    --upload-file "$test_file" \
    "$upload_url")"
curl_status=$?
set -e

# Some curl versions report a send/receive error when the server deliberately
# closes an oversized request early. The HTTP response is authoritative here.
if [[ "$http_code" != "413" ]]; then
    echo "Expected HTTP 413 for a 10 GiB upload, got ${http_code:-no response}." >&2
    echo "curl exit status: $curl_status" >&2
    sed -n '1,20p' "$response_file" >&2
    exit 1
fi

echo "PASS: webserv rejected the 10 GiB upload with HTTP 413 before accepting its body."
