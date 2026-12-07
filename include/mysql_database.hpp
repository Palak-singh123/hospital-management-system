#pragma once
#include <mysql.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
using Row=std::vector<std::string>;
using Rows=std::vector<Row>;
inline std::string env(const char* name,const char* fallback="") {const char* p=std::getenv(name);return p?p:fallback;}
class Database {
    MYSQL* db_=nullptr;
    long long id_=0; int changes_=0;
    static std::runtime_error error(unsigned int code,const char* msg){
        // Stable application-level errors, shared with the SQLite test suites.
        if(code==1062)return std::runtime_error(std::string("UNIQUE constraint failed: ")+msg);
        if(code==1451||code==1452)return std::runtime_error(std::string("FOREIGN KEY constraint failed: ")+msg);
        return std::runtime_error(msg);
    }
public:
    explicit Database(const std::string& name){
        db_=mysql_init(nullptr); if(!db_)throw std::runtime_error("MySQL initialization failed");
        try{
            auto user=env("HMS_MYSQL_USER","hms_app"), pass=env("HMS_MYSQL_PASSWORD"), host=env("HMS_MYSQL_HOST","127.0.0.1");
            auto port=std::stoul(env("HMS_MYSQL_PORT","3306"));if(port<1||port>65535)throw std::runtime_error("Invalid MySQL port");
            unsigned int timeout=5;
            mysql_options(db_,MYSQL_OPT_CONNECT_TIMEOUT,&timeout);
            mysql_options(db_,MYSQL_SET_CHARSET_NAME,"utf8mb4");
            if(!mysql_real_connect(db_,host.c_str(),user.c_str(),pass.c_str(),name.c_str(),static_cast<unsigned int>(port),nullptr,CLIENT_FOUND_ROWS))throw error(mysql_errno(db_),mysql_error(db_));
        }catch(...){mysql_close(db_);db_=nullptr;throw;}
    }
    ~Database(){if(db_)mysql_close(db_);}
    Database(const Database&)=delete;Database& operator=(const Database&)=delete;
    void exec(const std::string& sql){
        if(mysql_real_query(db_,sql.c_str(),static_cast<unsigned long>(sql.size())))throw error(mysql_errno(db_),mysql_error(db_));
        if(auto* res=mysql_store_result(db_))mysql_free_result(res);
        else if(mysql_field_count(db_))throw error(mysql_errno(db_),mysql_error(db_));
    }
    // Only used for our static DDL and seeds (no semicolons in quoted values).
    void script(const std::string& sql){size_t start=0;while(start<sql.size()){auto end=sql.find(';',start);auto s=sql.substr(start,end==std::string::npos?end:end-start);if(s.find_first_not_of(" \n\r\t")!=std::string::npos)exec(s);if(end==std::string::npos)break;start=end+1;}}
    Rows query(const std::string& sql,const Row& args={}){
        auto* raw=mysql_stmt_init(db_);if(!raw)throw std::runtime_error("MySQL statement initialization failed");
        std::unique_ptr<MYSQL_STMT,decltype(&mysql_stmt_close)> stmt(raw,mysql_stmt_close);
        auto fail=[&](){return error(mysql_stmt_errno(raw),mysql_stmt_error(raw));};
        if(mysql_stmt_prepare(raw,sql.c_str(),static_cast<unsigned long>(sql.size())))throw fail();
        if(mysql_stmt_param_count(raw)!=args.size())throw std::runtime_error("SQL parameter mismatch");
        std::vector<MYSQL_BIND> bindings(args.size());std::vector<unsigned long> sizes(args.size());
        for(size_t i=0;i<args.size();++i){sizes[i]=static_cast<unsigned long>(args[i].size());bindings[i].buffer_type=MYSQL_TYPE_STRING;bindings[i].buffer=const_cast<char*>(args[i].data());bindings[i].buffer_length=sizes[i];bindings[i].length=&sizes[i];}
        if(!args.empty()&&mysql_stmt_bind_param(raw,bindings.data()))throw fail();
        using Flag=std::remove_pointer_t<decltype(MYSQL_BIND{}.is_null)>;
        Flag update=1;if(mysql_stmt_attr_set(raw,STMT_ATTR_UPDATE_MAX_LENGTH,&update))throw fail();
        if(mysql_stmt_execute(raw))throw fail();
        id_=static_cast<long long>(mysql_stmt_insert_id(raw));
        auto affected=mysql_stmt_affected_rows(raw);changes_=affected>static_cast<unsigned long long>(std::numeric_limits<int>::max())?0:static_cast<int>(affected);
        if(!mysql_stmt_field_count(raw))return {};
        if(mysql_stmt_store_result(raw))throw fail();
        std::unique_ptr<MYSQL_RES,decltype(&mysql_free_result)> meta(mysql_stmt_result_metadata(raw),mysql_free_result);if(!meta)throw fail();
        auto n=mysql_num_fields(meta.get());auto* fields=mysql_fetch_fields(meta.get());
        std::vector<std::vector<char>> buffers(n);std::vector<MYSQL_BIND> outputs(n);std::vector<unsigned long> lengths(n);
        auto nulls=std::make_unique<Flag[]>(n);auto truncated=std::make_unique<Flag[]>(n);
        for(unsigned int i=0;i<n;++i){buffers[i].resize(std::max<unsigned long>(fields[i].max_length+1,128));outputs[i].buffer_type=MYSQL_TYPE_STRING;outputs[i].buffer=buffers[i].data();outputs[i].buffer_length=static_cast<unsigned long>(buffers[i].size());outputs[i].length=&lengths[i];outputs[i].is_null=&nulls[i];outputs[i].error=&truncated[i];}
        if(mysql_stmt_bind_result(raw,outputs.data()))throw fail();
        Rows result;int rc;
        while((rc=mysql_stmt_fetch(raw))==0||rc==MYSQL_DATA_TRUNCATED){Row row;for(unsigned int i=0;i<n;++i){if(nulls[i]){row.emplace_back();continue;}if(lengths[i]>buffers[i].size()||truncated[i]){std::vector<char> full(lengths[i]+1);MYSQL_BIND b{};b.buffer_type=MYSQL_TYPE_STRING;b.buffer=full.data();b.buffer_length=static_cast<unsigned long>(full.size());b.length=&lengths[i];if(mysql_stmt_fetch_column(raw,&b,i,0))throw fail();row.emplace_back(full.data(),lengths[i]);}else row.emplace_back(buffers[i].data(),lengths[i]);}result.push_back(std::move(row));}
        if(rc!=MYSQL_NO_DATA)throw fail();return result;
    }
    long long id()const{return id_;}int changes()const{return changes_;}
};
class Transaction {
    Database& db_;bool done_=false;
public:
    explicit Transaction(Database& db):db_(db){db_.exec("START TRANSACTION");try{db_.query("SELECT value FROM settings WHERE `key`='transaction_lock' FOR UPDATE");}catch(...){db_.exec("ROLLBACK");throw;}}
    ~Transaction(){if(!done_)try{db_.exec("ROLLBACK");}catch(...){}}
    void commit(){db_.exec("COMMIT");done_=true;}
};
