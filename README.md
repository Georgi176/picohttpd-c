# picohttpd-c

[![HTTP Server C11 CI](https://github.com/Georgi176/picohttpd-c/actions/workflows/ci.yml/badge.svg)](https://github.com/Georgi176/picohttpd-c/actions/workflows/ci.yml)

Zero-dependency, event-driven **HTTP/1.1 server, static file engine, and live Linux JSON metrics API** written in strict **C11** (`-Wall -Wextra -Wpedantic -Werror`). Built for systems engineering, hackathons, and lightweight embedded/edge services.

## Features

- **HTTP/1.1 Request Parser & Router**: Parses `GET`/`HEAD` requests, strips query parameters cleanly, and rejects malformed requests (`400`) or unsupported methods (`405`).
- **Path-Traversal Protection**: Rejects `..` and backslash escapes with `403 Forbidden`, and sets `X-Content-Type-Options: nosniff`.
- **Built-In Live JSON Endpoints**:
  - `GET /health` — JSON health check (`{"status":"ok","server":"picohttpd-c"}`)
  - `GET /api/sys` — Live Linux OS, architecture, online CPU cores, and `/proc/meminfo` RAM stats in JSON
- **POSIX `poll()` Event Loop**: Serves multiple concurrent TCP clients cleanly without external libraries.
- **Memory-Safe & Verified**: Tested with unit tests, `cppcheck`, and **Valgrind** (`0 bytes` leaked).

## Build & Run

```bash
# Build with Make (or CMake + CTest)
make

# Run built-in routing demo
./build/picohttpd demo

# Start HTTP server on port 8080
./build/picohttpd serve --port 8080 --root public

# Test endpoints
curl http://127.0.0.1:8080/health
curl http://127.0.0.1:8080/api/sys
```

## Quality Checks

```bash
make test
make check      # cppcheck
make valgrind   # Valgrind leak check
```

## License

MIT
