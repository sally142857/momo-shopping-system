# 🛒 momo 購物平台模擬系統 (momo Shopping System)

本專案為物件導向程式設計（OOP）期末專題，使用 **C++** 搭配 **wxWidgets** 圖形化介面與 **MySQL** 關聯式資料庫，模擬電商平台從會員登入、商品瀏覽、購物車結算到折價券套用的完整購物流程。

---

## ✨ 系統核心功能

* **會員管理模組**：支援新會員註冊、帳號密碼驗證登入、個人資料與 momo 幣餘額查詢。
* **商品瀏覽與庫存系統**：串接資料庫即時讀取商品清單、價格與剩餘庫存數量。
* **購物車與結帳邏輯**：支援多項商品加入購物車、數量增減、套用折價券折扣計算，並於結帳時自動建立訂單明細與扣除對應庫存。
* **訂單紀錄查詢**：可檢視歷史訂單編號、購買品項、實付金額與訂單狀態。

---

## 🛠️ 開發環境與技術架構

* **開發語言與 IDE**：C++17 / Visual Studio 2022 (`x64` 架構)
* **圖形化使用者介面 (GUI)**：wxWidgets / wxFormBuilder
* **資料庫系統**：MySQL 5.7（支援本機服務與 Docker 容器雙環境執行）
* **版本控制**：Git / GitHub

### 📁 專案檔案結構說明

```text
momo-shopping-system/
├── 物導期末.sln             # Visual Studio 2022 解決方案檔
├── 物導期末.vcxproj         # C++ 專案設定檔
├── main.cpp                # 程式進入點與主視窗啟動邏輯
├── Models.h                # 資料模型類別定義 (User, Product, Coupon, Order)
├── DBHelper.h              # MySQL 資料庫連線與 SQL 查詢封裝類別
├── MomoControllers.h       # 核心商業邏輯控制器 (登入驗證、購物車結算)
├── momo_shop.sql           # 資料庫建表語法與初始測試資料腳本
└── Dockerfile              # MySQL 8.0 容器化環境建置檔
```

---

## 🚀 環境建置與執行步驟

本專案提供 **Docker 容器** 與 **本機 MySQL** 兩種資料庫啟動方式，擇一執行即可：

### 步驟一：啟動 MySQL 資料庫

#### 方式 A：使用 Docker 一鍵啟動（推薦）
確保電腦已開啟 Docker Desktop 且本機 `3306` 埠號未被佔用，於專案根目錄開啟終端機執行：

```bash
# 1. 建立包含 momo_shop 初始資料表的 MySQL 映像檔
docker build -t momo-mysql .

# 2. 啟動資料庫容器 (預設 root 密碼為 123456)
docker run -d --name momo-db -p 3306:3306 momo-mysql
```

#### 方式 B：使用本機 MySQL 5.7 服務
1. 確認 Windows 服務中的 `MySQL57` 已啟動（預設連接埠 `3306`）。
2. 開啟 MySQL Command Line Client 或 Workbench，執行專案內的 `momo_shop.sql` 腳本，建立 `momo_shop` 資料庫與預設資料表。
3. 確認 `DBHelper.h` 與 `main.cpp` 內的資料庫連線帳密與本機設定一致（預設為 `root` / `123456`）。

---

### 步驟二：編譯與執行 C++ 主程式

1. 使用 **Visual Studio 2022** 開啟 `物導期末.sln`。
2. 將上方工具列的建置組態切換為 **`Debug`** 與 **`x64`**。
3. 確認編譯輸出資料夾（`x64\Debug\`）內已放入對應版本的 `libmysql.dll`（及相關執行期動態連結庫）。
4. 按下 **`Ctrl + F5`** 進行編譯並啟動系統。

---

## 👥 團隊分工表

| 負責項目 | 負責組員 (姓名 / GitHub 帳號) | 主要工作內容 |
| :--- | :--- | :--- |
| **後端與資料庫架構** | `賴聖樺` (`sally142857`) | 設計 `momo_shop` 資料表關聯、撰寫 `DBHelper` 與商業邏輯控制器、建置 Docker 環境 |
| **前端 GUI 介面設計** | `歐子嫣` (`kuronoho0911`) | 使用 wxFormBuilder 繪製登入、商城主頁、購物車與結帳視窗並串接事件 |
| **系統測試與文件撰寫** | `賴聖樺、歐子嫣` (`sally142857,kuronoho0911`) | 撰寫 `README.md`、整理測試案例、製作期末專題報告書與簡報 |
