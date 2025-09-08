#!/usr/bin/env python3

import cgi
import cgitb

cgitb.enable()  # Enable detailed error messages for debugging

print("Content-Type: text/html")
print()  # Blank line required

form = cgi.FieldStorage()
name = form.getvalue("name", "Webserv User")

print(f"""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <title>CGI Test</title>
</head>
<body>
    <h1>Hello, {name}!</h1>
    <p>This is a test response from CGI script.</p>
    <a href="/">Back to index</a>
</body>
</html>
""")
