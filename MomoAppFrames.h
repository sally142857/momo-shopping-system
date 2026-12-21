#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/panel.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>

#include "Models.h"
#include "MomoUI.h"

inline wxString ToWx(const std::string& s) {
    return wxString::FromUTF8(s.c_str());
}

inline wxString ToWx(const char* s) {
    return wxString::FromUTF8(s ? s : "");
}

struct UiCoupon {
    std::string code;
    double discountValue = 0.0;
    double minSpend = 0.0;
};

using LoginSuccessCallback = std::function<void(std::unique_ptr<User>)>;
using LogoutCallback = std::function<void()>;

class MomoLoginFrame : public LoginFrameBase {
public:
    MomoLoginFrame(wxWindow* parent, LoginSuccessCallback onLoginSuccess);

protected:
    void OnLoginClick(wxCommandEvent& event) override;
    void OnRegisterClick(wxCommandEvent& event) override;

private:
    LoginSuccessCallback m_onLoginSuccess;
};

class MomoMainFrame : public MainShopFrameBase {
public:
    MomoMainFrame(wxWindow* parent, std::unique_ptr<User> user, LogoutCallback onLogout);

protected:
    void OnLogoutClick(wxCommandEvent& event) override;
    void OnAddCartClick(wxCommandEvent& event) override;
    void OnRemoveItemClick(wxCommandEvent& event) override;
    void OnCheckoutClick(wxCommandEvent& event) override;
    void OnOrderSelected(wxListEvent& event) override;
    void OnRefreshOrdersClick(wxCommandEvent& event) override;

private:
    void InitTables();
    void InitDynamicControls();
    void RefreshUserHeader();
    void ReloadCategories();
    void GetCurrentSearchFilter(std::string& outKeyword, std::string& outCategory) const;
    void LoadProducts(const std::string& keyword = "", const std::string& category = "");
    void LoadCoupons();
    void LoadOrders();
    void RefreshCartUI();
    void RecalculateFinalPrice();
    void SyncMemberCoinsFromDB();

    void OnCouponChanged(wxCommandEvent& event);
    void OnUseCoinChanged(wxCommandEvent& event);
    void OnSearchClick(wxCommandEvent& event);
    void OnSearchResetClick(wxCommandEvent& event);
    void OnAddProductClick(wxCommandEvent& event);
    void OnUpdateStockClick(wxCommandEvent& event);
    void OnUpdateOrderStatusClick(wxCommandEvent& event);
    void OnCancelOrderClick(wxCommandEvent& event);

    std::unique_ptr<User> m_currentUser;
    LogoutCallback m_onLogout;

    ShoppingCart m_cart;
    std::vector<Product> m_products;
    std::vector<UiCoupon> m_coupons;
    std::vector<Order> m_orders;

    // 動態建立控制項（免改 MomoUI.fbp / MomoUI.h / MomoUI.cpp）
    wxChoice* m_choiceCategory = nullptr;
    wxTextCtrl* m_txtSearchKeyword = nullptr;
    wxButton* m_btnSearch = nullptr;
    wxButton* m_btnSearchReset = nullptr;

    wxPanel* m_panelAdminProduct = nullptr;
    wxButton* m_btnAddProduct = nullptr;
    wxSpinCtrl* m_spinStockDelta = nullptr;
    wxButton* m_btnUpdateStock = nullptr;

    wxPanel* m_panelAdminOrder = nullptr;
    wxChoice* m_choiceOrderStatus = nullptr;
    wxButton* m_btnUpdateStatus = nullptr;

    wxPanel* m_panelMemberOrder = nullptr;
    wxButton* m_btnCancelOrder = nullptr;
};