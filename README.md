cpp-sqlite-template is a lightweight C++14 template for building local web-based tools with an embedded SQLite database and HTTP API.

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
* **db/** – SQLite wrapper with RAII semantics
* **http/** – HTTP server and API endpoints
* **feature/** – Optional external feature integration hooks
* **health/** – System status checks

## Extending

To add new features:

- Add database schema in `db/schema.cpp`
- Add logic in `service/`
- Expose via HTTP in `http/routes.cpp`
- Extend frontend in `resources/web`

The project follows a simple flow:
DB → Service → HTTP → Frontend

## Building

### Requirements

* C++14 compatible compiler (g++, clang++, or MinGW)
* make

(Note: SQLite is bundled via `third_party/sqlite3`)

### Build Commands

```bash
# Standard build
make

# Portable release build (platform-aware alias)
make release

# Explicit Linux release build
make release-linux

# Explicit Windows release build (MinGW/MSYS/Cygwin only)
make release-windows
```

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
  "message": "Failed to load dashboard data"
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

## SQLite

- License: Public Domain
- Source: https://www.sqlite.org
- Local path: third_party/sqlite3/

Each component remains under its respective license terms.

