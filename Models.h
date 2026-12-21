#pragma once
// Models.h
#pragma once
#include <string>
#include <vector>

// 1. 使用者父類別
class User {
protected:
    int userId;
    std::string username;
    std::string passwordHash;
    std::string role;

public:
    User(int id, std::string uname, std::string pwd, std::string r)
        : userId(id), username(uname), passwordHash(pwd), role(r) {
    }
    virtual ~User() = default;

    bool verifyPassword(const std::string& inputPwd) const { return passwordHash == inputPwd; }
    int getUserId() const { return userId; }
    std::string getUsername() const { return username; }
    std::string getRole() const { return role; }
};

// 2. 一般會員 (繼承 User)
class Member : public User {
private:
    std::string email;
    std::string shippingAddress;
    int momoCoins;

public:
    Member(int id, std::string uname, std::string pwd, std::string mail, std::string addr, int coins)
        : User(id, uname, pwd, "Member"), email(mail), shippingAddress(addr), momoCoins(coins) {
    }

    int getMomoCoins() const { return momoCoins; }
    std::string getShippingAddress() const { return shippingAddress; }

    bool deductCoins(int amount) {
        if (amount < 0 || amount > momoCoins) return false;
        momoCoins -= amount;
        return true;
    }

    void addCoins(int amount) {
        if (amount > 0) momoCoins += amount;
    }
};

// 3. 系統管理員 (繼承 User)
class Admin : public User {
private:
    std::string adminCode;

public:
    Admin(int id, std::string uname, std::string pwd, std::string code)
        : User(id, uname, pwd, "Admin"), adminCode(code) {
    }

    bool hasPermission() const { return true; }
};

// 4. 商品類別
class Product {
private:
    int productId;
    std::string name;
    std::string category;
    double price;
    int stock;
    bool isActive;

public:
    Product(int id = 0, std::string n = "", std::string cat = "", double p = 0.0, int s = 0, bool active = true)
        : productId(id), name(n), category(cat), price(p), stock(s), isActive(active) {
    }

    bool checkStock(int qty) const { return isActive && (stock >= qty) && (qty > 0); }

    bool deductStock(int qty) {
        if (!checkStock(qty)) return false;
        stock -= qty;
        return true;
    }

    void restoreStock(int qty) { if (qty > 0) stock += qty; }

    int getProductId() const { return productId; }
    std::string getName() const { return name; }
    std::string getCategory() const { return category; }
    double getPrice() const { return price; }
    int getStock() const { return stock; }
    bool getIsActive() const { return isActive; }
};

// 5. 購物車明細
class CartItem {
private:
    int productId;
    std::string productName;
    double unitPrice;
    int quantity;

public:
    CartItem(int pid, std::string pname, double price, int qty)
        : productId(pid), productName(pname), unitPrice(price), quantity(qty) {
    }

    double getSubTotal() const { return unitPrice * quantity; }
    int getProductId() const { return productId; }
    std::string getProductName() const { return productName; }
    double getUnitPrice() const { return unitPrice; }
    int getQuantity() const { return quantity; }
    void setQuantity(int q) { quantity = q; }
};

// 6. 購物車
class ShoppingCart {
private:
    int memberId;
    std::vector<CartItem> items;

public:
    ShoppingCart(int mid = 0) : memberId(mid) {}

    void addItem(const Product& product, int qty) {
        for (auto& item : items) {
            if (item.getProductId() == product.getProductId()) {
                item.setQuantity(item.getQuantity() + qty);
                return;
            }
        }
        items.emplace_back(product.getProductId(), product.getName(), product.getPrice(), qty);
    }

    void removeItem(int productId) {
        for (auto it = items.begin(); it != items.end(); ++it) {
            if (it->getProductId() == productId) {
                items.erase(it);
                return;
            }
        }
    }

    void clearCart() { items.clear(); }

    double getTotalPrice() const {
        double total = 0.0;
        for (const auto& item : items) total += item.getSubTotal();
        return total;
    }

    const std::vector<CartItem>& getItems() const { return items; }
};

// 7. 訂單類別
class Order {
private:
    std::string orderId;
    int memberId;
    std::string orderDate;
    double originalAmount;
    double discountAmount;
    int usedMomoCoins;
    double finalAmount;
    std::string status;

public:
    Order(std::string oid, int mid, std::string date, double orig, double disc, int coins, double fin, std::string st)
        : orderId(oid), memberId(mid), orderDate(date), originalAmount(orig),
        discountAmount(disc), usedMomoCoins(coins), finalAmount(fin), status(st) {
    }

    std::string getOrderId() const { return orderId; }
    int getMemberId() const { return memberId; }
    std::string getOrderDate() const { return orderDate; }
    double getOriginalAmount() const { return originalAmount; }
    double getDiscountAmount() const { return discountAmount; }
    int getUsedMomoCoins() const { return usedMomoCoins; }
    double getFinalAmount() const { return finalAmount; }
    std::string getStatus() const { return status; }
};