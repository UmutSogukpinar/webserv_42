#!/usr/bin/env python3
import os

print("Set-Cookie: sid=abc123; Path=/; HttpOnly")
print("Set-Cookie: theme=dark; Path=/")
print("Content-Type: text/plain")
print()
print("HTTP_COOKIE=" + os.environ.get("HTTP_COOKIE", ""))
