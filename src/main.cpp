#include "database.hpp"
#include "auth.hpp"
#include "schema.hpp"
#ifdef HMS_MYSQL
#include "mysql_schema.hpp"
#endif
#include <iostream>
#include <filesystem>
#include <iomanip>
#include <regex>
#include <algorithm>
#include <limits>
#include <termios.h>
#include <unistd.h>
using namespace std;
struct EndInput{};
string ask(const string& label,bool required=true){cout<<label<<": "<<flush;string s;if(!getline(cin,s))throw EndInput{};if(s.size()>500 || (required && s.find_first_not_of(" \t")==string::npos))throw runtime_error("Invalid or empty input.");return s;}
string secret(const string& label){termios old{};bool hidden=isatty(STDIN_FILENO)&&tcgetattr(STDIN_FILENO,&old)==0; if(hidden){auto t=old;t.c_lflag&=~ECHO;hidden=tcsetattr(STDIN_FILENO,TCSANOW,&t)==0;}try{string s=ask(label);if(hidden){tcsetattr(STDIN_FILENO,TCSANOW,&old);cout<<'\n';}return s;}catch(...){if(hidden){tcsetattr(STDIN_FILENO,TCSANOW,&old);cout<<'\n';}throw;}}
string num(const string& label,int lo=1,int hi=10000000){auto s=ask(label);if(!regex_match(s,regex("[0-9]{1,9}")))throw runtime_error("Enter a whole number.");int n=stoi(s);if(n<lo||n>hi)throw runtime_error("Number out of range.");return to_string(n);}
string day(const string& label){auto s=ask(label+" (YYYY-MM-DD)");if(!regex_match(s,regex("[0-9]{4}-[0-9]{2}-[0-9]{2}")))throw runtime_error("Invalid date.");int y=stoi(s.substr(0,4)),m=stoi(s.substr(5,2)),d=stoi(s.substr(8,2));int days[]={31,28,31,30,31,30,31,31,30,31,30,31};if(y%400==0||(y%4==0&&y%100!=0))days[1]=29;if(y<1900||m<1||m>12||d<1||d>days[m-1])throw runtime_error("Invalid date.");return s;}
string clockTime(const string& label){auto s=ask(label+" (HH:MM)");if(!regex_match(s,regex("([01][0-9]|2[0-3]):[0-5][0-9]")))throw runtime_error("Invalid time.");return s;}
string phone(const string& label){auto s=ask(label);if(!regex_match(s,regex("[+]?[0-9]{10,15}")))throw runtime_error("Enter 10-15 digits, optional + prefix.");return s;}
string choice(const string& label,const Row& values){cout<<label<<" options:\n";for(size_t i=0;i<values.size();++i)cout<<i+1<<". "<<values[i]<<'\n';return values[stoi(num("Select",1,static_cast<int>(values.size())))-1];}
void table(const Row& headers,const Rows& rows){if(rows.empty()){cout<<"No records found.\n";return;}for(const auto& r:rows){cout<<"----------------------------------------\n";for(size_t i=0;i<headers.size();++i)cout<<left<<setw(19)<<headers[i]<<" : "<<r[i]<<'\n';}cout<<"----------------------------------------\n"<<rows.size()<<" record(s)\n";}
class Person {protected:string name_;explicit Person(string n):name_(move(n)){} public:virtual ~Person()=default;virtual Row fields() const=0;};
class Patient final:public Person {Row details_;public:Patient(string n,Row d):Person(move(n)),details_(move(d)){}Row fields()const override{Row r{name_};r.insert(r.end(),details_.begin(),details_.end());return r;}};
class Doctor final:public Person {Row details_;public:Doctor(string n,Row d):Person(move(n)),details_(move(d)){}Row fields()const override{Row r{name_};r.insert(r.end(),details_.begin(),details_.end());return r;}};
Patient readPatient(){auto n=ask("Full name");Row r; r.push_back(num("Age",0,120));r.push_back(choice("Gender",{"Male","Female","Other","Prefer not to say"}));r.push_back(choice("Blood group",{"A+","A-","B+","B-","AB+","AB-","O+","O-","Unknown"}));r.push_back(phone("Contact number"));r.push_back(ask("Address"));r.push_back(ask("Medical history (blank if none known)",false));r.push_back(ask("Symptoms (blank if none)",false));r.push_back(phone("Emergency contact"));return Patient(n,r);}
Doctor readDoctor(){auto n=ask("Doctor name");Row r{ask("Specialization"),num("Consultation fee (INR)",0),clockTime("Available from"),clockTime("Available until"),(choice("Availability",{"Active","Inactive"})=="Active"?"1":"0")};if(r[2]>=r[3])throw runtime_error("End time must follow start time.");return Doctor(n,r);}
class Hospital {
    Database db;string role;
    void admin(){if(role!="admin")throw runtime_error("Admin access required.");}
    Row one(const string& sql,const Row& args){auto rows=db.query(sql,args);if(rows.empty())throw runtime_error("Record not found.");return rows[0];}
    void changed(){if(db.changes()!=1)throw runtime_error("Record not found or action not permitted.");}
    void user(const string& name,const string& r){auto p=secret("Set "+name+" password (minimum 8 characters)");if(p.size()<8)throw runtime_error("Password too short.");if(p!=secret("Confirm password"))throw runtime_error("Passwords do not match.");auto s=salt();db.query("INSERT INTO users(username,salt,hash,role) VALUES(?,?,?,?)",{name,s,hashPassword(p,s),r});}
    void patients(const string& q="",bool id=false){table({"Patient ID","Name","Age","Gender","Blood group","Phone","Address","Medical history","Symptoms","Emergency contact"},db.query(id?"SELECT * FROM patients WHERE id=?":"SELECT * FROM patients WHERE instr(lower(name),lower(?))>0 ORDER BY id",{q}));}
    void doctors(){table({"Doctor ID","Name","Specialization","Fee (INR)","From","Until","Active (1/0)"},db.query("SELECT * FROM doctors ORDER BY id"));}
    void rooms(){table({"Room ID","Number","Type","Capacity","Rate/day (INR)","Free beds"},db.query("SELECT r.*,r.beds-(SELECT count(*) FROM admissions a WHERE a.room_id=r.id AND discharged IS NULL) FROM rooms r ORDER BY id"));}
    void checkSlot(const string& d,const string& t){auto x=one("SELECT fee,`start`,`end`,active FROM doctors WHERE id=?",{d});if(x[3]!="1"||t<x[1]||t>=x[2])throw runtime_error("Doctor unavailable at that time.");}
    void appointments(){table({"Appointment ID","Patient","Doctor","Date","Time","Status"},db.query("SELECT a.id,p.name,d.name,a.`day`,a.`time`,a.status FROM appointments a JOIN patients p ON p.id=a.patient_id JOIN doctors d ON d.id=a.doctor_id ORDER BY a.id"));}
    void bills(){table({"Bill ID","Patient","Description","Amount (INR)","Status","Created"},db.query("SELECT b.id,p.name,b.description,b.amount,b.status,b.created FROM bills b JOIN patients p ON p.id=b.patient_id ORDER BY b.id"));}
    void admissions(){table({"Admission ID","Patient","Room","Admitted","Discharged","Daily rate (INR)"},db.query("SELECT a.id,p.name,r.number,a.admitted,coalesce(a.discharged,'Still admitted'),a.rate FROM admissions a JOIN patients p ON p.id=a.patient_id JOIN rooms r ON r.id=a.room_id ORDER BY a.id"));}
public:
    explicit Hospital(const string& path):db(path){
#ifdef HMS_MYSQL
        db.script(mysql_schema);Transaction t(db);db.script(mysql_seed);t.commit();
#else
        Transaction t(db);db.exec(schema);t.commit();
#endif
    }
    bool login(){if(db.query("SELECT id FROM users LIMIT 1").empty()){cout<<"First launch: create local admin and receptionist passwords.\n";Transaction t(db);user("admin","admin");user("receptionist","receptionist");t.commit();}for(int i=0;i<3;i++){auto n=ask("Username");auto p=secret("Password");auto r=db.query("SELECT salt,hash,role FROM users WHERE username=?",{n});if(!r.empty()&&equalHash(hashPassword(p,r[0][0]),r[0][1])){role=r[0][2];cout<<"Logged in as "<<role<<".\n";return true;}cout<<"Invalid login.\n";}return false;}
    void menu(){for(;;){cout<<"\n==========================================\n       HOSPITAL MANAGEMENT SYSTEM\n       Role: "<<role<<"\n==========================================\n PATIENTS\n  1. Register patient     2. List patients\n  3. Search patient       4. Update patient\n  5. Delete patient (admin)\n DOCTORS\n  6. List doctors         7. Add doctor (admin)\n  8. Update doctor (admin)\n APPOINTMENTS\n  9. Book appointment    10. View appointments\n 11. Reschedule          12. Cancel\n 13. Complete appointment\n ROOMS & ADMISSIONS\n 14. Room availability   15. Add room (admin)\n 16. Admit patient       17. Discharge patient\n 18. View admissions\n BILLING\n 19. Add treatment charge 20. View bills\n 21. Mark bill paid\n 22. Dashboard           23. Change password\n  0. Logout\n";try{int op=stoi(num("Choice",0,23));if(op==0)return;run(op);}catch(const EndInput&){throw;}catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}}
    void run(int op){switch(op){
    case 1:{Patient p=readPatient();const Person& person=p;db.query("INSERT INTO patients(name,age,gender,blood,phone,address,history,symptoms,emergency) VALUES(?,?,?,?,?,?,?,?,?)",person.fields());cout<<"Patient registered. ID: "<<db.id()<<'\n';break;}
    case 2:patients();break;
    case 3:{auto mode=choice("Search by",{"ID","Name"});patients(mode=="ID"?num("Patient ID"):ask("Name"),mode=="ID");break;}
    case 4:{auto id=num("Patient ID");one("SELECT id FROM patients WHERE id=?",{id});cout<<"Re-enter all patient details.\n";auto r=readPatient().fields();r.push_back(id);db.query("UPDATE patients SET name=?,age=?,gender=?,blood=?,phone=?,address=?,history=?,symptoms=?,emergency=? WHERE id=?",r);changed();cout<<"Patient updated.\n";break;}
    case 5:{admin();auto id=num("Patient ID");if(ask("Type DELETE to confirm")!="DELETE")break;db.query("DELETE FROM patients WHERE id=?",{id});changed();cout<<"Patient deleted.\n";break;}
    case 6:doctors();break;
    case 7:{admin();Doctor d=readDoctor();const Person& person=d;db.query("INSERT INTO doctors(name,specialty,fee,`start`,`end`,active) VALUES(?,?,?,?,?,?)",person.fields());cout<<"Doctor added. ID: "<<db.id()<<'\n';break;}
    case 8:{admin();auto id=num("Doctor ID");auto r=readDoctor().fields();r.push_back(id);db.query("UPDATE doctors SET name=?,specialty=?,fee=?,`start`=?,`end`=?,active=? WHERE id=?",r);changed();cout<<"Doctor updated. Existing appointments unchanged.\n";break;}
    case 9:{auto p=num("Patient ID"),d=num("Doctor ID"),date=day("Date"),time=clockTime("Time");Transaction t(db);checkSlot(d,time);auto fee=one("SELECT fee FROM doctors WHERE id=?",{d})[0];db.query("INSERT INTO appointments(patient_id,doctor_id,`day`,`time`) VALUES(?,?,?,?)",{p,d,date,time});auto id=to_string(db.id());db.query("INSERT INTO bills(patient_id,appointment_id,description,amount,created) VALUES(?,?,'Consultation',?,CURRENT_DATE)",{p,id,fee});t.commit();cout<<"Appointment booked. ID: "<<id<<'\n';break;}
    case 10:appointments();break;
    case 11:{auto id=num("Appointment ID"),date=day("New date"),time=clockTime("New time");Transaction t(db);auto d=one("SELECT doctor_id FROM appointments WHERE id=? AND status='Booked'",{id})[0];checkSlot(d,time);db.query("UPDATE appointments SET `day`=?,`time`=? WHERE id=? AND status='Booked'",{date,time,id});changed();t.commit();cout<<"Appointment rescheduled.\n";break;}
    case 12:{auto id=num("Appointment ID");Transaction t(db);auto s=one("SELECT status FROM bills WHERE appointment_id=?",{id})[0];if(s=="Paid")throw runtime_error("Paid bill: cancellation requires manual refund handling (not implemented).");db.query("UPDATE appointments SET status='Cancelled' WHERE id=? AND status='Booked'",{id});changed();db.query("UPDATE bills SET status='Void' WHERE appointment_id=? AND status='Unpaid'",{id});t.commit();cout<<"Appointment cancelled.\n";break;}
    case 13:{Transaction t(db);db.query("UPDATE appointments SET status='Completed' WHERE id=? AND status='Booked'",{num("Appointment ID")});changed();t.commit();cout<<"Appointment completed.\n";break;}
    case 14:rooms();break;
    case 15:{admin();Row r{ask("Room number"),ask("Room type"),num("Bed capacity",1,100),num("Daily rate (INR)",0)};db.query("INSERT INTO rooms(number,kind,beds,rate) VALUES(?,?,?,?)",r);cout<<"Room added. ID: "<<db.id()<<'\n';break;}
    case 16:{auto p=num("Patient ID"),r=num("Room ID"),date=day("Admission date");Transaction t(db);auto x=one("SELECT beds-(SELECT count(*) FROM admissions WHERE room_id=rooms.id AND discharged IS NULL),rate FROM rooms WHERE id=?",{r});if(stoi(x[0])<=0)throw runtime_error("No free beds.");db.query("INSERT INTO admissions(patient_id,room_id,admitted,rate) VALUES(?,?,?,?)",{p,r,date,x[1]});auto id=db.id();t.commit();cout<<"Patient admitted. Admission ID: "<<id<<'\n';break;}
    case 17:{auto id=num("Admission ID"),date=day("Discharge date");Transaction t(db);auto r=one("SELECT patient_id,admitted,rate FROM admissions WHERE id=? AND discharged IS NULL",{id});if(date<r[1])throw runtime_error("Discharge cannot precede admission.");
#ifdef HMS_MYSQL
        auto amount=one("SELECT CAST(GREATEST(1,DATEDIFF(?,?))*? AS SIGNED)",{date,r[1],r[2]})[0];
#else
        auto amount=one("SELECT CAST(max(1,julianday(?)-julianday(?))*? AS INTEGER)",{date,r[1],r[2]})[0];
#endif
        db.query("UPDATE admissions SET discharged=? WHERE id=? AND discharged IS NULL",{date,id});changed();db.query("INSERT INTO bills(patient_id,admission_id,description,amount,created) VALUES(?,?,'Room charges',?,CURRENT_DATE)",{r[0],id,amount});t.commit();cout<<"Patient discharged. Room bill: INR "<<amount<<'\n';break;}
    case 18:admissions();break;
    case 19:{Row r{num("Patient ID"),ask("Treatment description"),num("Charge (INR)",1)};db.query("INSERT INTO bills(patient_id,description,amount,created) VALUES(?,?,?,CURRENT_DATE)",r);cout<<"Treatment bill added. ID: "<<db.id()<<'\n';break;}
    case 20:bills();break;
    case 21:{Transaction t(db);db.query("UPDATE bills SET status='Paid' WHERE id=? AND status='Unpaid'",{num("Bill ID")});changed();t.commit();cout<<"Bill marked paid.\n";break;}
    case 22:table({"Patients","Active doctors","Booked appointments","Current admissions","Unpaid total (INR)","Paid total (INR)"},db.query("SELECT (SELECT count(*) FROM patients),(SELECT count(*) FROM doctors WHERE active=1),(SELECT count(*) FROM appointments WHERE status='Booked'),(SELECT count(*) FROM admissions WHERE discharged IS NULL),(SELECT coalesce(sum(amount),0) FROM bills WHERE status='Unpaid'),(SELECT coalesce(sum(amount),0) FROM bills WHERE status='Paid')"));break;
    case 23:{auto n=ask("Your username"),p=secret("Current password");auto r=one("SELECT salt,hash FROM users WHERE username=? AND role=?",{n,role});if(!equalHash(hashPassword(p,r[0]),r[1]))throw runtime_error("Incorrect password.");auto np=secret("New password (minimum 8 characters)");if(np.size()<8||np!=secret("Confirm new password"))throw runtime_error("Invalid password or confirmation.");auto s=salt();db.query("UPDATE users SET salt=?,hash=? WHERE username=?",{s,hashPassword(np,s),n});cout<<"Password changed.\n";break;}
    }}
};
int main(int argc,char** argv){try{
#ifdef HMS_MYSQL
string path=argc>1?argv[1]:env("HMS_MYSQL_DB","hospital_management");cout<<"Database: MySQL ("<<path<<")\n";
#else
string path=argc>1?argv[1]:"data/hospital.sqlite3";auto parent=filesystem::path(path).parent_path();if(!parent.empty())filesystem::create_directories(parent);cout<<"Database: SQLite\n";
#endif
Hospital h(path);for(;;){try{if(!h.login())return 1;h.menu();cout<<"Logged out.\n";if(ask("Login again? (y/n)")!="y")return 0;}catch(const EndInput&){return 0;}catch(const exception& e){cerr<<"Error: "<<e.what()<<'\n';return 1;}}}catch(const exception& e){cerr<<"Fatal: "<<e.what()<<'\n';return 1;}}
