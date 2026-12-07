# Dual database verification report

- Linux CMake build with `HMS_BUILD_MYSQL=ON`: both `hospital_app` and `hospital_mysql` compiled and linked successfully (MariaDB-compatible C client library).
- SQLite integration and edge-case tests: 2/2 passed (including CRUD, login, permissions, appointments, admission, billing, persistence and integrity).
- Live MySQL: not executed; no MySQL server or CLI was available in the build environment. MySQL-specific integration test and CI service configuration provided, not yet run remotely.
- macOS dual-backend build: not executed locally. The previous SQLite version ran on the user's Mac; new MySQL build requires client tools and a running server.
- No Oracle compatibility or SQLite-to-MySQL data migration is provided.
