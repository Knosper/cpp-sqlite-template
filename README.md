cpp-sqlite-template is a lightweight C++17 template for building local web-based tools with an embedded SQLite database and HTTP API.

## Use Cases

This template is useful for:

- Local monitoring tools
- Internal dashboards
- Self-hosted utilities with a web UI

## Current Features

* **HTTP API Backend** – RESTful endpoints for health checks and dashboard data

  * `/api/health` – System health status with component checks
  * `/api/dashboard` – Dashboard payload (stats, data, hosts, ports)
* **SQLite Database** – Persistent storage with basic schema, hosts, and ports
* **Web Frontend** – Minimal HTML/CSS/JavaScript dashboard served from static files in `resources/web`
* **Cross-Platform Support** – Builds on Linux and Windows

## Architecture

* **app/** – Runtime configuration and filesystem path resolution
* **db/** – SQLite wrapper: `Database` (owns the connection), `Connection` (locked access), `Statement` (RAII prepared statement)
* **http/** – HTTP server and API endpoints
* **feature/** – Optional external feature integration hooks
* **service/** – Application logic used by the HTTP routes (dashboard, health checks)
* **health/** – Health status types

## Extending

To add new features:

- Add database schema in `db/schema.cpp`
- Add logic in `service/`
- Expose via HTTP in `http/routes.cpp`
- Extend frontend in `resources/web`

The project follows a simple flow:
DB → Service → HTTP → Frontend

### Database access

The single SQLite connection is shared by all HTTP worker threads. It can only
be reached through a `Connection`, which holds the database mutex while it
exists, so forgetting the lock is a compile error rather than a race:

```cpp
nlohmann::json HostService::list_hosts() const
{
    Connection conn = db_.connect();              // locks
    Statement stmt(conn, "SELECT id, ip FROM hosts WHERE id > ?;");
    stmt.bind(1, 10);
    nlohmann::json out = nlohmann::json::array();
    while (stmt.step())                           // throws DbError on SQL errors
        out.push_back({{"id", stmt.column_int64(0)}, {"ip", stmt.column_text(1)}});
    return out;
}                                                 // statement finalized, lock released
```

SQL errors are thrown as `DbError` (with the SQLite message). Route handlers
do not need their own try/catch: the server logs the error and answers with a
JSON 500 (see *API Error Format*).

The connection is opened with `foreign_keys=ON`, `journal_mode=WAL` and a 5 s
busy timeout.

## Building

### Requirements

* C++17 compatible compiler (g++ 9+, clang++ 9+, or MinGW-w64 GCC 9+)
* make

(Note: SQLite is bundled via `third_party/sqlite3`)

### Build Commands

```bash
# Standard build
make

# Release build for the current platform (binary, web assets, default conf.ini in ./release)
make release

# Unoptimised build with debug info
make DEBUG=1

# Unit and HTTP tests (doctest, in third_party/doctest)
make test

# Tests under sanitizers
make test SANITIZE=address,undefined
make test SANITIZE=thread
```

New `.cpp` files under `src/` and `tests/` are picked up automatically. Each
variant builds into its own directory under `build/`; run `make re` after
switching variants so `./app` is relinked.

## Running

```bash
./app          # Linux
./app.exe       # Windows
```

The server starts on `http://127.0.0.1:8080` by default.

Use `-c <path>` to specify a config file explicitly:

```bash
./app -c /path/to/conf.ini
```

## Runtime Directory Layout

the template uses a consistent layout. All runtime files live next to the executable or next to `conf.ini`.

### Development Layout (Repo Root)

```
./app
./conf.ini
./app.db
./resources/web/
```

### Release Layout (Portable)

```
release/
├── app / app.exe
├── conf.ini
├── app.db
└── resources/
    └── web/
```

Run from inside `release/`:

```bash
cd release && ./app
```

### Portability

The `release/` directory is self-contained and can be moved freely.

* Runtime paths (database, web files) are resolved relative to the executable or config file location. They are independent of the current working directory.
* Exception: if you pass a relative path via `-c <path>`, that path is resolved relative to the current working directory at invocation time

## Windows Notes

The Windows build uses **static linking** (`-static`, `-static-libgcc`, `-static-libstdc++`).

* No MinGW runtime DLLs are required
* The produced `.exe` should run standalone

## Example `conf.ini`

```ini
host=127.0.0.1
port=8080
db_path=./app.db
web_dir=./resources/web
log_level=info
# log_file=./app.log
```

## API Reference

### GET /api/health

```json
{
  "status": "ok",
  "checks": {
    "database": "ok",
    "feature": "missing"
  },
  "message": ""
}
```

### GET /api/dashboard

Returns aggregated data, hosts, ports, and statistics.

## API Error Format

```json
{
  "status": "error",
  "type": "internal_error",
  "message": "An unexpected error occurred"
}
```

## Path Resolution

| Path type          | Resolution                   |
| ------------------ | ---------------------------- |
| Absolute           | Used as-is                   |
| Relative in config | Relative to config directory |
| Default            | Relative to executable       |

## Developer Utilities

`dump_project.sh` creates a combined source dump for debugging or sharing.


## Third-Party Notices

This project includes the following third-party components:

## cpp-httplib

- License: MIT License
- Source: https://github.com/yhirose/cpp-httplib
- Local path: third_party/httplib/httplib.h

## nlohmann/json

- License: MIT License
- Source: https://github.com/nlohmann/json
- Local path: third_party/nlohmann/json.hpp

## cxxopts

- License: MIT License
- Source: https://github.com/jarro2783/cxxopts
- Local path: third_party/cxxopts/cxxopts.hpp

## doctest

- License: MIT License
- Source: https://github.com/doctest/doctest (v2.4.11)
- Local path: third_party/doctest/doctest.h (tests only)

## SQLite

- License: Public Domain
- Source: https://www.sqlite.org
- Local path: third_party/sqlite3/

Each component remains under its respective license terms.

