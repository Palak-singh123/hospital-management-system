# Hospital Management System

A menu-driven C++17 mini project with SQLite and MySQL backends for Object Oriented Programming and Database Management Systems. It demonstrates patient records, doctor availability, scheduling, admissions, billing and local role-based authentication.

## Features

- Patient registration with ID, name, age, gender, blood group, phone, address, medical history, symptoms and emergency contact; search, edit and restricted deletion.
- Doctor directory, consultation fees, daily availability hours, active/inactive status and admin editing.
- Appointments: book, list, reschedule, cancel and complete. Conflicting doctor/patient slots are rejected.
- Rooms: capacity, free beds, admission and discharge with automatic room bills.
- Consultation and treatment bills, paid/unpaid/void status and dashboard totals.
- Admin and receptionist accounts; passwords are salted and hashed using PBKDF2-HMAC-SHA256 (600,000 iterations). Password changes supported.
- SQLite or MySQL persistence, foreign keys, unique indexes, prepared statements and transactions.

## Run on macOS (Apple Silicon or Intel)

Install Xcode command-line tools if the compiler is missing (`xcode-select --install`). Open a terminal in the extracted project directory (the one containing `src` and `include`).

```bash
clang++ -std=c++17 -Iinclude src/main.cpp -lsqlite3 -framework Security -o hospital_app
./hospital_app
```

No Homebrew dependency is required for this build on a normal macOS SDK. macOS uses CommonCrypto and Security for password hashing and randomness.

### First launch

Create two passwords (at least 8 characters), confirming each when prompted. Then log in using the username `admin` or `receptionist` and the corresponding password you created. There are **no default passwords**. Two fictional doctors and two sample rooms are seeded automatically. Patients are initially empty.

Choose option **1** to register a patient. Use fictional data only. Gender and blood group are numbered selections. Option **0** logs out; answer `n` to exit.

### Linux / CMake build and tests

Linux dependencies (Debian/Ubuntu): `sudo apt install build-essential cmake libsqlite3-dev libssl-dev python3`.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/hospital_app
```

CMake also works on macOS if installed. The two Python test suites use temporary SQLite databases, not your demo records. See [verification report](docs/test-report.md) for executed checks and limitations. GitHub Actions is configured to build and test on Linux and macOS. It runs when the repository is pushed; remote CI is not yet verified.

## MySQL edition (for DBMS lab and MySQL Workbench)

Both editions share the same C++ domain logic, authentication and 23 menu operations. The MySQL edition connects directly to a running server using the C client library and prepared statements. The databases are independent: use the MySQL edition when you want to see the same records in Workbench. It does not migrate or synchronize SQLite data.

### One-time setup on Mac

1. Start your existing MySQL 8.0.16+ server (MySQL Workbench is only a client). If you do not have a server, install and start one with your preferred method, e.g. Homebrew `brew install mysql` and `brew services start mysql`.
2. Connect as a database administrator in MySQL Workbench and run `sql/setup_mysql.sql`. Create a local `hms_app` account with permissions on `hospital_management` only, using the commented example with your own password. If you already have such an account, use it instead. Never commit credentials.
3. Install the client development tools if missing: `brew install cmake pkg-config mysql-client`. From this project directory run:

```bash
bash scripts/run-mysql.sh
```

The script compiles the MySQL edition and prompts for your **database account** credentials. On the first application launch, separately create the **hospital admin and receptionist passwords**. It automatically creates tables and seeds the two demo doctors and rooms. No real patient data is included.

If your server runs on a different port or host, set `HMS_MYSQL_PORT` or `HMS_MYSQL_HOST` before running. The default schema is `hospital_management`. `HMS_MYSQL_DB` can select another existing schema. On Linux install `default-libmysqlclient-dev pkg-config` in addition to the SQLite build dependencies; CMake with `-DHMS_BUILD_MYSQL=ON` builds both targets. A MySQL server is necessary for runtime use.

### Workbench demonstration

Open `sql/dbms_demo.sql` in Workbench, select the `hospital_management` schema and run the queries. Patient registrations and appointments made in the MySQL edition appear in the same tables. The file demonstrates DDL inspection, joins, aggregation, subqueries, constraints and transactional CRUD (rolled back). `sql/mysql_schema.sql` and `sql/mysql_seed.sql` are included for independent schema creation; the C++ application also embeds these scripts and runs them automatically. The SQLite edition still works offline with the original compilation command.

### Verification

Both executables compiled in Linux using SQLite and MariaDB-compatible client headers. The two SQLite suites passed. No live MySQL server was available in the build environment; the MySQL runtime integration is not yet verified. A separate GitHub Actions job with MySQL 8 and a disposable test database is configured to run `tests/mysql_integration.py` after upload. No Oracle backend is included.

## Example patient registration

| Prompt | Demo input |
|---|---|
| Full name | Rahul Sharma |
| Age | 25 |
| Gender | 1 (Male) |
| Blood group | 3 (B+) |
| Contact number | 9876543210 |
| Address | Lucknow |
| Medical history | None |
| Symptoms | Fever |
| Emergency contact | 9876543211 |

Use option 2 to view the patient. Then try option 6 (doctors), option 9 (book an appointment within a doctor's listed hours), option 20 (bills) and option 22 (dashboard).

## Roles

| Action | Admin | Receptionist |
|---|---|---|
| Register/search/update patients | Yes | Yes |
| Delete patient without linked records | Yes | No |
| View doctors and rooms | Yes | Yes |
| Add/update doctors, add rooms | Yes | No |
| Appointments, admissions and billing | Yes | Yes |
| Dashboard and own password change | Yes | Yes |

## Project structure

```text
hospital-management-dual/
├── .github/workflows/ci.yml
├── data/.gitkeep
├── docs/design.md
├── docs/sample-run.txt
├── include/auth.hpp
├── include/database.hpp
├── include/sqlite_database.hpp
├── include/mysql_database.hpp
├── include/mysql_schema.hpp
├── sql/
├── scripts/run-mysql.sh
├── include/schema.hpp
├── src/main.cpp
├── tests/integration.py
├── tests/edge_cases.py
├── tests/mysql_integration.py
├── docs/test-report.md
├── .gitignore
├── CMakeLists.txt
└── README.md
```

## OOP and DBMS concepts

`Person` is an abstract base class; `Patient` and `Doctor` inherit from it and override `fields()`. Their details are encapsulated, and registration invokes the method through a base-class reference (runtime polymorphism). `Hospital` coordinates domain operations; `Database` owns a SQLite or MySQL connection, and `Transaction` uses RAII to roll back on failure. See [design notes](docs/design.md) for ER diagram, relationships and business rules.

## Storage and limitations

In SQLite mode, the database is created at `data/hospital.sqlite3` relative to the working directory. An alternative path can be supplied as the first CLI argument. Local database files and binaries are excluded from Git. The earlier HMS1 text-file version is a separate application; data is **not automatically migrated**. Keep its folder intact or re-enter fictional records.

This is an educational console application, not production hospital software. It has no web/graphical UI, network service, actual payment processing, refund workflow, encryption at rest, medical advice, or production-grade access auditing. Doctor schedules use daily hours and exact time-slot conflicts, not a full calendar or appointment durations. Past dates are permitted for demo/historical entries. Room fees use the admission-time rate and at least one day of billing. Patient deletion is blocked when related history exists. Paid appointment cancellation is blocked. The local machine owner or MySQL administrator can access the database directly, so never enter real patient information.

## Upload to GitHub

Create an empty GitHub repository named `hospital-management-system-cpp` (do not initialize README). Then run inside this folder:

```bash
git init
git add .
git status
git commit -m "Build C++ hospital management system with SQLite and MySQL"
git branch -M main
git remote add origin https://github.com/YOUR-USERNAME/hospital-management-system-cpp.git
git push -u origin main
```

If you already have a repository with this name, use a new name or update the existing repository deliberately rather than force-pushing. Check that the local database and executable are absent from staged files.
