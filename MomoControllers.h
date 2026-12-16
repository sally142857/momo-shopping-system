#pragma once
// MomoControllers.h
#pragma once
#include "Models.h"
#include "DBHelper.h"
#include <ctime>
#include <sstream>
#include <iomanip>

// 1. 登入與註冊控制類別
class AuthController {
public:
    User* login(const std::string& username, const std::string& password) {
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "SELECT userId, username, passwordHash, role, email, shippingAddress, momoCoins, adminCode "
            "FROM users WHERE username = '" + db.escape(username) + "'";
        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return nullptr;

        MYSQL_ROW row = mysql_fetch_row(res);
        User* loggedUser = nullptr;
        if (row) {
            int id = std::stoi(row[0]);
            std::string uname = row[1];
            std::string pwd = row[2];
            std::string role = row[3];

            if (pwd == password) {
                if (role == "Admin") {
                    loggedUser = new Admin(id, uname, pwd, row[7] ? row[7] : "");
                }
                else {
                    std::string mail = row[4] ? row[4] : "";
                    std::string addr = row[5] ? row[5] : "";
                    int coins = row[6] ? std::stoi(row[6]) : 0;
                    loggedUser = new Member(id, uname, pwd, mail, addr, coins);
                }
            }
        }
        mysql_free_result(res);
        return loggedUser;
    }

    bool registerMember(const std::string& username, const std::string& password,
        const std::string& email, const std::string& address) {
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "INSERT INTO users (username, passwordHash, role, email, shippingAddress, momoCoins) VALUES ('" +
            db.escape(username) + "', '" + db.escape(password) + "', 'Member', '" +
            db.escape(email) + "', '" + db.escape(address) + "', 100)"; // 新註冊送100 momo幣
        return db.executeUpdate(sql);
    }
};

// 2. 商品與庫存控制類別
class ProductController {
public:
    std::vector<Product> searchProducts(const std::string& keyword = "", const std::string& category = "全部") {
        std::vector<Product> list;
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "SELECT productId, name, category, price, stock, isActive FROM products WHERE isActive = 1";
        if (!keyword.empty()) {
            sql += " AND name LIKE '%" + db.escape(keyword) + "%'";
        }
        if (category != "全部" && !category.empty()) {
            sql += " AND category = '" + db.escape(category) + "'";
        }

        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return list;

        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            list.emplace_back(std::stoi(row[0]), row[1], row[2], std::stod(row[3]), std::stoi(row[4]), std::stoi(row[5]) == 1);
        }
        mysql_free_result(res);
        return list;
    }

    Product getProductById(int productId) {
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "SELECT productId, name, category, price, stock, isActive FROM products WHERE productId = " + std::to_string(productId);
        MYSQL_RES* res = db.executeQuery(sql);
        Product p;
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) p = Product(std::stoi(row[0]), row[1], row[2], std::stod(row[3]), std::stoi(row[4]), std::stoi(row[5]) == 1);
            mysql_free_result(res);
        }
        return p;
    }

    bool addProduct(const std::string& name, const std::string& category, double price, int stock) {
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "INSERT INTO products (name, category, price, stock, isActive) VALUES ('" +
            db.escape(name) + "', '" + db.escape(category) + "', " +
            std::to_string(price) + ", " + std::to_string(stock) + ", 1)";
        return db.executeUpdate(sql);
    }

    bool updateProductStock(int productId, int delta) {
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "UPDATE products SET stock = stock + (" + std::to_string(delta) + ") WHERE productId = " + std::to_string(productId);
        return db.executeUpdate(sql);
    }
};

// 3. 購物車控制類別
class CartController {
public:
    bool addToCart(ShoppingCart* cart, int productId, int quantity) {
        ProductController prodCtrl;
        Product p = prodCtrl.getProductById(productId);
        // 檢查購物車既有數量 + 新加入數量是否超過庫存
        int existingQty = 0;
        for (const auto& item : cart->getItems()) {
            if (item.getProductId() == productId) existingQty = item.getQuantity();
        }
        if (!p.checkStock(existingQty + quantity)) {
            return false; // 庫存不足
        }
        cart->addItem(p, quantity);
        return true;
    }
};

// 4. 訂單與優惠折抵控制類別
class OrderController {
private:
    std::string getCurrentDateTime() {
        std::time_t now = std::time(nullptr);
        std::tm localTm;
        localtime_s(&localTm, &now);
        std::ostringstream oss;
        oss << std::put_time(&localTm, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

public:
    // 試算優惠折抵 (回傳折抵明細：couponDiscount, actualUsedCoins, finalAmount)
    double applyDiscountPreview(double subtotal, const std::string& couponCode, Member* member, int useCoins,
        double& outCouponDisc, int& outActualCoins, std::string& outMsg) {
        outCouponDisc = 0.0;
        outActualCoins = 0;
        outMsg = "優惠試算完成";

        // 1. 驗證折價券
        if (!couponCode.empty()) {
            DBHelper& db = DBHelper::getInstance();
            std::string sql = "SELECT discountValue, minSpend, isUsed FROM coupons WHERE couponCode = '" + db.escape(couponCode) + "'";
            MYSQL_RES* res = db.executeQuery(sql);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                if (!row) {
                    outMsg = "折價券代碼不存在！";
                }
                else if (std::stoi(row[2]) == 1) {
                    outMsg = "此折價券已使用過！";
                }
                else if (subtotal < std::stod(row[1])) {
                    outMsg = "未達折價券最低消費門檻！";
                }
                else {
                    outCouponDisc = std::stod(row[0]);
                }
                mysql_free_result(res);
            }
        }

        // 2. 驗證 momo 幣 (最高折抵折價後金額的 30%)
        double afterCoupon = subtotal - outCouponDisc;
        if (afterCoupon < 0) afterCoupon = 0;
        int maxCoinsAllowed = static_cast<int>(afterCoupon * 0.30);

        if (useCoins > 0 && member) {
            if (useCoins > member->getMomoCoins()) {
                outActualCoins = member->getMomoCoins();
                outMsg = "輸入點數超過餘額，已自動調整為最大可用點數";
            }
            else if (useCoins > maxCoinsAllowed) {
                outActualCoins = maxCoinsAllowed;
                outMsg = "超過單筆 30% 折抵上限，已自動調整為 " + std::to_string(maxCoinsAllowed) + " 點";
            }
            else {
                outActualCoins = useCoins;
            }
        }

        double finalAmount = afterCoupon - outActualCoins;
        return finalAmount < 0 ? 0.0 : finalAmount;
    }

    // 確認結帳並寫入資料庫
    Order* checkout(Member* member, ShoppingCart* cart, const std::string& couponCode, int useCoins,
        const std::string& paymentMethod, std::string& outErrorMsg) {
        if (!member || cart->getItems().empty()) {
            outErrorMsg = "購物車為空，無法結帳！";
            return nullptr;
        }

        ProductController prodCtrl;
        // 1. 再次檢查所有商品庫存 (防超賣)
        for (const auto& item : cart->getItems()) {
            Product p = prodCtrl.getProductById(item.getProductId());
            if (!p.checkStock(item.getQuantity())) {
                outErrorMsg = "商品【" + item.getProductName() + "】庫存不足，請調整數量！";
                return nullptr;
            }
        }

        // 2. 計算最終金額
        double subtotal = cart->getTotalPrice();
        double couponDisc = 0.0;
        int actualCoins = 0;
        std::string discountMsg;
        double finalAmount = applyDiscountPreview(subtotal, couponCode, member, useCoins, couponDisc, actualCoins, discountMsg);

        DBHelper& db = DBHelper::getInstance();
        // 3. 預扣商品庫存
        for (const auto& item : cart->getItems()) {
            prodCtrl.updateProductStock(item.getProductId(), -item.getQuantity());
        }

        // 4. 扣除 momo 幣與標記折價券已使用
        if (actualCoins > 0) {
            member->deductCoins(actualCoins);
            db.executeUpdate("UPDATE users SET momoCoins = " + std::to_string(member->getMomoCoins()) +
                " WHERE userId = " + std::to_string(member->getUserId()));
        }
        if (couponDisc > 0 && !couponCode.empty()) {
            db.executeUpdate("UPDATE coupons SET isUsed = 1 WHERE couponCode = '" + db.escape(couponCode) + "'");
        }

        // 5. 建立訂單主表與明細
        std::string orderId = "ORD" + std::to_string(std::time(nullptr));
        std::string nowStr = getCurrentDateTime();
        std::string initialStatus = (paymentMethod == "貨到付款") ? "Pending" : "Paid";

        std::string insertOrderSql = "INSERT INTO orders (orderId, memberId, orderDate, originalAmount, discountAmount, usedMomoCoins, finalAmount, status) VALUES ('" +
            orderId + "', " + std::to_string(member->getUserId()) + ", '" + nowStr + "', " +
            std::to_string(subtotal) + ", " + std::to_string(couponDisc) + ", " +
            std::to_string(actualCoins) + ", " + std::to_string(finalAmount) + ", '" + initialStatus + "')";
        db.executeUpdate(insertOrderSql);

        for (const auto& item : cart->getItems()) {
            std::string insertItemSql = "INSERT INTO order_items (orderId, productId, productName, unitPrice, quantity) VALUES ('" +
                orderId + "', " + std::to_string(item.getProductId()) + ", '" + db.escape(item.getProductName()) + "', " +
                std::to_string(item.getUnitPrice()) + ", " + std::to_string(item.getQuantity()) + ")";
            db.executeUpdate(insertItemSql);
        }

        cart->clearCart();
        return new Order(orderId, member->getUserId(), nowStr, subtotal, couponDisc, actualCoins, finalAmount, initialStatus);
    }

    // 查詢訂單 (memberId == -1 代表管理員查全部)
    std::vector<Order> getOrders(int memberId = -1) {
        std::vector<Order> list;
        DBHelper& db = DBHelper::getInstance();
        std::string sql = "SELECT orderId, memberId, orderDate, originalAmount, discountAmount, usedMomoCoins, finalAmount, status FROM orders";
        if (memberId != -1) {
            sql += " WHERE memberId = " + std::to_string(memberId);
        }
        sql += " ORDER BY orderDate DESC";

        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return list;
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            list.emplace_back(row[0], std::stoi(row[1]), row[2], std::stod(row[3]),
                std::stod(row[4]), std::stoi(row[5]), std::stod(row[6]), row[7]);
        }
        mysql_free_result(res);
        return list;
    }

    // 更新訂單狀態 (已完成發放1%回饋；已取消自動回補庫存與退點數)
    bool updateOrderStatus(const std::string& orderId, const std::string& newStatus) {
        DBHelper& db = DBHelper::getInstance();
        // 先查詢原本訂單資訊
        std::string qSql = "SELECT memberId, usedMomoCoins, finalAmount, status FROM orders WHERE orderId = '" + db.escape(orderId) + "'";
        MYSQL_RES* res = db.executeQuery(qSql);
        if (!res) return false;
        MYSQL_ROW row = mysql_fetch_row(res);
        if (!row) { mysql_free_result(res); return false; }

        int memberId = std::stoi(row[0]);
        int usedCoins = std::stoi(row[1]);
        double finalAmt = std::stod(row[2]);
        std::string oldStatus = row[3];
        mysql_free_result(res);

        if (oldStatus == newStatus) return true;

        // 更新狀態
        db.executeUpdate("UPDATE orders SET status = '" + db.escape(newStatus) + "' WHERE orderId = '" + db.escape(orderId) + "'");

        // 商業邏輯1：訂單完成 -> 發放 1% momo 幣回饋
        if (newStatus == "Completed" && oldStatus != "Completed") {
            int rewardCoins = static_cast<int>(finalAmt * 0.01);
            if (rewardCoins > 0) {
                db.executeUpdate("UPDATE users SET momoCoins = momoCoins + " + std::to_string(rewardCoins) +
                    " WHERE userId = " + std::to_string(memberId));
            }
        }

        // 商業邏輯2：訂單取消 -> 回補商品庫存 & 退還 momo 幣
        if (newStatus == "Cancelled" && oldStatus != "Cancelled") {
            if (usedCoins > 0) {
                db.executeUpdate("UPDATE users SET momoCoins = momoCoins + " + std::to_string(usedCoins) +
                    " WHERE userId = " + std::to_string(memberId));
            }
            MYSQL_RES* itemRes = db.executeQuery("SELECT productId, quantity FROM order_items WHERE orderId = '" + db.escape(orderId) + "'");
            if (itemRes) {
                ProductController prodCtrl;
                MYSQL_ROW iRow;
                while ((iRow = mysql_fetch_row(itemRes))) {
                    prodCtrl.updateProductStock(std::stoi(iRow[0]), std::stoi(iRow[1]));
                }
                mysql_free_result(itemRes);
            }
        }
        return true;
    }
};