# Organized C++ HTTP Server

This is the supplied single-file Windows C++ HTTP server split into smaller source files.
The program's existing routing, SQLite, session, static-file, and thread-pool logic has been
kept together by responsibility rather than rewritten.

## Project structure

```text
organized_http_server/
├── include/
│   └── common.h          # Shared includes, globals declarations, enums, prototypes
├── src/
│   ├── main.cpp          # Winsock startup, bind/listen, accept loop, shutdown
│   ├── globals.cpp       # Definitions of shared global state
│   ├── utils.cpp         # trim, lowercase, HTML escaping, HTTP status text
│   ├── database.cpp      # SQLite initialization, registration, authentication
│   ├── sessions.cpp     # Session ID generation, cookies, session validation
│   ├── http.cpp          # Request parsing, form decoding, HTTP response sending
│   ├── static_files.cpp  # URL decoding, MIME types, safe public-file lookup
│   ├── router.cpp        # URL and method routing
│   └── server.cpp        # Client handling, worker threads, shutdown handler
├── public/               # Put index.html, login.html, register.html, CSS, JS, images here
├── CMakeLists.txt
└── build.bat
```

## Build (Windows + MinGW-w64)

1. Install MinGW-w64 and make sure `g++` is available in Command Prompt.
2. Make SQLite3 headers and library available to the compiler/linker.
3. Put your website files inside `public/`.
4. Run `build.bat` from this folder.
5. Run `http_server.exe`, then open http://localhost:8080.

The linker libraries are Winsock (`ws2_32`), Windows BCrypt (`bcrypt`), and SQLite (`sqlite3`).

## Build with CMake

```bat
cmake -S . -B build
cmake --build build --config Release
```

## Important notes

- Run the executable with this project folder as its working directory. The database
  (`server.db`) and `public/` folder are resolved relative to that directory.
- The original code stores passwords as plain text in SQLite. This is not safe for a
  real application; use a password-hashing function such as Argon2id or bcrypt before
  deploying it.
- The in-memory session map is cleared when the server stops, so sessions do not persist
  across restarts.
- This split is an organizational refactor, not a security audit or a full HTTP-server rewrite.
