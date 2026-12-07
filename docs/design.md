# System design

## Architecture

```mermaid
flowchart TD
    U[Admin or receptionist] --> M[Console menu]
    M --> H[Hospital service]
    H --> A[Authentication and role checks]
    H --> P[Person / Patient / Doctor]
    H --> D[Database wrapper]
    D --> S[(SQLite)]
    D --> Q[(MySQL)]
```

## Class diagram

```mermaid
classDiagram
    Person <|-- Patient
    Person <|-- Doctor
    Hospital *-- Database
    Transaction --> Database
    Hospital ..> Patient
    Hospital ..> Doctor
    class Person {
      <<abstract>>
      #string name_
      +fields()* Row
    }
    class Patient {
      -Row details_
      +fields() Row
    }
    class Doctor {
      -Row details_
      +fields() Row
    }
    class Database {
      +query(sql,args) Rows
      +exec(sql)
    }
    class Hospital {
      +login() bool
      +menu()
      +run(op)
    }
```

## ER diagram

```mermaid
erDiagram
    PATIENTS ||--o{ APPOINTMENTS : books
    DOCTORS ||--o{ APPOINTMENTS : attends
    PATIENTS ||--o{ ADMISSIONS : has
    ROOMS ||--o{ ADMISSIONS : hosts
    PATIENTS ||--o{ BILLS : receives
    APPOINTMENTS o|--o| BILLS : consultation
    ADMISSIONS o|--o| BILLS : room_charge
    PATIENTS {
      int id PK
      string name
      int age
      string gender
      string blood
      string phone
      string address
      string history
      string symptoms
      string emergency
    }
    DOCTORS {
      int id PK
      string name
      string specialty
      int fee
      string start
      string end
      int active
    }
    APPOINTMENTS {
      int id PK
      int patient_id FK
      int doctor_id FK
      string day
      string time
      string status
    }
    ROOMS {
      int id PK
      string number UK
      int beds
      string kind
      int rate
    }
    ADMISSIONS {
      int id PK
      int patient_id FK
      int room_id FK
      string admitted
      string discharged
      int rate
    }
    BILLS {
      int id PK
      int patient_id FK
      int appointment_id FK
      int admission_id FK
      string description
      int amount
      string status
      string created
    }
    USERS {
      int id PK
      string username UK
      string salt
      string hash
      string role
    }
```

## Business rules

- Database foreign keys maintain referential integrity and protect records with related history.
- Partial unique indexes in SQLite and nullable generated-column unique indexes in MySQL prevent simultaneous active appointments for a doctor or patient and more than one active admission per patient.
- Room capacity is checked inside an immediate SQLite transaction or serialized MySQL application transaction; discharge releases capacity and creates a bill atomically.
- A consultation invoice is created at booking. Cancelling an unpaid appointment voids that invoice. A completed or paid appointment cannot be cancelled through the menu.
- Doctor fee changes do not alter existing consultation invoices; room rate is copied into admissions.
- Bills use whole INR amounts. Marking a bill paid records a status only, not a financial transaction.
- Users are separate from clinical records; passwords are salted and hashed. Access rules are enforced before privileged menu actions.
