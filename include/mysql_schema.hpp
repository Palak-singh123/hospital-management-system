#pragma once
inline constexpr const char* mysql_schema=R"SQL(
-- MySQL 8.0.16+ / MariaDB 10.5+, select an empty schema before running.
CREATE TABLE IF NOT EXISTS users (
 id INT PRIMARY KEY AUTO_INCREMENT, username VARCHAR(100) COLLATE utf8mb4_bin UNIQUE NOT NULL,
 salt CHAR(32) NOT NULL, hash CHAR(64) NOT NULL, role VARCHAR(20) NOT NULL CHECK(role IN('admin','receptionist'))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS patients (
 id INT PRIMARY KEY AUTO_INCREMENT, name VARCHAR(500) NOT NULL, age INT NOT NULL CHECK(age BETWEEN 0 AND 120),
 gender VARCHAR(30) NOT NULL, blood VARCHAR(10) NOT NULL, phone VARCHAR(16) NOT NULL,
 address TEXT NOT NULL, history TEXT NOT NULL, symptoms TEXT NOT NULL, emergency VARCHAR(16) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS doctors (
 id INT PRIMARY KEY AUTO_INCREMENT, name VARCHAR(500) NOT NULL, specialty VARCHAR(500) NOT NULL,
 fee INT NOT NULL CHECK(fee>=0), `start` CHAR(5) NOT NULL, `end` CHAR(5) NOT NULL,
 active INT NOT NULL CHECK(active IN(0,1)), CHECK(`start`<`end`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS appointments (
 id INT PRIMARY KEY AUTO_INCREMENT, patient_id INT NOT NULL, doctor_id INT NOT NULL,
 `day` CHAR(10) NOT NULL, `time` CHAR(5) NOT NULL, status VARCHAR(15) NOT NULL DEFAULT 'Booked' CHECK(status IN('Booked','Completed','Cancelled')),
 slot_guard INT GENERATED ALWAYS AS (CASE WHEN status='Cancelled' THEN NULL ELSE 1 END) STORED,
 CONSTRAINT fk_appointment_patient FOREIGN KEY(patient_id) REFERENCES patients(id),
 CONSTRAINT fk_appointment_doctor FOREIGN KEY(doctor_id) REFERENCES doctors(id),
 UNIQUE KEY doctor_slot(doctor_id,`day`,`time`,slot_guard), UNIQUE KEY patient_slot(patient_id,`day`,`time`,slot_guard)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS rooms (
 id INT PRIMARY KEY AUTO_INCREMENT, number VARCHAR(500) UNIQUE NOT NULL, kind VARCHAR(500) NOT NULL,
 beds INT NOT NULL CHECK(beds>0), rate INT NOT NULL CHECK(rate>=0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS admissions (
 id INT PRIMARY KEY AUTO_INCREMENT, patient_id INT NOT NULL, room_id INT NOT NULL,
 admitted CHAR(10) NOT NULL, discharged CHAR(10), rate INT NOT NULL CHECK(rate>=0),
 active_guard INT GENERATED ALWAYS AS (CASE WHEN discharged IS NULL THEN 1 ELSE NULL END) STORED,
 CONSTRAINT fk_admission_patient FOREIGN KEY(patient_id) REFERENCES patients(id),
 CONSTRAINT fk_admission_room FOREIGN KEY(room_id) REFERENCES rooms(id),
 UNIQUE KEY active_admission(patient_id,active_guard)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS bills (
 id INT PRIMARY KEY AUTO_INCREMENT, patient_id INT NOT NULL, appointment_id INT UNIQUE, admission_id INT UNIQUE,
 description VARCHAR(500) NOT NULL, amount BIGINT NOT NULL CHECK(amount>=0),
 status VARCHAR(15) NOT NULL DEFAULT 'Unpaid' CHECK(status IN('Unpaid','Paid','Void')), created DATE NOT NULL,
 CONSTRAINT fk_bill_patient FOREIGN KEY(patient_id) REFERENCES patients(id),
 CONSTRAINT fk_bill_appointment FOREIGN KEY(appointment_id) REFERENCES appointments(id),
 CONSTRAINT fk_bill_admission FOREIGN KEY(admission_id) REFERENCES admissions(id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
CREATE TABLE IF NOT EXISTS settings (`key` VARCHAR(100) PRIMARY KEY, value VARCHAR(500) NOT NULL) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
INSERT IGNORE INTO settings (`key`,value) VALUES('transaction_lock','1');

)SQL";
inline constexpr const char* mysql_seed=R"SQL(
-- Seed data shared by the C++ application and Workbench. No default passwords or patients.
INSERT INTO doctors(id,name,specialty,fee,`start`,`end`,active) SELECT 1,'Dr. Sharma','General Medicine',500,'09:00','17:00',1 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT INTO doctors(id,name,specialty,fee,`start`,`end`,active) SELECT 2,'Dr. Verma','Dental',700,'10:00','16:00',1 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT INTO rooms(id,number,kind,beds,rate) SELECT 1,'101','General Ward',4,1000 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT INTO rooms(id,number,kind,beds,rate) SELECT 2,'201','Private Room',1,2500 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT IGNORE INTO settings (`key`,value) VALUES('seeded','1');

)SQL";
