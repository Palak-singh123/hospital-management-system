-- MySQL Workbench demonstration. Run after launching the MySQL edition.
-- All read-only queries below operate on the actual C++ application's records.
USE hospital_management;
SHOW TABLES;
DESCRIBE patients;
DESCRIBE appointments;
SELECT id,name,age,gender,blood,phone FROM patients ORDER BY id;
SELECT id,name,specialty,fee FROM doctors ORDER BY id;
-- INNER JOIN: appointment details
SELECT a.id,p.name AS patient,d.name AS doctor,a.`day`,a.`time`,a.status
FROM appointments a JOIN patients p ON p.id=a.patient_id
JOIN doctors d ON d.id=a.doctor_id ORDER BY a.id;
-- LEFT JOIN and aggregation: all rooms, including empty rooms
SELECT r.id,r.number,r.beds,COUNT(a.id) AS occupied,r.beds-COUNT(a.id) AS free_beds
FROM rooms r LEFT JOIN admissions a ON a.room_id=r.id AND a.discharged IS NULL
GROUP BY r.id,r.number,r.beds ORDER BY r.id;
-- GROUP BY and SUM: bill totals by payment status
SELECT status,COUNT(*) AS bill_count,SUM(amount) AS total_inr FROM bills GROUP BY status;
-- Subquery: patients who have appointments
SELECT id,name FROM patients WHERE id IN (SELECT patient_id FROM appointments);
-- View-like reporting query: patient balances (no schema changes)
SELECT p.id,p.name,COALESCE(SUM(CASE WHEN b.status='Unpaid' THEN b.amount ELSE 0 END),0) AS unpaid_inr
FROM patients p LEFT JOIN bills b ON b.patient_id=p.id GROUP BY p.id,p.name;
-- Constraints and indexes
SHOW CREATE TABLE appointments;
SHOW CREATE TABLE admissions;
-- Transaction / DML demonstration with fictional data; ROLLBACK preserves your data.
START TRANSACTION;
INSERT INTO patients(name,age,gender,blood,phone,address,history,symptoms,emergency)
VALUES('DBMS Demo Patient',21,'Female','O+','9000000001','Demo address','','Fever','9000000002');
SET @demo_id=LAST_INSERT_ID();
UPDATE patients SET symptoms='Recovered' WHERE id=@demo_id;
SELECT id,name,symptoms FROM patients WHERE id=@demo_id;
DELETE FROM patients WHERE id=@demo_id;
ROLLBACK;
