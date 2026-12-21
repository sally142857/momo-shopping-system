#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/spinctrl.h>
#include <wx/choice.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "MomoUI.h"    // 組員用 wxFormBuilder 產生的檔案（不要手動改它）
#include "Models.h"    // User / Member / Admin / Product / CartItem / ShoppingCart / Order

// ==========================================
// UTF-8 (MySQL utf8mb4) <-> wxString (Windows UI) 轉碼工具
// ==========================================
inline wxString ToWx(const std::string& utf8Str) {
    return wxString::FromUTF8(utf8Str.c_str());
}

inline std::string ToUtf8(const wxString& wxStr) {
    const auto buf = wxStr.ToUTF8();
    return (buf.data() && buf.length() > 0)
        ? std::string(buf.data(), buf.length())
        : std::string();
}

// 對應資料庫 coupons 表的下拉選單資料結構
struct UiCoupon {
    std::string code;
    double discountValue = 0.0;
    double minSpend = 0.0;
};

// ==========================================
// 登入 / 註冊視窗子類別（繼承 MomoUI.h 的 LoginFrameBase）
// ==========================================
class MomoLoginFrame : public LoginFrameBase {
public:
    using LoginSuccessCallback = std::function<void(std::unique_ptr<User>, wxWindow*)>;

    MomoLoginFrame(wxWindow* parent, LoginSuccessCallback onLoginSuccess);

protected:
    void OnLoginClick(wxCommandEvent& event) override;
    void OnRegisterClick(wxCommandEvent& event) override;

private:
    LoginSuccessCallback m_onLoginSuccess;
};

// ==========================================
// 商城主視窗子類別（繼承 MomoUI.h 的 MainShopFrameBase）
// ==========================================
class MomoMainFrame : public MainShopFrameBase {
public:
    using LogoutCallback = std::function<void(wxWindow*)>;

    MomoMainFrame(wxWindow* parent,
        std::unique_ptr<User> user,
        LogoutCallback onLogout);

protected:
    void OnLogoutClick(wxCommandEvent& event) override;
    void OnAddCartClick(wxCommandEvent& event) override;
    void OnRemoveItemClick(wxCommandEvent& event) override;
    void OnCheckoutClick(wxCommandEvent& event) override;
    void OnOrderSelected(wxListEvent& event) override;
    void OnRefreshOrdersClick(wxCommandEvent& event) override;

private:
    // 這兩個元件未在 wxFormBuilder 綁定，改用 Bind() 動態掛上
    void OnCouponChanged(wxCommandEvent& event);
    void OnUseCoinChanged(wxCommandEvent& event);

    void InitTables();
    void RefreshUserHeader();
    void LoadProducts();
    void LoadCoupons();
    void LoadOrders();
    void RefreshCartUI();
    void RecalculateFinalPrice();

    std::unique_ptr<User> m_currentUser;
    ShoppingCart m_cart;
    LogoutCallback m_onLogout;

    std::vector<Product> m_products;
    std::vector<UiCoupon> m_coupons;
    std::vector<Order> m_orders;
};