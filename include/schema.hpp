#pragma once
inline constexpr const char* schema=R"SQL(
CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY, username TEXT UNIQUE NOT NULL, salt TEXT NOT NULL, hash TEXT NOT NULL, role TEXT NOT NULL CHECK(role IN('admin','receptionist')));
CREATE TABLE IF NOT EXISTS patients(id INTEGER PRIMARY KEY AUTOINCREMENT,name TEXT NOT NULL,age INTEGER NOT NULL CHECK(age BETWEEN 0 AND 120),gender TEXT NOT NULL,blood TEXT NOT NULL,phone TEXT NOT NULL,address TEXT NOT NULL,history TEXT NOT NULL,symptoms TEXT NOT NULL,emergency TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS doctors(id INTEGER PRIMARY KEY AUTOINCREMENT,name TEXT NOT NULL,specialty TEXT NOT NULL,fee INTEGER NOT NULL CHECK(fee>=0),start TEXT NOT NULL,end TEXT NOT NULL,active INTEGER NOT NULL CHECK(active IN(0,1)),CHECK(start<end));
CREATE TABLE IF NOT EXISTS appointments(id INTEGER PRIMARY KEY AUTOINCREMENT,patient_id INTEGER NOT NULL REFERENCES patients(id),doctor_id INTEGER NOT NULL REFERENCES doctors(id),day TEXT NOT NULL,time TEXT NOT NULL,status TEXT NOT NULL DEFAULT 'Booked' CHECK(status IN('Booked','Completed','Cancelled')));
CREATE UNIQUE INDEX IF NOT EXISTS doctor_slot ON appointments(doctor_id,day,time) WHERE status!='Cancelled';
CREATE UNIQUE INDEX IF NOT EXISTS patient_slot ON appointments(patient_id,day,time) WHERE status!='Cancelled';
CREATE TABLE IF NOT EXISTS rooms(id INTEGER PRIMARY KEY AUTOINCREMENT,number TEXT UNIQUE NOT NULL,kind TEXT NOT NULL,beds INTEGER NOT NULL CHECK(beds>0),rate INTEGER NOT NULL CHECK(rate>=0));
CREATE TABLE IF NOT EXISTS admissions(id INTEGER PRIMARY KEY AUTOINCREMENT,patient_id INTEGER NOT NULL REFERENCES patients(id),room_id INTEGER NOT NULL REFERENCES rooms(id),admitted TEXT NOT NULL,discharged TEXT,rate INTEGER NOT NULL CHECK(rate>=0));
CREATE UNIQUE INDEX IF NOT EXISTS active_admission ON admissions(patient_id) WHERE discharged IS NULL;
CREATE TABLE IF NOT EXISTS bills(id INTEGER PRIMARY KEY AUTOINCREMENT,patient_id INTEGER NOT NULL REFERENCES patients(id),appointment_id INTEGER UNIQUE REFERENCES appointments(id),admission_id INTEGER UNIQUE REFERENCES admissions(id),description TEXT NOT NULL,amount INTEGER NOT NULL CHECK(amount>=0),status TEXT NOT NULL DEFAULT 'Unpaid' CHECK(status IN('Unpaid','Paid','Void')),created TEXT NOT NULL DEFAULT CURRENT_DATE);
CREATE TABLE IF NOT EXISTS settings(key TEXT PRIMARY KEY,value TEXT NOT NULL);
INSERT OR IGNORE INTO doctors(id,name,specialty,fee,start,end,active) SELECT 1,'Dr. Sharma','General Medicine',500,'09:00','17:00',1 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE key='seeded');
INSERT OR IGNORE INTO doctors(id,name,specialty,fee,start,end,active) SELECT 2,'Dr. Verma','Dental',700,'10:00','16:00',1 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE key='seeded');
INSERT OR IGNORE INTO rooms(id,number,kind,beds,rate) SELECT 1,'101','General Ward',4,1000 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE key='seeded');
INSERT OR IGNORE INTO rooms(id,number,kind,beds,rate) SELECT 2,'201','Private Room',1,2500 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE key='seeded');
INSERT OR IGNORE INTO settings VALUES('seeded','1');
)SQL";
