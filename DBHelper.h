#pragma once
// DBHelper.h
#pragma once
#include <mysql.h>
#include <string>

class DBHelper {
private:
    MYSQL* conn;
    DBHelper() { conn = mysql_init(nullptr); }

public:
    static DBHelper& getInstance() {
        static DBHelper instance;
        return instance;
    }

    bool connect(const std::string& host = "127.0.0.1",
        const std::string& user = "root",
        const std::string& pass = "123456",
        const std::string& dbName = "momo_shop",
        unsigned int port = 3306) {
        if (!conn) conn = mysql_init(nullptr);
        mysql_options(conn, MYSQL_SET_CHARSET_NAME, "utf8mb4");
        if (!mysql_real_connect(conn, host.c_str(), user.c_str(), pass.c_str(), dbName.c_str(), port, nullptr, 0)) {
            return false;
        }
        mysql_set_character_set(conn, "utf8mb4");
        return true;
    }

    MYSQL* getConnection() { return conn; }

    bool executeUpdate(const std::string& sql) {
        return mysql_query(conn, sql.c_str()) == 0;
    }

    MYSQL_RES* executeQuery(const std::string& sql) {
        if (mysql_query(conn, sql.c_str()) != 0) return nullptr;
        return mysql_store_result(conn);
    }

    std::string escape(const std::string& str) {
        char* buf = new char[str.length() * 2 + 1];
        mysql_real_escape_string(conn, buf, str.c_str(), static_cast<unsigned long>(str.length()));
        std::string res(buf);
        delete[] buf;
        return res;
    }

    ~DBHelper() {
        if (conn) mysql_close(conn);
    }
};