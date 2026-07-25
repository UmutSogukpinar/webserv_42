#!/usr/bin/env bash

set -euo pipefail

readonly cgi_url="${1:-http://127.0.0.1:18082/cgi-bin/upload_store.py}"
readonly remote_name="ci-upload-get-${$}.bin"
readonly remote_url="${cgi_url}?name=${remote_name}"
upload_file="$(mktemp "${TMPDIR:-/tmp}/webserv-upload-source.XXXXXX")"
download_file="$(mktemp "${TMPDIR:-/tmp}/webserv-upload-download.XXXXXX")"

cleanup() {
    curl --silent --output /dev/null --request DELETE "$remote_url" || true
    rm -f -- "$upload_file" "$download_file"
}
trap cleanup EXIT

# A real payload exercises CGI stdin, persistent storage, and CGI stdout.
# Keeping it modest makes the test reliable on CI while the server
# configuration itself uses the requested 10 GiB limit.
head -c $((1024 * 1024)) /dev/urandom > "$upload_file"

upload_code="$(curl \
    --silent \
    --show-error \
    --output /dev/null \
    --write-out '%{http_code}' \
    --request POST \
    --header 'Content-Type: application/octet-stream' \
    --data-binary "@$upload_file" \
    "$remote_url")"

if [[ "$upload_code" != "201" ]]; then
    echo "Expected HTTP 201 from the allowed upload, got $upload_code." >&2
    exit 1
fi

get_code="$(curl \
    --silent \
    --show-error \
    --output "$download_file" \
    --write-out '%{http_code}' \
    "$remote_url")"

if [[ "$get_code" != "200" ]]; then
    echo "Expected HTTP 200 from GET, got $get_code." >&2
    exit 1
fi

if ! cmp --silent "$upload_file" "$download_file"; then
    echo "Downloaded content differs from the uploaded content." >&2
    exit 1
fi

echo "PASS: CGI accepted an upload and CGI GET returned identical bytes under the 10 GiB config."
