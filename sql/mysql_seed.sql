-- Seed data shared by the C++ application and Workbench. No default passwords or patients.
INSERT INTO doctors(id,name,specialty,fee,`start`,`end`,active) SELECT 1,'Dr. Sharma','General Medicine',500,'09:00','17:00',1 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT INTO doctors(id,name,specialty,fee,`start`,`end`,active) SELECT 2,'Dr. Verma','Dental',700,'10:00','16:00',1 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT INTO rooms(id,number,kind,beds,rate) SELECT 1,'101','General Ward',4,1000 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT INTO rooms(id,number,kind,beds,rate) SELECT 2,'201','Private Room',1,2500 WHERE NOT EXISTS(SELECT 1 FROM settings WHERE `key`='seeded');
INSERT IGNORE INTO settings (`key`,value) VALUES('seeded','1');
