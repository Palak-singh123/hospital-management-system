-- Run once in MySQL Workbench as a local database administrator.
CREATE DATABASE IF NOT EXISTS hospital_management CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE hospital_management;
-- Create a separate application account using Workbench Users and Privileges,
-- or uncomment these statements after replacing the placeholder with a strong password.
-- CREATE USER 'hms_app'@'localhost' IDENTIFIED BY 'REPLACE_WITH_YOUR_OWN_PASSWORD';
-- GRANT ALL PRIVILEGES ON hospital_management.* TO 'hms_app'@'localhost';
-- The C++ application creates the tables and seeds the doctors/rooms on launch.
-- Alternatively, select hospital_management and execute mysql_schema.sql, then mysql_seed.sql.
