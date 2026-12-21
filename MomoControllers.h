#pragma once

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <mysql.h>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "DBHelper.h"
#include "Models.h"

// ========================
// 1. 會員驗證控制器
// ========================
class AuthController {
public:
    User* login(const std::string& username, const std::string& password) {
        DBHelper& db = DBHelper::getInstance();
        std::string escUser = db.escape(username);

        std::string sql =
            "SELECT userId, username, passwordHash, role, email, shippingAddress, momoCoins, adminCode "
            "FROM users WHERE username = '" + escUser + "' LIMIT 1;";

        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return nullptr;

        MYSQL_ROW row = mysql_fetch_row(res);
        if (!row) {
            mysql_free_result(res);
            return nullptr;
        }

        int id = (row[0] && row[0][0]) ? std::stoi(row[0]) : 0;
        std::string uname = row[1] ? row[1] : "";
        std::string pwdHash = row[2] ? row[2] : "";
        std::string role = row[3] ? row[3] : "Member";
        std::string email = row[4] ? row[4] : "";
        std::string address = row[5] ? row[5] : "";
        int coins = (row[6] && row[6][0]) ? std::stoi(row[6]) : 0;
        std::string adminCode = row[7] ? row[7] : "";
        mysql_free_result(res);

        // 專題展示版採明文字串比對；正式環境可導入 SHA-256 雜湊驗證
        if (pwdHash != password) return nullptr;

        if (role == "Admin") {
            return new Admin(id, uname, pwdHash, adminCode);
        }
        return new Member(id, uname, pwdHash, email, address, coins);
    }

    bool registerMember(const std::string& username,
        const std::string& password,
        const std::string& email,
        const std::string& address) {
        if (username.empty() || password.empty()) return false;

        DBHelper& db = DBHelper::getInstance();
        std::string sql =
            "INSERT INTO users (username, passwordHash, role, email, shippingAddress, momoCoins) VALUES ('" +
            db.escape(username) + "', '" +
            db.escape(password) + "', 'Member', '" +
            db.escape(email) + "', '" +
            db.escape(address) + "', 100);";

        return db.executeUpdate(sql);
    }
};

// ========================
// 2. 商品管理控制器
// ========================
class ProductController {
public:
    std::vector<Product> searchProducts(const std::string& keyword, const std::string& category) {
        std::vector<Product> list;
        DBHelper& db = DBHelper::getInstance();

        std::string sql =
            "SELECT productId, name, category, price, stock, isActive "
            "FROM products WHERE isActive = 1";

        if (!category.empty() && category != "全部分類") {
            sql += " AND category = '" + db.escape(category) + "'";
        }
        if (!keyword.empty()) {
            std::string kw = db.escape(keyword);
            sql += " AND (name LIKE '%" + kw + "%' OR category LIKE '%" + kw + "%')";
        }
        sql += " ORDER BY productId ASC;";

        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return list;

        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            int id = (row[0] && row[0][0]) ? std::stoi(row[0]) : 0;
            std::string name = row[1] ? row[1] : "";
            std::string cat = row[2] ? row[2] : "";
            double price = (row[3] && row[3][0]) ? std::stod(row[3]) : 0.0;
            int stock = (row[4] && row[4][0]) ? std::stoi(row[4]) : 0;
            bool active = (row[5] && row[5][0]) ? (std::stoi(row[5]) != 0) : false;
            list.push_back(Product(id, name, cat, price, stock, active));
        }
        mysql_free_result(res);
        return list;
    }

    Product getProductById(int productId) {
        DBHelper& db = DBHelper::getInstance();
        std::string sql =
            "SELECT productId, name, category, price, stock, isActive "
            "FROM products WHERE productId = " + std::to_string(productId) + " LIMIT 1;";

        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return Product(0, "", "", 0.0, 0, false);

        MYSQL_ROW row = mysql_fetch_row(res);
        if (!row) {
            mysql_free_result(res);
            return Product(0, "", "", 0.0, 0, false);
        }

        int id = (row[0] && row[0][0]) ? std::stoi(row[0]) : 0;
        std::string name = row[1] ? row[1] : "";
        std::string cat = row[2] ? row[2] : "";
        double price = (row[3] && row[3][0]) ? std::stod(row[3]) : 0.0;
        int stock = (row[4] && row[4][0]) ? std::stoi(row[4]) : 0;
        bool active = (row[5] && row[5][0]) ? (std::stoi(row[5]) != 0) : false;
        mysql_free_result(res);

        return Product(id, name, cat, price, stock, active);
    }

    bool addProduct(const std::string& name,
        const std::string& category,
        double price,
        int stock) {
        if (name.empty() || category.empty() || price <= 0.0 || stock < 0) return false;

        DBHelper& db = DBHelper::getInstance();
        std::ostringstream ossPrice;
        ossPrice << std::fixed << std::setprecision(2) << price;

        std::string sql =
            "INSERT INTO products (name, category, price, stock, isActive) VALUES ('" +
            db.escape(name) + "', '" +
            db.escape(category) + "', " +
            ossPrice.str() + ", " +
            std::to_string(stock) + ", 1);";

        return db.executeUpdate(sql);
    }

    bool updateProductStock(int productId, int delta) {
        DBHelper& db = DBHelper::getInstance();
        if (!db.getConnection()) return false;

        std::string sql =
            "UPDATE products SET stock = stock + (" + std::to_string(delta) + ") "
            "WHERE productId = " + std::to_string(productId) + " "
            "AND stock + (" + std::to_string(delta) + ") >= 0;";

        if (!db.executeUpdate(sql)) return false;
        return mysql_affected_rows(db.getConnection()) > 0;
    }
};

// ========================
// 3. 購物車控制器
// ========================
class CartController {
public:
    bool addToCart(ShoppingCart* cart, int productId, int quantity) {
        if (!cart || quantity <= 0) return false;

        ProductController pc;
        Product p = pc.getProductById(productId);
        if (p.getProductId() == 0 || !p.getIsActive()) return false;

        int existingQty = 0;
        for (const auto& item : cart->getItems()) {
            if (item.getProductId() == productId) {
                existingQty += item.getQuantity();
            }
        }

        if (!p.checkStock(existingQty + quantity)) return false;

        cart->addItem(p, quantity);
        return true;
    }
};

// ========================
// 4. 訂單與優惠控制器
// ========================
class OrderController {
private:
    std::string getCurrentDateTime() {
        std::time_t now = std::time(nullptr);
        std::tm lt{};
        localtime_s(&lt, &now);

        char buf[32] = {};
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &lt);
        return std::string(buf);
    }

    static std::string formatMoney(double v) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << v;
        return oss.str();
    }

public:
    double applyDiscountPreview(double subtotal,
        const std::string& couponCode,
        Member* member,
        int useCoins,
        double& outCouponDisc,
        int& outActualCoins,
        std::string& outMsg) {
        outCouponDisc = 0.0;
        outActualCoins = 0;
        outMsg.clear();

        if (subtotal < 0.0) subtotal = 0.0;

        DBHelper& db = DBHelper::getInstance();

        // 1) 折價券檢核（存在、未使用、達最低消費門檻）
        if (!couponCode.empty()) {
            std::string sql =
                "SELECT discountValue, minSpend, isUsed FROM coupons "
                "WHERE couponCode = '" + db.escape(couponCode) + "' LIMIT 1;";
            MYSQL_RES* res = db.executeQuery(sql);
            if (res) {
                MYSQL_ROW row = mysql_fetch_row(res);
                if (!row) {
                    outMsg = "折價券不存在";
                }
                else {
                    double discVal = (row[0] && row[0][0]) ? std::stod(row[0]) : 0.0;
                    double minSpend = (row[1] && row[1][0]) ? std::stod(row[1]) : 0.0;
                    int isUsed = (row[2] && row[2][0]) ? std::stoi(row[2]) : 1;

                    if (isUsed != 0) {
                        outMsg = "折價券已使用";
                    }
                    else if (subtotal < minSpend) {
                        outMsg = "未達折價券門檻";
                    }
                    else {
                        outCouponDisc = (std::min)(discVal, subtotal);
                    }
                }
                mysql_free_result(res);
            }
            else {
                outMsg = "折價券查詢失敗";
            }
        }

        // 2) momo 幣折抵檢核（不得超過餘額，亦不得超過折後金額 30%）
        int memberCoins = member ? member->getMomoCoins() : 0;
        if (useCoins < 0) useCoins = 0;

        double afterCoupon = (std::max)(0.0, subtotal - outCouponDisc);
        int maxByPercent = static_cast<int>(std::floor(afterCoupon * 0.30));
        outActualCoins = (std::min)(useCoins, (std::min)(memberCoins, maxByPercent));

        if (useCoins > 0 && outActualCoins < useCoins) {
            if (!outMsg.empty()) outMsg += "；";
            if (memberCoins < maxByPercent && useCoins > memberCoins) {
                outMsg += "已達帳戶餘額上限";
            }
            else {
                outMsg += "已達折後金額 30% 上限";
            }
        }

        return (std::max)(0.0, afterCoupon - outActualCoins);
    }

    Order* checkout(Member* member,
        ShoppingCart* cart,
        const std::string& couponCode,
        int useCoins,
        const std::string& paymentMethod,
        std::string& outErrorMsg) {
        outErrorMsg.clear();

        if (!member || !cart || cart->getItems().empty()) {
            outErrorMsg = "購物車為空或會員狀態異常！";
            return nullptr;
        }

        DBHelper& db = DBHelper::getInstance();
        if (!db.getConnection()) {
            outErrorMsg = "資料庫連線異常！";
            return nullptr;
        }

        ProductController pc;
        const auto& items = cart->getItems();

        // 1) 二次檢查每項商品庫存（防超賣）
        for (const auto& item : items) {
            Product p = pc.getProductById(item.getProductId());
            if (p.getProductId() == 0 || !p.getIsActive() || !p.checkStock(item.getQuantity())) {
                outErrorMsg = "商品【" + item.getProductName() + "】庫存不足，請調整數量！";
                return nullptr;
            }
        }

        // 2) 計算最終優惠與實付金額
        double subtotal = cart->getTotalPrice();
        double couponDisc = 0.0;
        int actualCoins = 0;
        std::string previewMsg;
        double finalAmount = applyDiscountPreview(subtotal, couponCode, member, useCoins,
            couponDisc, actualCoins, previewMsg);

        // 3) 依序預扣庫存（任一失敗自動回補先前已扣項目）
        std::vector<std::pair<int, int>> deducted;
        auto rollbackStock = [&]() {
            for (const auto& d : deducted) {
                pc.updateProductStock(d.first, d.second);
            }
            };

        for (const auto& item : items) {
            if (!pc.updateProductStock(item.getProductId(), -item.getQuantity())) {
                rollbackStock();
                outErrorMsg = "商品【" + item.getProductName() + "】庫存不足，請調整數量！";
                return nullptr;
            }
            deducted.emplace_back(item.getProductId(), item.getQuantity());
        }

        // 4) 扣除會員 momo 幣（寫入 DB）
        bool coinsDeductedInDb = false;
        if (actualCoins > 0) {
            std::string coinSql =
                "UPDATE users SET momoCoins = momoCoins - " + std::to_string(actualCoins) + " "
                "WHERE userId = " + std::to_string(member->getUserId()) + " "
                "AND momoCoins >= " + std::to_string(actualCoins) + ";";
            if (!db.executeUpdate(coinSql) || mysql_affected_rows(db.getConnection()) == 0) {
                rollbackStock();
                outErrorMsg = "扣除 momo 幣失敗（餘額不足或已變動）！";
                return nullptr;
            }
            coinsDeductedInDb = true;
        }

        auto rollbackCoins = [&]() {
            if (coinsDeductedInDb && actualCoins > 0) {
                db.executeUpdate("UPDATE users SET momoCoins = momoCoins + " +
                    std::to_string(actualCoins) +
                    " WHERE userId = " + std::to_string(member->getUserId()) + ";");
                coinsDeductedInDb = false;
            }
            };

        // 5) 標記折價券已使用
        bool couponMarked = false;
        if (couponDisc > 0.0 && !couponCode.empty()) {
            std::string couponSql =
                "UPDATE coupons SET isUsed = 1 WHERE couponCode = '" +
                db.escape(couponCode) + "' AND isUsed = 0;";
            if (!db.executeUpdate(couponSql) || mysql_affected_rows(db.getConnection()) == 0) {
                rollbackCoins();
                rollbackStock();
                outErrorMsg = "折價券狀態更新失敗（可能已被使用）！";
                return nullptr;
            }
            couponMarked = true;
        }

        auto rollbackCoupon = [&]() {
            if (couponMarked && !couponCode.empty()) {
                db.executeUpdate("UPDATE coupons SET isUsed = 0 WHERE couponCode = '" +
                    db.escape(couponCode) + "';");
                couponMarked = false;
            }
            };

        // 6) 建立訂單主檔
        std::string orderId = "ORD" + std::to_string(static_cast<long long>(std::time(nullptr)));
        std::string orderDate = getCurrentDateTime();
        std::string status = (paymentMethod == "信用卡") ? "Paid" : "Pending";

        std::string orderSql =
            "INSERT INTO orders (orderId, memberId, orderDate, originalAmount, discountAmount, "
            "usedMomoCoins, finalAmount, status) VALUES ('" +
            db.escape(orderId) + "', " +
            std::to_string(member->getUserId()) + ", '" +
            db.escape(orderDate) + "', " +
            formatMoney(subtotal) + ", " +
            formatMoney(couponDisc) + ", " +
            std::to_string(actualCoins) + ", " +
            formatMoney(finalAmount) + ", '" +
            db.escape(status) + "');";

        if (!db.executeUpdate(orderSql)) {
            rollbackCoupon();
            rollbackCoins();
            rollbackStock();
            outErrorMsg = "建立訂單失敗，請稍後再試（可能同秒重複下單）。";
            return nullptr;
        }

        // 7) 寫入訂單商品明細
        for (const auto& item : items) {
            std::string itemSql =
                "INSERT INTO order_items (orderId, productId, productName, unitPrice, quantity) VALUES ('" +
                db.escape(orderId) + "', " +
                std::to_string(item.getProductId()) + ", '" +
                db.escape(item.getProductName()) + "', " +
                formatMoney(item.getUnitPrice()) + ", " +
                std::to_string(item.getQuantity()) + ");";

            if (!db.executeUpdate(itemSql)) {
                db.executeUpdate("DELETE FROM order_items WHERE orderId = '" + db.escape(orderId) + "';");
                db.executeUpdate("DELETE FROM orders WHERE orderId = '" + db.escape(orderId) + "';");
                rollbackCoupon();
                rollbackCoins();
                rollbackStock();
                outErrorMsg = "寫入訂單明細失敗，已還原庫存與點數。";
                return nullptr;
            }
        }

        // 8) 同步記憶體狀態並清空購物車
        if (actualCoins > 0) member->deductCoins(actualCoins);
        cart->clearCart();

        return new Order(orderId, member->getUserId(), orderDate,
            subtotal, couponDisc, actualCoins, finalAmount, status);
    }

    std::vector<Order> getOrders(int memberId) {
        std::vector<Order> list;
        DBHelper& db = DBHelper::getInstance();

        std::string sql =
            "SELECT orderId, memberId, orderDate, originalAmount, discountAmount, "
            "usedMomoCoins, finalAmount, status FROM orders ";
        if (memberId >= 0) {
            sql += "WHERE memberId = " + std::to_string(memberId) + " ";
        }
        sql += "ORDER BY orderDate DESC, orderId DESC;";

        MYSQL_RES* res = db.executeQuery(sql);
        if (!res) return list;

        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            std::string orderId = row[0] ? row[0] : "";
            int mid = (row[1] && row[1][0]) ? std::stoi(row[1]) : 0;
            std::string orderDate = row[2] ? row[2] : "";
            double orig = (row[3] && row[3][0]) ? std::stod(row[3]) : 0.0;
            double disc = (row[4] && row[4][0]) ? std::stod(row[4]) : 0.0;
            int coins = (row[5] && row[5][0]) ? std::stoi(row[5]) : 0;
            double finalAmt = (row[6] && row[6][0]) ? std::stod(row[6]) : 0.0;
            std::string status = row[7] ? row[7] : "";
            list.push_back(Order(orderId, mid, orderDate, orig, disc, coins, finalAmt, status));
        }
        mysql_free_result(res);
        return list;
    }

    bool updateOrderStatus(const std::string& orderId, const std::string& newStatus) {
        if (newStatus != "Pending" && newStatus != "Paid" && newStatus != "Preparing" &&
            newStatus != "Shipped" && newStatus != "Completed" && newStatus != "Cancelled") {
            return false;
        }

        DBHelper& db = DBHelper::getInstance();
        if (!db.getConnection()) return false;

        std::string escId = db.escape(orderId);
        std::string qSql =
            "SELECT memberId, finalAmount, usedMomoCoins, status "
            "FROM orders WHERE orderId = '" + escId + "' LIMIT 1;";
        MYSQL_RES* res = db.executeQuery(qSql);
        if (!res) return false;

        MYSQL_ROW row = mysql_fetch_row(res);
        if (!row) {
            mysql_free_result(res);
            return false;
        }

        int memberId = (row[0] && row[0][0]) ? std::stoi(row[0]) : 0;
        double finalAmount = (row[1] && row[1][0]) ? std::stod(row[1]) : 0.0;
        int usedCoins = (row[2] && row[2][0]) ? std::stoi(row[2]) : 0;
        std::string oldStatus = row[3] ? row[3] : "";
        mysql_free_result(res);

        // 狀態轉換防呆
        if (oldStatus == newStatus) return false;
        if (oldStatus == "Completed" || oldStatus == "Cancelled") return false;
        if (oldStatus == "Shipped" && newStatus == "Cancelled") return false;

        std::string uSql =
            "UPDATE orders SET status = '" + db.escape(newStatus) + "' "
            "WHERE orderId = '" + escId + "' AND status = '" + db.escape(oldStatus) + "';";
        if (!db.executeUpdate(uSql) || mysql_affected_rows(db.getConnection()) == 0) {
            return false;
        }

        if (newStatus == "Completed") {
            int reward = static_cast<int>(std::floor(finalAmount * 0.01));
            if (reward > 0) {
                db.executeUpdate("UPDATE users SET momoCoins = momoCoins + " + std::to_string(reward) +
                    " WHERE userId = " + std::to_string(memberId) + ";");
            }
        }
        else if (newStatus == "Cancelled") {
            std::string itemSql =
                "SELECT productId, quantity FROM order_items WHERE orderId = '" + escId + "';";
            MYSQL_RES* itemRes = db.executeQuery(itemSql);
            if (itemRes) {
                ProductController pc;
                MYSQL_ROW itemRow;
                while ((itemRow = mysql_fetch_row(itemRes))) {
                    int pid = (itemRow[0] && itemRow[0][0]) ? std::stoi(itemRow[0]) : 0;
                    int qty = (itemRow[1] && itemRow[1][0]) ? std::stoi(itemRow[1]) : 0;
                    if (pid > 0 && qty > 0) pc.updateProductStock(pid, qty);
                }
                mysql_free_result(itemRes);
            }

            if (usedCoins > 0) {
                db.executeUpdate("UPDATE users SET momoCoins = momoCoins + " + std::to_string(usedCoins) +
                    " WHERE userId = " + std::to_string(memberId) + ";");
            }
        }

        return true;
    }
};