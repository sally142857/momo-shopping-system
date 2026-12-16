# 指定 MySQL 8.0 並相容舊版密碼驗證，確保 VS2022 的 MySQL 5.7 函式庫能順利連線
FROM mysql:8.0

# 設定環境變數 (密碼設為 123456，直接對齊 main.cpp 不用改程式碼)
ENV MYSQL_ROOT_PASSWORD=123456
ENV LANG=C.utf8

# 開放 MySQL 預設連接埠
EXPOSE 3306

# 自動匯入 momo_shop 資料庫與初始測試資料
COPY ./momo_shop.sql /docker-entrypoint-initdb.d/momo_shop.sql

# 啟用 mysql_native_password 避免 C++ 端出現認證外掛錯誤
CMD ["--default-authentication-plugin=mysql_native_password"]