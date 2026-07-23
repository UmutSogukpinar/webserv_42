<div align="center">
  <img src="https://raw.githubusercontent.com/ayogun/42-project-badges/main/badges/webservm.png" alt="webserv Banner" />
</div>

<div align="center">

# webserv

**A non-blocking HTTP/1.1 server, written from scratch in C++98 and modeled after NGINX.**

<img alt="42 badge" src="https://img.shields.io/badge/42-Project-black?style=for-the-badge" />
<img alt="Language C++98" src="https://img.shields.io/badge/Language-C%2B%2B98-blue?style=for-the-badge&logo=cplusplus" />
<img alt="Score" src="https://img.shields.io/badge/Score-125-success?style=for-the-badge" />

</div>

Runs single-threaded on a single `epoll` event loop — no external HTTP, socket, or CGI libraries — and parses a custom configuration file to serve static content, file uploads, and CGI scripts.

**Tech:** C++98 · Linux `epoll` · raw POSIX sockets · no external dependencies

---

## Table of contents

- [Core capabilities](#core-capabilities)
- [Architecture](#architecture)
- [Build & run](#build--run)
- [Configuration directives](#configuration-directives)
- [Features](#features)
- [Usage examples](#usage-examples)
- [Project structure](#project-structure)
- [Testing](#testing)
- [Resources](#resources)

---

## Core capabilities

- Configuration-driven server and location blocks, with `server` defaults cascading into `location` blocks
- Multiple servers / virtual hosts, routed by `Host` header and `server_name`
- Longest-prefix location matching (NGINX-style routing)
- Static file serving with `sendfile` streaming, index resolution, MIME-type detection, and autoindex
- Custom error pages per server/location, falling back to built-in defaults
- Per-location HTTP method filtering
- File uploads via `POST`/`PUT`, and deletion via `DELETE`, with location-scoped upload paths
- CGI/1.1 execution (Python, Node.js, PHP) over non-blocking pipes, with full CGI environment propagation
- Cookie forwarding between clients and CGI scripts
- HTTP redirects (301/302/303/307/308), chunked transfer-encoding, and keep-alive connections
- Config validation with source-location-aware diagnostics before the server ever binds a socket

All behavior — ports, virtual hosts, routing, and limits — is defined declaratively in the configuration file.

---

## Architecture

```
main.cpp → Config (tokenize/parse/validate) → Server → epoll event loop
                                                          ├── ListenerContext  (accept)
                                                          ├── ClientContext    (read/write, keep-alive)
                                                          └── CgiContext       (non-blocking pipe I/O)
```

| Module | Responsibility |
|---|---|
| `config/` | Tokenizer, parser, directive tree (`Server`, `Location`, `ListenDirective`, …) and their validation/cascading rules |
| `http/` | `Request` parsing (headers, chunked/fixed bodies) and `Response` building |
| `server/` | The epoll-driven run loop, per-connection contexts, and request processing (static files, uploads, autoindex, redirects, CGI dispatch) |
| `cgi/` | CGI environment setup, forking, and non-blocking pipe I/O for script execution |
| `utils/` | Small string, numeric, epoll, and file-system helpers shared across modules |

Every socket (listener, client, CGI pipe) is registered with `epoll` and driven purely by readiness events — the server never spawns a thread or blocks waiting on I/O.

---

## Build & run

**Requirements:** Linux, a C++98-compatible compiler (`c++`), `make`

```bash
make              # build → produces ./webserv at the repo root
make clean        # remove object files
make fclean       # remove object files + binary
make re           # fclean + build
```

```bash
./webserv config/valid/full_feat.conf
```

Any config under `config/valid/` can be substituted.

---

## Configuration directives

| Directive | Scope | Purpose |
|---|---|---|
| `listen` | server | Host/port to bind |
| `server_name` | server | Virtual host matching |
| `root` | server/location | Filesystem root |
| `index` | server/location | Default file for directory requests |
| `client_max_body_size` | server | Max accepted request body size |
| `error_page` | server/location | Custom error page per status code |
| `location` | server | Route/prefix block |
| `allowed_methods` | location | Restricts HTTP methods per route |
| `autoindex` | location | Enables directory listing |
| `upload_enable` | location | Enables file uploads |
| `upload_path` | location | Destination directory for uploads |
| `cgi_ext` | location | Extension → CGI interpreter mapping |
| `cgi_pass` | location | Path to the CGI interpreter binary |
| `return` | location | Redirect response |

For CGI locations, the script path is resolved by joining the location root with the request URI. CGI scripts must be regular, executable files.

---

## Features

**HTTP**
`GET`, `HEAD`, `POST`, `PUT`, `DELETE`, `OPTIONS` (where configured) · status-line/reason-phrase generation · keep-alive · chunked body decoding · per-stage timeouts (header, body, write, idle) · header parsing and forwarding

**Static content**
`sendfile`-based streaming from configured roots · autoindex · index fallback · MIME-type detection

**Uploads**
Configurable upload locations · file creation/replacement via `POST` or `PUT` · removal via `DELETE` · directory validation and permission checks

**CGI**
Interpreter selection by extension (`.py`, `.js`, `.php`) · scripts run as forked child processes wired over non-blocking pipes · standard CGI/1.1 environment variables (`REQUEST_METHOD`, `QUERY_STRING`, `PATH_INFO`, `SCRIPT_NAME`, `SCRIPT_FILENAME`, `CONTENT_LENGTH`, `CONTENT_TYPE`, `HTTP_COOKIE`) · `Set-Cookie` forwarding from CGI output to the client
Sample scripts in multiple languages live in [`cgi-bin/`](cgi-bin).

**Cookie tester**
[`cgi-bin/cgi_cookie_test.py`](cgi-bin/cgi_cookie_test.py) sets two cookies, echoes the incoming `HTTP_COOKIE`, and verifies cookies persist and forward correctly through CGI.

**Config validation**
Invalid configs (unclosed braces, bad ports, directives outside their allowed scope, etc.) are rejected with source-location-aware error messages. Sample broken configs live in [`config/invalid/`](config/invalid).

---

## Usage examples

Server assumed to be running on `127.0.0.1:18080`.

<details>
<summary><strong>Static content</strong></summary>

```bash
curl -i http://127.0.0.1:18080/
curl -i http://127.0.0.1:18080/index.html
```
</details>

<details>
<summary><strong>Directory listing</strong> (<code>/uploads/</code> has <code>autoindex on</code>)</summary>

```bash
curl -i http://127.0.0.1:18080/uploads/
```
</details>

<details>
<summary><strong>HEAD request</strong></summary>

```bash
curl -I http://127.0.0.1:18080/
```
</details>

<details>
<summary><strong>CGI — GET</strong></summary>

```bash
curl -i http://127.0.0.1:18080/cgi-bin/cgi_python.py
curl -i "http://127.0.0.1:18080/cgi-bin/cgi_python.py?name=webserv"
```
</details>

<details>
<summary><strong>CGI — POST</strong></summary>

```bash
curl -i -X POST -d "name=webserv&project=42" \
     http://127.0.0.1:18080/cgi-bin/cgi_python.py
```
</details>

<details>
<summary><strong>File upload</strong></summary>

```bash
echo "Webserv upload test" > /tmp/upload.txt
curl -i -X PUT --upload-file /tmp/upload.txt \
     http://127.0.0.1:18080/uploads/upload.txt
curl -i http://127.0.0.1:18080/uploads/upload.txt   # verify
```
</details>

<details>
<summary><strong>File deletion</strong></summary>

```bash
curl -i -X DELETE http://127.0.0.1:18080/uploads/upload.txt
```
</details>

<details>
<summary><strong>Redirects</strong></summary>

```bash
curl -i http://127.0.0.1:18080/r301/
curl -i http://127.0.0.1:18080/r302/
curl -i http://127.0.0.1:18080/r303/
curl -i http://127.0.0.1:18080/r307/
curl -i http://127.0.0.1:18080/r308/
curl -i -L http://127.0.0.1:18080/r301/   # follow automatically
```
</details>

<details>
<summary><strong>Error handling</strong></summary>

```bash
curl -i http://127.0.0.1:18080/does-not-exist
```
</details>

<details>
<summary><strong>CGI cookies</strong></summary>

```bash
curl -i -c cookies.txt http://127.0.0.1:18080/cgi-bin/cgi_cookie_test.py
curl -i -b cookies.txt http://127.0.0.1:18080/cgi-bin/cgi_cookie_test.py
```

Expected: the first response sets cookies, the second sends them back, and the CGI body echoes `HTTP_COOKIE`.
</details>

---

## Project structure

```
.
├── srcs/       # C++ implementation (config, http, server, cgi, utils)
├── includes/   # Project headers
├── config/     # Configuration files (config/valid/, config/invalid/)
├── cgi-bin/    # Sample CGI scripts (Python, Node.js, C, C++)
├── public/     # Static content, error pages, upload fixtures
└── .github/    # CI workflow (build + siege load test)
```

---

## Testing

CI ([`.github/workflow/webserv.yml`](.github/workflow/webserv.yml)) builds the project and load-tests it with [`siege`](https://github.com/JoeDog/siege) against concurrent connections on both configured ports to verify stability under load.

---

## Resources

**HTTP / CGI specifications**
- [MDN — HTTP overview](https://developer.mozilla.org/en-US/docs/Web/HTTP)
- [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 9112 — HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112)
- [RFC 3875 — CGI 1.1](https://www.rfc-editor.org/rfc/rfc3875)

**CGI runtimes**
- [Python `cgi` docs](https://docs.python.org/3/library/cgi.html)
- [Node.js `process.env`](https://nodejs.org/api/process.html#processenv)
- [PHP CGI/FastCGI configuration](https://www.php.net/manual/en/install.fpm.configuration.php)

**Behavioral reference**
- [NGINX documentation](https://nginx.org/en/docs/) — used for location matching, resolution order, and redirect semantics
