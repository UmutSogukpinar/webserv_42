#!/usr/bin/env python3

import os
import re
import sys
from urllib.parse import parse_qs


def respond(status, content_type, body=b""):
    sys.stdout.buffer.write((f"Status: {status}\r\n").encode("ascii"))
    sys.stdout.buffer.write((f"Content-Type: {content_type}\r\n").encode("ascii"))
    sys.stdout.buffer.write(b"\r\n")
    sys.stdout.buffer.write(body)


params = parse_qs(os.environ.get("QUERY_STRING", ""))
filename = params.get("name", [""])[0]

if not re.fullmatch(r"[A-Za-z0-9._-]+", filename):
    respond("400 Bad Request", "text/plain", b"Invalid file name\n")
    raise SystemExit(0)

script_dir = os.path.dirname(os.path.abspath(__file__))
upload_path = os.path.join(script_dir, "..", "public", "uploads", filename)
method = os.environ.get("REQUEST_METHOD", "GET")

try:
    if method == "POST":
        length = int(os.environ.get("CONTENT_LENGTH", "0"))
        body = sys.stdin.buffer.read(length)
        if len(body) != length:
            respond("400 Bad Request", "text/plain", b"Incomplete request body\n")
        else:
            with open(upload_path, "wb") as uploaded:
                uploaded.write(body)
            respond("201 Created", "text/plain", b"Uploaded\n")
    elif method == "GET":
        with open(upload_path, "rb") as uploaded:
            respond("200 OK", "application/octet-stream", uploaded.read())
    elif method == "DELETE":
        os.unlink(upload_path)
        respond("204 No Content", "text/plain")
    else:
        respond("405 Method Not Allowed", "text/plain", b"Method not allowed\n")
except FileNotFoundError:
    respond("404 Not Found", "text/plain", b"File not found\n")
except (OSError, ValueError):
    respond("500 Internal Server Error", "text/plain", b"CGI storage error\n")
