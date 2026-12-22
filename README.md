# momo 購物系統（momo-shopping-system）

東海大學「物件導向分析與設計」期末專題，使用 **C++** 搭配 **wxWidgets（GUI 前端）** 與 **MySQL（原生 C API 後端）** 開發的桌面版電商購物系統。

---

## 一、功能特色

- **會員驗證與權限隔離（多型設計）**
  - 支援新會員註冊（彈窗收集 Email 與收件地址，註冊成功贈送 **100 momo 幣**）與帳號密碼登入（密碼欄位啟用 `wxTE_PASSWORD` 遮罩）。
  - 區分 `Member`（一般會員）與 `Admin`（系統管理員）兩種角色；管理員登入後會自動停用購買、購物車、折價券、折抵與結帳控制項，並顯示後台管理控制項與全站訂單。
- **商品瀏覽、搜尋篩選與購物車防超賣**
  - 即時讀取 MySQL `products` 表上架商品（`isActive = 1`），顯示品號、分類、品名、價格與庫存，並支援分類下拉選單、關鍵字搜尋與重置。
  - 支援同品項數量累加合併、移除單項商品，並於加入購物車與結帳時雙重檢查庫存（含購物車內既有數量）。
- **優惠折抵即時試算與結帳交易**
  - 透過事件動態綁定（`Bind`），切換折價券或輸入 momo 幣數量即刻試算實付金額。
  - 內建折價券最低消費門檻檢查，以及 momo 幣最高折抵折後金額 **30%** 與不超過會員餘額之雙重限制。
  - 結帳支援「信用卡」（訂單狀態 `Paid`）與「貨到付款」（狀態 `Pending`），送出後同步更新商品庫存、會員 momo 幣、折價券狀態（`isUsed = 1`）、`orders` 與 `order_items`。
- **歷史訂單、取消回補與明細連動**
  - 點選訂單清單任意一列即於下方表格顯示該筆訂單的商品明細與小計，並支援手動重新整理。
  - 未出貨前（`Pending` / `Paid` / `Preparing`）支援取消訂單，自動回補商品庫存並退還已折抵之 momo 幣。
- **後台商品與訂單管理**
  - `ProductController::addProduct()` / `updateProductStock()`：管理員可於後台新增商品並調整庫存。
  - `OrderController::updateOrderStatus()`：支援 `Preparing` / `Shipped` / `Completed` / `Cancelled` 狀態推進；設為 `Completed` 自動發放 1% momo 幣回饋，設為 `Cancelled` 自動回補庫存與退還點數。
  - **後續擴充項目**：編輯商品價格與上下架切換、真實第三方金流串接、折價券效期檢核與 SQL Transaction 原子性回滾。

---

## 二、系統架構與專案檔案說明

採用 **「子類別繼承」** 將自動產生的 UI 介面與後端商業邏輯徹底分離：修改版面時只需編輯 `.fbp` 並重新產生 `MomoUI.h` / `MomoUI.cpp`，不會覆蓋 `MomoAppFrames` 內的串接程式碼；另於 `MomoMainFrame` 動態掛載搜尋列、管理員商品／訂單管理面板與會員取消訂單按鈕。

| 檔案 / 資料夾 | 說明 |
| :--- | :--- |
| `main.cpp` | wxWidgets 程式進入點（`MyApp`），負責連線 MySQL 並管理登入視窗與主視窗切換 |
| `main_console_backup.cpp` | 舊版主控台測試程式備份（已從 Visual Studio 專案建置中排除） |
| `MomoUI.fbp` | wxFormBuilder（4.2.1）原始介面設計檔 |
| `MomoUI.h` / `MomoUI.cpp` | 由 wxFormBuilder 自動產生之基底視窗類別（`LoginFrameBase`、`MainShopFrameBase`），**請勿手動編輯** |
| `MomoAppFrames.h` / `MomoAppFrames.cpp` | 繼承 UI 基底類別之實作（`MomoLoginFrame`、`MomoMainFrame`）、UTF-8 轉碼工具、動態控制項與各控制器串接邏輯 |
| `MomoControllers.h` | 四大控制類別：`AuthController`、`ProductController`、`CartController`、`OrderController` |
| `Models.h` | 資料模型類別：`User`、`Member`、`Admin`、`Product`、`CartItem`、`ShoppingCart`、`Order` |
| `DBHelper.h` | 單例模式資料庫連線工具，使用 MySQL 原生 C API（`mysql.h`），預設連線 `127.0.0.1:3306 / momo_shop`（`utf8mb4`） |
| `momo_shop.sql` | 資料庫結構（`users`、`products`、`coupons`、`orders`、`order_items`）與初始測試資料 |
| `Dockerfile` | 以 MySQL 8.0 為基底的 Docker 容器設定，自動匯入 `momo_shop.sql` |
| `物導期末.sln` / `.vcxproj` / `.vcxproj.filters` | Visual Studio 2022（x64）解決方案與專案設定檔 |

> **備註**：本專題採用 MySQL 原生 C API（`mysql.h` + `libmysql.dll`），並**未使用**課程補充教材中的 `Connector/C++ 26.10.0` 套件，拉取或提交時請勿將 `mysql-connector-c++-26.10.0-winx64.zip` 或 `mySQL_test.cpp` 加入專案。

---

## 三、環境需求

- **作業系統**：Windows 10 / 11（64-bit）
- **開發工具**：Visual Studio 2022（需安裝「使用 C++ 的桌面開發」）
- **GUI 函式庫**：**wxWidgets 3.3.4**（預設路徑：`C:\wxWidgets-3.3.4`）
- **介面設計工具**（僅修改 UI 版面時需要）：wxFormBuilder 4.2.1
- **資料庫環境**（以下二選一即可）：
  - Docker Desktop（搭配本專案 `Dockerfile`）
  - 本機安裝之 MySQL Server（例如 MySQL 5.7，服務名稱 `MySQL57`）

---

## 四、資料庫啟動步驟（二選一）

> **重要**：兩種方式預設都會佔用本機連接埠 **`3306`**，請**擇一啟動**以免衝突。程式預設連線參數位於 `DBHelper.h`：`host = "127.0.0.1"`、`port = 3306`、`user = "root"`、`pass = "123456"`、`dbName = "momo_shop"`。

### 方式 A：使用 Docker 啟動 `momo-db`（推薦）

1. 開啟 **Docker Desktop**，確認左下角狀態為運行中（Engine running）。
2. 在專案根目錄（與 `Dockerfile`、`momo_shop.sql` 同層）開啟終端機，建立映像檔：
   docker build -t momo-db-image .
3. 啟動並命名容器為 `momo-db`：
   docker run -d --name momo-db -p 3306:3306 momo-db-image
4. 驗證容器已正常執行（之後重新開機只要執行 `docker start momo-db` 或在 Docker Desktop 按啟動鍵即可）：
   docker ps
5. 如需進入容器內操作 MySQL：
   docker exec -it momo-db mysql -u root -p123456 momo_shop

> **關閉 Docker 小提醒**：關閉 Docker Desktop 時請點視窗左下角三個點選擇 **Quit Docker Desktop**，避免直接按右上角 `X` 導致背景程序卡住。

### 方式 B：使用本機 MySQL Server（MySQL 5.7）

1. 確認 Windows 服務中的 **`MySQL57`** 已啟動（並確認 `root` 密碼與 `DBHelper.h` 一致）。
2. 開啟 **MySQL 5.7 Command Line Client** 或 MySQL Workbench，登入後匯入 `momo_shop.sql` 建立 `momo_shop` 資料庫與初始資料：
   SOURCE 你的專案完整路徑/momo_shop.sql;
3. 若資料庫尚無管理員測試帳號，或需要手動補建管理員，可執行下方 SQL（`AuthController::login()` 以明文比對 `passwordHash`，建立後即可用帳號 `admin`、密碼 `admin123` 登入管理員模式）：
   USE momo_shop;
   INSERT INTO users (username, passwordHash, role, email, shippingAddress, momoCoins, adminCode)
   VALUES ('admin', 'admin123', 'Admin', 'admin@momo.com', 'HQ', 0, 'ADM001');

---

## 五、拉取專案與 wxWidgets 串接設定（Visual Studio 2022）

### 1. 取得專案原始碼

git clone [https://github.com/sally142857/momo-shopping-system.git](https://github.com/sally142857/momo-shopping-system.git)

開啟 `物導期末.sln`，確認上方工具列平台選在 **`x64`**。

### 2. 確認 wxWidgets 與編譯屬性

專案檔 `物導期末.vcxproj` 已預設好以下設定；若你的電腦將 wxWidgets 放在其他位置，請對方案總管的 **物導期末 → 右鍵 → 屬性（平台：`x64`、組態：`所有組態`）** 核對或修改：

| 屬性路徑 | 設定值 |
| :--- | :--- |
| **C/C++ → 一般 → 其他 Include 目錄** | `C:\wxWidgets-3.3.4\include\msvc`<br>`C:\wxWidgets-3.3.4\include`<br>（保留原本 MySQL 的 Include 路徑，以 `;` 分隔） |
| **連接器 → 一般 → 其他程式庫目錄** | `C:\wxWidgets-3.3.4\lib\vc_x64_lib`<br>（保留原本 MySQL 的 lib 路徑，以 `;` 分隔） |
| **連接器 → 系統 → 子系統** | `視窗 (/SUBSYSTEM:WINDOWS)` |
| **C/C++ → 命令列 → 其他選項** | `/utf-8` |

> **補充**：只要有加入 `C:\wxWidgets-3.3.4\include\msvc`，wxWidgets 會自動連結對應的 `.lib` 檔案，不需在「其他相依性」手動列出 wxWidgets 函式庫名稱。

### 3. 放置執行期動態函式庫（必做）

倉庫內未提交本機編譯檔與 DLL，首次執行前請確認已將 **`libmysql.dll`** 複製到對應的執行檔輸出資料夾（若切換為 `Release` 打包也需另放一份）：

- Debug 模式：`x64\Debug\libmysql.dll`
- Release 模式：`x64\Release\libmysql.dll`

### 4. 編譯並執行

1. 確認資料庫（`momo-db` 或 `MySQL57`）已啟動。
2. 於 Visual Studio 2022 執行 **建置 → 重建方案**。
3. 按 **`Ctrl + F5`** 啟動程式，順利彈出「**momo 購物網 - 登入與註冊**」視窗即代表環境串接成功。

---

## 六、團隊協作與 UI 修改規範

### 前端介面修改流程

1. 只需調整視窗版面者，安裝 **wxFormBuilder 4.2.1** 開啟 **`MomoUI.fbp`** 即可直接編輯，按 **`F5`** 可免編譯預覽排版。
2. 修改完成後按 **`Ctrl + S`** 存檔，再按 **`F8`**（Generate Code）重新產生 **`MomoUI.h`** 與 **`MomoUI.cpp`**。
3. **請勿手動編輯** `MomoUI.h` / `MomoUI.cpp`，且請勿任意更改或刪除既有元件變數名稱（如 `m_btnLogin`、`m_listProducts` 等）與事件函式名稱，避免與 `MomoAppFrames.cpp` 斷線。

### Git 上傳規範

- 推送前建議流程：**先暫存並認可（Commit）本機變更 → 提取（Pull）同步最新進度 → 確認編譯正常 → 推送（Push）**。
- 請只提交原始碼（`.h` / `.cpp`）、`MomoUI.fbp`、SQL 與專案檔（`.sln` / `.vcxproj` / `.vcxproj.filters`）；**切勿上傳** `x64/`、`.vs/`、`*.vcxproj.user`、編譯產物或第三方壓縮包。

---

## 七、常見問題排錯

- **編譯跳出 `C2001 常數中包含新行字元`**：
  - 確認專案屬性 **C/C++ → 命令列 → 其他選項** 包含 `/utf-8`（套用於「所有組態」與 `x64`）。
  - 將含有中文的 `.cpp` / `.h` 檔透過 VS2022 **檔案 → 另存新檔 → 以編碼方式儲存**，改存為 **Unicode (UTF-8 有簽章) - 字碼頁 65001** 後執行「重建方案」。
- **找不到標頭檔（`C1083`）或連結錯誤（`LNK2019`）**：
  - 確認上方平台選在 **`x64`**（非 `x86`），並檢查 `C:\wxWidgets-3.3.4\include\msvc`、`include` 與 `lib\vc_x64_lib` 路徑是否正確存在。
  - 若出現無法解析外部符號 `main`，確認子系統已設為 **`視窗 (/SUBSYSTEM:WINDOWS)`**，且專案中僅有新版 `main.cpp` 參與編譯（`main_console_backup.cpp` 需維持排除狀態）。
- **啟動跳出「無法連線到 MySQL 資料庫」**：
  - 檢查 Docker 容器 `momo-db` 或本機 `MySQL57` 服務是否正在執行，並確認 `root` 密碼與 `DBHelper.h` 一致（預設 `123456`）。
- **啟動時提示找不到 `libmysql.dll`**：
  - 將 MySQL 安裝目錄下的 `libmysql.dll` 複製至 `x64\Debug\`（或 `x64\Release\`）與執行檔放在同一層。
- **後端 `applyDiscountPreview` 點數上限備註**：
  - 前端 `MomoAppFrames.cpp` 已於呼叫前先以 `std::min` 限制點數不超過會員餘額，以確保單筆 **30%** 折抵上限正確生效。

---

## 八、團隊分工表

| 負責項目 | 負責組員（姓名 / GitHub 帳號） |
| :--- | :--- |
| **後端與資料庫架構** | 賴聖樺（`sally142857`）<br>MySQL 資料庫與 `momo_shop.sql`、`Dockerfile`、`DBHelper`、`Models`、`MomoControllers`、`MomoAppFrames` 前後端串接與專案整合 |
| **前端 GUI 介面設計** | 歐子嫣（`kuronoho0911`）<br>wxFormBuilder（`MomoUI.fbp`）視窗排版設計、元件命名與事件綁定 |
| **系統測試與文件撰寫** | 賴聖樺、歐子嫣（`sally142857`、`kuronoho0911`）<br>功能測試案例執行、實機驗證截圖與期末報告書撰寫 |
