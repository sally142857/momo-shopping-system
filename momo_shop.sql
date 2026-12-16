CREATE DATABASE IF NOT EXISTS momo_shop CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE momo_shop;
SET NAMES utf8mb4;

CREATE TABLE users (
    userId INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    passwordHash VARCHAR(255) NOT NULL,
    role VARCHAR(20) NOT NULL,
    email VARCHAR(100),
    shippingAddress VARCHAR(255),
    momoCoins INT DEFAULT 0,
    adminCode VARCHAR(50)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE products (
    productId INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    category VARCHAR(50) NOT NULL,
    price DOUBLE NOT NULL,
    stock INT NOT NULL,
    isActive TINYINT(1) DEFAULT 1
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE coupons (
    couponCode VARCHAR(30) PRIMARY KEY,
    title VARCHAR(100) NOT NULL,
    discountValue DOUBLE NOT NULL,
    minSpend DOUBLE NOT NULL,
    expiryDate VARCHAR(20) NOT NULL,
    isUsed TINYINT(1) DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE orders (
    orderId VARCHAR(30) PRIMARY KEY,
    memberId INT NOT NULL,
    orderDate VARCHAR(30) NOT NULL,
    originalAmount DOUBLE NOT NULL,
    discountAmount DOUBLE NOT NULL,
    usedMomoCoins INT NOT NULL,
    finalAmount DOUBLE NOT NULL,
    status VARCHAR(20) NOT NULL,
    FOREIGN KEY (memberId) REFERENCES users(userId)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE order_items (
    orderItemId INT AUTO_INCREMENT PRIMARY KEY,
    orderId VARCHAR(30) NOT NULL,
    productId INT NOT NULL,
    productName VARCHAR(100) NOT NULL,
    unitPrice DOUBLE NOT NULL,
    quantity INT NOT NULL,
    FOREIGN KEY (orderId) REFERENCES orders(orderId) ON DELETE CASCADE,
    FOREIGN KEY (productId) REFERENCES products(productId)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO users (username, passwordHash, role, email, shippingAddress, momoCoins, adminCode) VALUES
('admin', '1234', 'Admin', 'admin@momo.com', NULL, 0, 'ADMIN001'),
('sally', '1234', 'Member', 'sally@example.com', '台中市西屯區台灣大道四段1727號', 200, NULL);

INSERT INTO products (name, category, price, stock, isActive) VALUES
('羅技無線靜音滑鼠', '3C家電', 800, 10, 1),
('青軸機械式電競鍵盤', '3C家電', 1500, 5, 1),
('保濕玻尿酸精華液', '美妝保養', 650, 20, 1);

INSERT INTO coupons (couponCode, title, discountValue, minSpend, expiryDate, isUsed) VALUES
('MOMO100', '全館滿千折百券', 100, 1000, '2026-12-31', 0);