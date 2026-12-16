#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include "DBHelper.h"
#include "MomoControllers.h"

int main() {
    if (DBHelper::getInstance().connect("127.0.0.1", "root", "123456", "momo_shop")) {
        std::cout << "MySQL 資料庫連線成功！" << std::endl;
    }
 else {
     std::cout << "連線失敗，真實原因：" << mysql_error(DBHelper::getInstance().getConnection()) << std::endl;
    }
    system("pause");
    return 0;
}