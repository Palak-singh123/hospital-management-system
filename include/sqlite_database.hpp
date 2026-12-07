#pragma once
#include <sqlite3.h>
#include <stdexcept>
#include <string>
#include <vector>
#include <initializer_list>
using Row = std::vector<std::string>;
using Rows = std::vector<Row>;
class Database {
    sqlite3* db_ = nullptr;
public:
    explicit Database(const std::string& path) {
        if(sqlite3_open(path.c_str(), &db_) != SQLITE_OK) { std::string e=sqlite3_errmsg(db_); sqlite3_close(db_); throw std::runtime_error(e); }
        sqlite3_busy_timeout(db_, 5000); exec("PRAGMA foreign_keys=ON;");
    }
    ~Database(){sqlite3_close(db_);}
    Database(const Database&)=delete;
    Database& operator=(const Database&)=delete;
    void exec(const std::string& sql){char* e=nullptr; if(sqlite3_exec(db_,sql.c_str(),nullptr,nullptr,&e)!=SQLITE_OK){std::string s=e?e:"Database error";sqlite3_free(e);throw std::runtime_error(s);}}
    Rows query(const std::string& sql, const Row& args={}){
        sqlite3_stmt* s=nullptr; if(sqlite3_prepare_v2(db_,sql.c_str(),-1,&s,nullptr)!=SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db_));
        struct Guard { sqlite3_stmt* s; ~Guard(){sqlite3_finalize(s);} } guard{s};
        if(sqlite3_bind_parameter_count(s)!=static_cast<int>(args.size())) throw std::runtime_error("SQL parameter mismatch");
        for(size_t i=0;i<args.size();++i) if(sqlite3_bind_text(s,static_cast<int>(i+1),args[i].c_str(),-1,SQLITE_TRANSIENT)!=SQLITE_OK) throw std::runtime_error("SQL bind failed");
        Rows result; int rc; while((rc=sqlite3_step(s))==SQLITE_ROW){Row row;for(int i=0;i<sqlite3_column_count(s);++i){auto p=sqlite3_column_text(s,i);row.emplace_back(p?reinterpret_cast<const char*>(p):"");}result.push_back(row);}
        if(rc!=SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db_)); return result;
    }
    long long id() const {return sqlite3_last_insert_rowid(db_);}
    int changes() const {return sqlite3_changes(db_);}
};
class Transaction {
    Database& db_; bool done_=false;
public:
    explicit Transaction(Database& db):db_(db){db_.exec("BEGIN IMMEDIATE;");}
    ~Transaction(){if(!done_)try{db_.exec("ROLLBACK;");}catch(...) {}}
    void commit(){db_.exec("COMMIT;");done_=true;}
};
