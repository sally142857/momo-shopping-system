#include "MomoAppFrames.h"

#include <algorithm>
#include <cctype>
#include <set>

#include <wx/arrstr.h>
#include <wx/choicdlg.h>
#include <wx/dialog.h>
#include <wx/listctrl.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textdlg.h>

#include "DBHelper.h"
#include "MomoControllers.h"

namespace {
    std::string FromWx(const wxString& s) {
        wxScopedCharBuffer buf = s.ToUTF8();
        return buf.data() ? std::string(buf.data(), buf.length()) : std::string();
    }

    bool ParseNonNegativeInt(const std::string& text, int& outVal) {
        if (text.empty()) {
            outVal = 0;
            return true;
        }
        for (unsigned char ch : text) {
            if (!std::isdigit(ch)) return false;
        }
        try {
            outVal = std::stoi(text);
            return outVal >= 0;
        }
        catch (...) {
            return false;
        }
    }
}

// ==================================================
// MomoLoginFrame
// ==================================================
MomoLoginFrame::MomoLoginFrame(wxWindow* parent, LoginSuccessCallback onLoginSuccess)
    : LoginFrameBase(parent), m_onLoginSuccess(std::move(onLoginSuccess)) {
    SetTitle(ToWx("momo 購物網 - 登入與註冊"));
    Centre();
}

void MomoLoginFrame::OnLoginClick(wxCommandEvent& /*event*/) {
    std::string account = FromWx(m_txtAccount->GetValue().Trim(true).Trim(false));
    std::string password = FromWx(m_txtPassword->GetValue());

    if (account.empty() || password.empty()) {
        wxMessageBox(ToWx("請輸入帳號與密碼！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    AuthController ac;
    User* rawUser = ac.login(account, password);
    if (!rawUser) {
        m_txtPassword->Clear();
        wxMessageBox(ToWx("帳號或密碼錯誤，請重新確認！"), ToWx("登入失敗"), wxOK | wxICON_ERROR, this);
        return;
    }

    std::unique_ptr<User> user(rawUser);
    auto cb = m_onLoginSuccess;
    if (cb) {
        cb(std::move(user));
    }
}

void MomoLoginFrame::OnRegisterClick(wxCommandEvent& /*event*/) {
    std::string account = FromWx(m_txtAccount->GetValue().Trim(true).Trim(false));
    std::string password = FromWx(m_txtPassword->GetValue());

    if (account.empty() || password.empty()) {
        wxMessageBox(ToWx("請輸入帳號與密碼！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    wxTextEntryDialog emailDlg(this, ToWx("請輸入 Email："), ToWx("會員註冊 (1/2)"));
    if (emailDlg.ShowModal() != wxID_OK) return;
    std::string email = FromWx(emailDlg.GetValue().Trim(true).Trim(false));
    if (email.empty()) {
        wxMessageBox(ToWx("Email 不可為空白！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    wxTextEntryDialog addrDlg(this, ToWx("請輸入收件地址："), ToWx("會員註冊 (2/2)"));
    if (addrDlg.ShowModal() != wxID_OK) return;
    std::string address = FromWx(addrDlg.GetValue().Trim(true).Trim(false));
    if (address.empty()) {
        wxMessageBox(ToWx("收件地址不可為空白！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    AuthController ac;
    if (ac.registerMember(account, password, email, address)) {
        wxMessageBox(ToWx("註冊成功！已贈送 100 momo 幣，現在可以按「登入」進入商城。"),
            ToWx("完成"), wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(ToWx("註冊失敗！此帳號可能已被註冊，或資料庫寫入錯誤。"),
            ToWx("註冊失敗"), wxOK | wxICON_ERROR, this);
    }
}

// ==================================================
// MomoMainFrame
// ==================================================
MomoMainFrame::MomoMainFrame(wxWindow* parent, std::unique_ptr<User> user, LogoutCallback onLogout)
    : MainShopFrameBase(parent),
    m_currentUser(std::move(user)),
    m_onLogout(std::move(onLogout)),
    m_cart(m_currentUser ? m_currentUser->getUserId() : 0) {
    SetTitle(ToWx("momo 購物系統"));

    const bool isAdmin = (m_currentUser && m_currentUser->getRole() == "Admin");

    InitTables();
    RefreshUserHeader();
    LoadProducts();
    LoadCoupons();
    LoadOrders();
    RefreshCartUI();
    InitDynamicControls();

    if (isAdmin) {
        m_spinQty->Disable();
        m_btnAddCart->Disable();
        m_btnRemoveItem->Disable();
        m_choiceCoupon->Disable();
        m_txtUseCoin->Disable();
        m_btnCheckout->Disable();
        m_lblFinalPrice->SetLabel(ToWx("管理員模式"));
    }

    m_choiceCoupon->Bind(wxEVT_CHOICE, &MomoMainFrame::OnCouponChanged, this);
    m_txtUseCoin->Bind(wxEVT_TEXT, &MomoMainFrame::OnUseCoinChanged, this);

    Centre();
}

void MomoMainFrame::InitTables() {
    m_listProducts->ClearAll();
    m_listProducts->InsertColumn(0, ToWx("品號"), wxLIST_FORMAT_LEFT, 60);
    m_listProducts->InsertColumn(1, ToWx("分類"), wxLIST_FORMAT_LEFT, 100);
    m_listProducts->InsertColumn(2, ToWx("品名"), wxLIST_FORMAT_LEFT, 240);
    m_listProducts->InsertColumn(3, ToWx("價格"), wxLIST_FORMAT_RIGHT, 90);
    m_listProducts->InsertColumn(4, ToWx("庫存"), wxLIST_FORMAT_RIGHT, 70);

    m_listCart->ClearAll();
    m_listCart->InsertColumn(0, ToWx("品號"), wxLIST_FORMAT_LEFT, 60);
    m_listCart->InsertColumn(1, ToWx("品名"), wxLIST_FORMAT_LEFT, 240);
    m_listCart->InsertColumn(2, ToWx("單價"), wxLIST_FORMAT_RIGHT, 90);
    m_listCart->InsertColumn(3, ToWx("數量"), wxLIST_FORMAT_RIGHT, 70);
    m_listCart->InsertColumn(4, ToWx("小計"), wxLIST_FORMAT_RIGHT, 100);

    m_listOrders->ClearAll();
    m_listOrders->InsertColumn(0, ToWx("訂單編號"), wxLIST_FORMAT_LEFT, 135);
    m_listOrders->InsertColumn(1, ToWx("下單時間"), wxLIST_FORMAT_LEFT, 155);
    m_listOrders->InsertColumn(2, ToWx("原價"), wxLIST_FORMAT_RIGHT, 75);
    m_listOrders->InsertColumn(3, ToWx("券折"), wxLIST_FORMAT_RIGHT, 70);
    m_listOrders->InsertColumn(4, ToWx("幣折"), wxLIST_FORMAT_RIGHT, 65);
    m_listOrders->InsertColumn(5, ToWx("實付"), wxLIST_FORMAT_RIGHT, 75);
    m_listOrders->InsertColumn(6, ToWx("狀態"), wxLIST_FORMAT_LEFT, 95);

    m_listOrderItems->ClearAll();
    m_listOrderItems->InsertColumn(0, ToWx("品號"), wxLIST_FORMAT_LEFT, 60);
    m_listOrderItems->InsertColumn(1, ToWx("品名"), wxLIST_FORMAT_LEFT, 240);
    m_listOrderItems->InsertColumn(2, ToWx("單價"), wxLIST_FORMAT_RIGHT, 90);
    m_listOrderItems->InsertColumn(3, ToWx("數量"), wxLIST_FORMAT_RIGHT, 70);
    m_listOrderItems->InsertColumn(4, ToWx("小計"), wxLIST_FORMAT_RIGHT, 100);
}

void MomoMainFrame::InitDynamicControls() {
    const bool isAdmin = (m_currentUser && m_currentUser->getRole() == "Admin");

    // --- A. 「商品瀏覽」分頁（m_panelBrowse）：上方搜尋列 + 下方 Admin 商品管理列 ---
    wxWindow* prodPanel = m_panelBrowse ? static_cast<wxWindow*>(m_panelBrowse)
        : (m_listProducts ? m_listProducts->GetParent() : nullptr);
    wxSizer* prodSizer = prodPanel ? prodPanel->GetSizer() : nullptr;
    if (prodPanel && prodSizer) {
        wxBoxSizer* searchSizer = new wxBoxSizer(wxHORIZONTAL);
        searchSizer->Add(new wxStaticText(prodPanel, wxID_ANY, ToWx("分類：")),
            0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
        m_choiceCategory = new wxChoice(prodPanel, wxID_ANY, wxDefaultPosition, wxSize(120, -1));
        searchSizer->Add(m_choiceCategory, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);

        searchSizer->Add(new wxStaticText(prodPanel, wxID_ANY, ToWx("關鍵字：")),
            0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
        m_txtSearchKeyword = new wxTextCtrl(prodPanel, wxID_ANY, wxEmptyString,
            wxDefaultPosition, wxSize(220, -1), wxTE_PROCESS_ENTER);
        searchSizer->Add(m_txtSearchKeyword, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

        m_btnSearch = new wxButton(prodPanel, wxID_ANY, ToWx("搜尋"));
        m_btnSearchReset = new wxButton(prodPanel, wxID_ANY, ToWx("重置"));
        searchSizer->Add(m_btnSearch, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
        searchSizer->Add(m_btnSearchReset, 0, wxALIGN_CENTER_VERTICAL);

        prodSizer->Insert(0, searchSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 8);

        m_btnSearch->Bind(wxEVT_BUTTON, &MomoMainFrame::OnSearchClick, this);
        m_btnSearchReset->Bind(wxEVT_BUTTON, &MomoMainFrame::OnSearchResetClick, this);
        m_txtSearchKeyword->Bind(wxEVT_TEXT_ENTER, &MomoMainFrame::OnSearchClick, this);
        ReloadCategories();

        m_panelAdminProduct = new wxPanel(prodPanel);
        wxBoxSizer* adminProdSizer = new wxBoxSizer(wxHORIZONTAL);
        adminProdSizer->Add(new wxStaticText(m_panelAdminProduct, wxID_ANY, ToWx("【管理員】")),
            0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
        m_btnAddProduct = new wxButton(m_panelAdminProduct, wxID_ANY, ToWx("新增商品"));
        adminProdSizer->Add(m_btnAddProduct, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 16);

        adminProdSizer->Add(new wxStaticText(m_panelAdminProduct, wxID_ANY, ToWx("庫存調整量 (+/-)：")),
            0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
        m_spinStockDelta = new wxSpinCtrl(m_panelAdminProduct, wxID_ANY, wxT("1"),
            wxDefaultPosition, wxSize(80, -1), wxSP_ARROW_KEYS, -999, 999, 1);
        adminProdSizer->Add(m_spinStockDelta, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);

        m_btnUpdateStock = new wxButton(m_panelAdminProduct, wxID_ANY, ToWx("調整庫存"));
        adminProdSizer->Add(m_btnUpdateStock, 0, wxALIGN_CENTER_VERTICAL);

        m_panelAdminProduct->SetSizer(adminProdSizer);
        m_panelAdminProduct->Show(isAdmin);
        prodSizer->Add(m_panelAdminProduct, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

        m_btnAddProduct->Bind(wxEVT_BUTTON, &MomoMainFrame::OnAddProductClick, this);
        m_btnUpdateStock->Bind(wxEVT_BUTTON, &MomoMainFrame::OnUpdateStockClick, this);

        prodPanel->Layout();
    }

    // --- B. 「歷史訂單」分頁（m_panelOrders）：Admin 狀態推進列 / Member 取消訂單列 ---
    wxWindow* orderPanel = m_panelOrders ? static_cast<wxWindow*>(m_panelOrders)
        : (m_listOrders ? m_listOrders->GetParent() : nullptr);
    wxSizer* orderSizer = orderPanel ? orderPanel->GetSizer() : nullptr;
    if (orderPanel && orderSizer) {
        m_panelAdminOrder = new wxPanel(orderPanel);
        wxBoxSizer* adminOrderSizer = new wxBoxSizer(wxHORIZONTAL);
        adminOrderSizer->Add(new wxStaticText(m_panelAdminOrder, wxID_ANY, ToWx("【管理員】變更選取訂單狀態：")),
            0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
        m_choiceOrderStatus = new wxChoice(m_panelAdminOrder, wxID_ANY, wxDefaultPosition, wxSize(140, -1));
        m_choiceOrderStatus->Append(wxT("Paid"));
        m_choiceOrderStatus->Append(wxT("Preparing"));
        m_choiceOrderStatus->Append(wxT("Shipped"));
        m_choiceOrderStatus->Append(wxT("Completed"));
        m_choiceOrderStatus->Append(wxT("Cancelled"));
        m_choiceOrderStatus->SetSelection(1);
        adminOrderSizer->Add(m_choiceOrderStatus, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

        m_btnUpdateStatus = new wxButton(m_panelAdminOrder, wxID_ANY, ToWx("更新訂單狀態"));
        adminOrderSizer->Add(m_btnUpdateStatus, 0, wxALIGN_CENTER_VERTICAL);

        m_panelAdminOrder->SetSizer(adminOrderSizer);
        m_panelAdminOrder->Show(isAdmin);
        orderSizer->Add(m_panelAdminOrder, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

        m_btnUpdateStatus->Bind(wxEVT_BUTTON, &MomoMainFrame::OnUpdateOrderStatusClick, this);

        m_panelMemberOrder = new wxPanel(orderPanel);
        wxBoxSizer* memOrderSizer = new wxBoxSizer(wxHORIZONTAL);
        m_btnCancelOrder = new wxButton(m_panelMemberOrder, wxID_ANY,
            ToWx("取消選取訂單（未出貨前可退幣與回補庫存）"));
        memOrderSizer->Add(m_btnCancelOrder, 0, wxALIGN_CENTER_VERTICAL);

        m_panelMemberOrder->SetSizer(memOrderSizer);
        m_panelMemberOrder->Show(!isAdmin);
        orderSizer->Add(m_panelMemberOrder, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

        m_btnCancelOrder->Bind(wxEVT_BUTTON, &MomoMainFrame::OnCancelOrderClick, this);

        orderPanel->Layout();
    }

    if (m_panelMain) m_panelMain->Layout();
    Layout();
}

void MomoMainFrame::RefreshUserHeader() {
    if (!m_currentUser) return;

    wxString welcome = ToWx("歡迎回來，") + ToWx(m_currentUser->getUsername()) +
        ToWx("（") + ToWx(m_currentUser->getRole()) + ToWx("）");
    m_lblUserName->SetLabel(welcome);

    if (m_currentUser->getRole() == "Admin") {
        m_lblMomoCoin->SetLabel(ToWx("權限：系統管理員"));
    }
    else if (Member* mem = dynamic_cast<Member*>(m_currentUser.get())) {
        m_lblMomoCoin->SetLabel(ToWx("momo 幣餘額：") + wxString::Format("%d", mem->getMomoCoins()));
    }
    if (m_panelMain) m_panelMain->Layout();
    Layout();
}

void MomoMainFrame::ReloadCategories() {
    if (!m_choiceCategory) return;

    wxString prev = m_choiceCategory->GetStringSelection();
    m_choiceCategory->Clear();
    m_choiceCategory->Append(ToWx("全部分類"));

    ProductController pc;
    auto allProducts = pc.searchProducts("", "");
    std::set<std::string> cats;
    for (const auto& p : allProducts) {
        if (!p.getCategory().empty()) cats.insert(p.getCategory());
    }
    for (const auto& c : cats) {
        m_choiceCategory->Append(ToWx(c));
    }

    int selIdx = prev.empty() ? 0 : m_choiceCategory->FindString(prev);
    m_choiceCategory->SetSelection(selIdx == wxNOT_FOUND ? 0 : selIdx);
}

void MomoMainFrame::GetCurrentSearchFilter(std::string& outKeyword, std::string& outCategory) const {
    outKeyword = m_txtSearchKeyword
        ? FromWx(m_txtSearchKeyword->GetValue().Trim(true).Trim(false))
        : "";
    outCategory = (m_choiceCategory && m_choiceCategory->GetSelection() > 0)
        ? FromWx(m_choiceCategory->GetStringSelection())
        : "";
}

void MomoMainFrame::LoadProducts(const std::string& keyword, const std::string& category) {
    ProductController pc;
    m_products = pc.searchProducts(keyword, category);

    m_listProducts->DeleteAllItems();
    for (size_t i = 0; i < m_products.size(); ++i) {
        const auto& p = m_products[i];
        long idx = m_listProducts->InsertItem(static_cast<long>(i), wxString::Format("%d", p.getProductId()));
        m_listProducts->SetItem(idx, 1, ToWx(p.getCategory()));
        m_listProducts->SetItem(idx, 2, ToWx(p.getName()));
        m_listProducts->SetItem(idx, 3, wxString::Format("$%.0f", p.getPrice()));
        m_listProducts->SetItem(idx, 4, wxString::Format("%d", p.getStock()));
    }
}

void MomoMainFrame::LoadCoupons() {
    m_coupons.clear();
    m_choiceCoupon->Clear();
    m_choiceCoupon->Append(ToWx("不使用折價券"));

    DBHelper& db = DBHelper::getInstance();
    MYSQL_RES* res = db.executeQuery(
        "SELECT couponCode, discountValue, minSpend FROM coupons WHERE isUsed = 0 ORDER BY minSpend ASC;");
    if (res) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            UiCoupon c;
            c.code = row[0] ? row[0] : "";
            c.discountValue = (row[1] && row[1][0]) ? std::stod(row[1]) : 0.0;
            c.minSpend = (row[2] && row[2][0]) ? std::stod(row[2]) : 0.0;
            m_coupons.push_back(c);

            wxString label = ToWx(c.code) +
                wxString::Format(ToWx("（折 $%.0f，滿 $%.0f 可用）"), c.discountValue, c.minSpend);
            m_choiceCoupon->Append(label);
        }
        mysql_free_result(res);
    }

    m_choiceCoupon->SetSelection(0);
}

void MomoMainFrame::LoadOrders() {
    if (!m_currentUser) return;

    OrderController oc;
    int targetMemberId = (m_currentUser->getRole() == "Admin") ? -1 : m_currentUser->getUserId();
    m_orders = oc.getOrders(targetMemberId);

    m_listOrders->DeleteAllItems();
    for (size_t i = 0; i < m_orders.size(); ++i) {
        const auto& o = m_orders[i];
        long idx = m_listOrders->InsertItem(static_cast<long>(i), ToWx(o.getOrderId()));
        m_listOrders->SetItem(idx, 1, ToWx(o.getOrderDate()));
        m_listOrders->SetItem(idx, 2, wxString::Format("$%.0f", o.getOriginalAmount()));
        m_listOrders->SetItem(idx, 3, wxString::Format("-$%.0f", o.getDiscountAmount()));
        m_listOrders->SetItem(idx, 4, wxString::Format("-%d", o.getUsedMomoCoins()));
        m_listOrders->SetItem(idx, 5, wxString::Format("$%.0f", o.getFinalAmount()));
        m_listOrders->SetItem(idx, 6, ToWx(o.getStatus()));
    }
}

void MomoMainFrame::RefreshCartUI() {
    m_listCart->DeleteAllItems();
    const auto& items = m_cart.getItems();
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        long idx = m_listCart->InsertItem(static_cast<long>(i), wxString::Format("%d", it.getProductId()));
        m_listCart->SetItem(idx, 1, ToWx(it.getProductName()));
        m_listCart->SetItem(idx, 2, wxString::Format("$%.0f", it.getUnitPrice()));
        m_listCart->SetItem(idx, 3, wxString::Format("%d", it.getQuantity()));
        m_listCart->SetItem(idx, 4, wxString::Format("$%.0f", it.getSubTotal()));
    }
    RecalculateFinalPrice();
}

void MomoMainFrame::RecalculateFinalPrice() {
    if (m_currentUser && m_currentUser->getRole() == "Admin") {
        m_lblFinalPrice->SetLabel(ToWx("管理員模式"));
        return;
    }

    double subtotal = m_cart.getTotalPrice();
    if (m_cart.getItems().empty()) {
        m_lblFinalPrice->SetLabel(wxT("$0"));
        return;
    }

    std::string couponCode;
    int cIdx = m_choiceCoupon->GetSelection();
    if (cIdx > 0 && static_cast<size_t>(cIdx - 1) < m_coupons.size()) {
        couponCode = m_coupons[cIdx - 1].code;
    }

    std::string coinText = FromWx(m_txtUseCoin->GetValue().Trim(true).Trim(false));
    int inputCoins = 0;
    bool coinFormatOk = ParseNonNegativeInt(coinText, inputCoins);
    if (!coinFormatOk) inputCoins = 0;

    Member* mem = dynamic_cast<Member*>(m_currentUser.get());
    double couponDisc = 0.0;
    int actualCoins = 0;
    std::string msg;

    OrderController oc;
    double finalAmt = oc.applyDiscountPreview(subtotal, couponCode, mem, inputCoins,
        couponDisc, actualCoins, msg);

    wxString label = wxString::Format(ToWx("$%.0f（原 $%.0f / 券 -$%.0f / 幣 -%d）"),
        finalAmt, subtotal, couponDisc, actualCoins);
    if (!coinFormatOk) {
        label += ToWx("（點數請輸入非負整數）");
    }
    else if (!msg.empty()) {
        label += ToWx("（") + ToWx(msg) + ToWx("）");
    }
    m_lblFinalPrice->SetLabel(label);
    if (m_panelCart) m_panelCart->Layout();
}

void MomoMainFrame::SyncMemberCoinsFromDB() {
    Member* mem = dynamic_cast<Member*>(m_currentUser.get());
    if (!mem) return;

    std::string sql =
        "SELECT momoCoins FROM users WHERE userId = " + std::to_string(mem->getUserId()) + " LIMIT 1;";
    MYSQL_RES* res = DBHelper::getInstance().executeQuery(sql);
    if (!res) return;

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row && row[0] && row[0][0]) {
        int dbCoins = std::stoi(row[0]);
        int diff = dbCoins - mem->getMomoCoins();
        if (diff > 0) mem->addCoins(diff);
        else if (diff < 0) mem->deductCoins(-diff);
    }
    mysql_free_result(res);
}

// ==================================================
// 事件處理函式（既有）
// ==================================================
void MomoMainFrame::OnLogoutClick(wxCommandEvent& /*event*/) {
    auto cb = m_onLogout;
    if (cb) cb();
}

void MomoMainFrame::OnAddCartClick(wxCommandEvent& /*event*/) {
    if (!m_currentUser || m_currentUser->getRole() != "Member") return;

    long sel = m_listProducts->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (sel == -1 || sel >= static_cast<long>(m_products.size())) {
        wxMessageBox(ToWx("請先選擇一項商品！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    int qty = m_spinQty->GetValue();
    if (qty <= 0) {
        wxMessageBox(ToWx("購買數量必須大於 0！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    CartController cc;
    if (cc.addToCart(&m_cart, m_products[sel].getProductId(), qty)) {
        RefreshCartUI();
        wxMessageBox(ToWx("已加入購物車！"), ToWx("完成"), wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(ToWx("庫存不足（含購物車內既有數量）！"), ToWx("庫存不足"), wxOK | wxICON_WARNING, this);
    }
}

void MomoMainFrame::OnRemoveItemClick(wxCommandEvent& /*event*/) {
    if (!m_currentUser || m_currentUser->getRole() != "Member") return;

    long sel = m_listCart->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    const auto& items = m_cart.getItems();
    if (sel == -1 || sel >= static_cast<long>(items.size())) {
        wxMessageBox(ToWx("請先選取要移除的購物車商品！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    m_cart.removeItem(items[sel].getProductId());
    RefreshCartUI();
}

void MomoMainFrame::OnCheckoutClick(wxCommandEvent& /*event*/) {
    Member* mem = dynamic_cast<Member*>(m_currentUser.get());
    if (!mem) return;

    if (m_cart.getItems().empty()) {
        wxMessageBox(ToWx("購物車目前是空的！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    std::string coinText = FromWx(m_txtUseCoin->GetValue().Trim(true).Trim(false));
    int inputCoins = 0;
    if (!ParseNonNegativeInt(coinText, inputCoins)) {
        wxMessageBox(ToWx("折抵 momo 幣請輸入非負整數！"), ToWx("格式錯誤"), wxOK | wxICON_WARNING, this);
        return;
    }

    std::string couponCode;
    int cIdx = m_choiceCoupon->GetSelection();
    if (cIdx > 0 && static_cast<size_t>(cIdx - 1) < m_coupons.size()) {
        couponCode = m_coupons[cIdx - 1].code;
    }

    double subtotal = m_cart.getTotalPrice();
    double couponDisc = 0.0;
    int actualCoins = 0;
    std::string msg;
    OrderController oc;
    double finalAmt = oc.applyDiscountPreview(subtotal, couponCode, mem, inputCoins,
        couponDisc, actualCoins, msg);

    if (!couponCode.empty() && couponDisc == 0.0) {
        wxString ask = ToWx("所選折價券無法套用（") + ToWx(msg) + ToWx("）。\n是否放棄使用折價券並繼續結帳？");
        if (wxMessageBox(ask, ToWx("折價券提醒"), wxYES_NO | wxICON_QUESTION, this) != wxYES) {
            return;
        }
        couponCode.clear();
        finalAmt = oc.applyDiscountPreview(subtotal, couponCode, mem, inputCoins,
            couponDisc, actualCoins, msg);
    }

    wxArrayString methods;
    methods.Add(ToWx("信用卡"));
    methods.Add(ToWx("貨到付款"));
    wxSingleChoiceDialog payDlg(this, ToWx("請選擇付款方式："), ToWx("確認結帳"), methods);
    if (payDlg.ShowModal() != wxID_OK) return;
    std::string payMethod = FromWx(payDlg.GetStringSelection());

    wxString confirmMsg =
        wxString::Format(ToWx("商品小計：$%.0f\n折價券折抵：-$%.0f\nmomo 幣折抵：-%d 點\n付款方式："),
            subtotal, couponDisc, actualCoins) +
        ToWx(payMethod) +
        wxString::Format(ToWx("\n\n實付金額：$%.0f\n\n確定送出訂單嗎？"), finalAmt);
    if (wxMessageBox(confirmMsg, ToWx("結帳確認"), wxYES_NO | wxICON_QUESTION, this) != wxYES) {
        return;
    }

    std::string errMsg;
    std::unique_ptr<Order> created(oc.checkout(mem, &m_cart, couponCode, actualCoins, payMethod, errMsg));
    if (!created) {
        wxMessageBox(ToWx(errMsg), ToWx("結帳失敗"), wxOK | wxICON_ERROR, this);
        std::string kw, cat;
        GetCurrentSearchFilter(kw, cat);
        LoadProducts(kw, cat);
        return;
    }

    wxString okMsg =
        ToWx("結帳成功！\n訂單編號：") + ToWx(created->getOrderId()) +
        wxString::Format(ToWx("\n實付金額：$%.0f\n狀態："), created->getFinalAmount()) +
        ToWx(created->getStatus());
    wxMessageBox(okMsg, ToWx("完成"), wxOK | wxICON_INFORMATION, this);

    m_txtUseCoin->SetValue(wxT("0"));
    std::string kw, cat;
    GetCurrentSearchFilter(kw, cat);
    RefreshUserHeader();
    LoadProducts(kw, cat);
    LoadCoupons();
    LoadOrders();
    m_listOrderItems->DeleteAllItems();
    RefreshCartUI();
}

void MomoMainFrame::OnOrderSelected(wxListEvent& event) {
    long idx = event.GetIndex();
    if (idx < 0 || idx >= static_cast<long>(m_orders.size())) return;

    const std::string& orderId = m_orders[idx].getOrderId();
    const std::string& st = m_orders[idx].getStatus();

    // 管理員點選訂單時，自動將下拉選單切到建議的下一階段
    if (m_currentUser && m_currentUser->getRole() == "Admin" && m_choiceOrderStatus) {
        if (st == "Pending") m_choiceOrderStatus->SetStringSelection(wxT("Paid"));
        else if (st == "Paid") m_choiceOrderStatus->SetStringSelection(wxT("Preparing"));
        else if (st == "Preparing") m_choiceOrderStatus->SetStringSelection(wxT("Shipped"));
        else if (st == "Shipped") m_choiceOrderStatus->SetStringSelection(wxT("Completed"));
    }

    m_listOrderItems->DeleteAllItems();

    DBHelper& db = DBHelper::getInstance();
    std::string sql =
        "SELECT productId, productName, unitPrice, quantity FROM order_items "
        "WHERE orderId = '" + db.escape(orderId) + "' ORDER BY orderItemId ASC;";

    MYSQL_RES* res = db.executeQuery(sql);
    if (!res) return;

    MYSQL_ROW row;
    long rowIdx = 0;
    while ((row = mysql_fetch_row(res))) {
        int pid = (row[0] && row[0][0]) ? std::stoi(row[0]) : 0;
        std::string pname = row[1] ? row[1] : "";
        double price = (row[2] && row[2][0]) ? std::stod(row[2]) : 0.0;
        int qty = (row[3] && row[3][0]) ? std::stoi(row[3]) : 0;

        long item = m_listOrderItems->InsertItem(rowIdx++, wxString::Format("%d", pid));
        m_listOrderItems->SetItem(item, 1, ToWx(pname));
        m_listOrderItems->SetItem(item, 2, wxString::Format("$%.0f", price));
        m_listOrderItems->SetItem(item, 3, wxString::Format("%d", qty));
        m_listOrderItems->SetItem(item, 4, wxString::Format("$%.0f", price * qty));
    }
    mysql_free_result(res);
}

void MomoMainFrame::OnRefreshOrdersClick(wxCommandEvent& /*event*/) {
    LoadOrders();
    m_listOrderItems->DeleteAllItems();
}

// ==================================================
// 事件處理函式（新增：搜尋 / 後台管理 / 取消訂單）
// ==================================================
void MomoMainFrame::OnCouponChanged(wxCommandEvent& /*event*/) {
    RecalculateFinalPrice();
}

void MomoMainFrame::OnUseCoinChanged(wxCommandEvent& /*event*/) {
    RecalculateFinalPrice();
}

void MomoMainFrame::OnSearchClick(wxCommandEvent& /*event*/) {
    std::string kw, cat;
    GetCurrentSearchFilter(kw, cat);
    LoadProducts(kw, cat);

    if (m_products.empty()) {
        wxMessageBox(ToWx("查無符合條件的商品，請更換關鍵字或分類！"),
            ToWx("搜尋結果"), wxOK | wxICON_INFORMATION, this);
    }
}

void MomoMainFrame::OnSearchResetClick(wxCommandEvent& /*event*/) {
    if (m_choiceCategory) m_choiceCategory->SetSelection(0);
    if (m_txtSearchKeyword) m_txtSearchKeyword->Clear();
    LoadProducts("", "");
}

void MomoMainFrame::OnAddProductClick(wxCommandEvent& /*event*/) {
    if (!m_currentUser || m_currentUser->getRole() != "Admin") return;

    wxDialog dlg(this, wxID_ANY, ToWx("新增商品"), wxDefaultPosition, wxDefaultSize);
    wxBoxSizer* root = new wxBoxSizer(wxVERTICAL);
    wxFlexGridSizer* grid = new wxFlexGridSizer(4, 2, 10, 10);
    grid->AddGrowableCol(1, 1);

    grid->Add(new wxStaticText(&dlg, wxID_ANY, ToWx("商品名稱：")), 0, wxALIGN_CENTER_VERTICAL);
    wxTextCtrl* txtName = new wxTextCtrl(&dlg, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(220, -1));
    grid->Add(txtName, 1, wxEXPAND);

    grid->Add(new wxStaticText(&dlg, wxID_ANY, ToWx("商品分類：")), 0, wxALIGN_CENTER_VERTICAL);
    wxTextCtrl* txtCat = new wxTextCtrl(&dlg, wxID_ANY, ToWx("3C家電"), wxDefaultPosition, wxSize(220, -1));
    grid->Add(txtCat, 1, wxEXPAND);

    grid->Add(new wxStaticText(&dlg, wxID_ANY, ToWx("單價 (NT$)：")), 0, wxALIGN_CENTER_VERTICAL);
    wxTextCtrl* txtPrice = new wxTextCtrl(&dlg, wxID_ANY, wxT("100"), wxDefaultPosition, wxSize(220, -1));
    grid->Add(txtPrice, 1, wxEXPAND);

    grid->Add(new wxStaticText(&dlg, wxID_ANY, ToWx("初始庫存：")), 0, wxALIGN_CENTER_VERTICAL);
    wxSpinCtrl* spinStock = new wxSpinCtrl(&dlg, wxID_ANY, wxT("10"),
        wxDefaultPosition, wxSize(220, -1), wxSP_ARROW_KEYS, 0, 99999, 10);
    grid->Add(spinStock, 1, wxEXPAND);

    root->Add(grid, 1, wxEXPAND | wxALL, 15);
    root->Add(dlg.CreateButtonSizer(wxOK | wxCANCEL), 0, wxALIGN_RIGHT | wxLEFT | wxRIGHT | wxBOTTOM, 15);
    dlg.SetSizerAndFit(root);
    dlg.CenterOnParent();

    if (dlg.ShowModal() != wxID_OK) return;

    std::string name = FromWx(txtName->GetValue().Trim(true).Trim(false));
    std::string category = FromWx(txtCat->GetValue().Trim(true).Trim(false));
    if (name.empty() || category.empty()) {
        wxMessageBox(ToWx("商品名稱與分類不可空白！"), ToWx("輸入錯誤"), wxOK | wxICON_WARNING, this);
        return;
    }

    double price = 0.0;
    if (!txtPrice->GetValue().ToDouble(&price) || !(price > 0.0)) {
        wxMessageBox(ToWx("商品單價必須為大於 0 的數字！"), ToWx("輸入錯誤"), wxOK | wxICON_WARNING, this);
        return;
    }

    int stock = spinStock->GetValue();
    if (stock < 0) {
        wxMessageBox(ToWx("初始庫存不可小於 0！"), ToWx("輸入錯誤"), wxOK | wxICON_WARNING, this);
        return;
    }

    ProductController pc;
    if (pc.addProduct(name, category, price, stock)) {
        ReloadCategories();
        if (m_txtSearchKeyword) m_txtSearchKeyword->Clear();
        if (m_choiceCategory) m_choiceCategory->SetSelection(0);
        LoadProducts("", "");
        wxMessageBox(ToWx("商品新增成功！"), ToWx("完成"), wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(ToWx("商品新增失敗，請檢查資料庫連線！"), ToWx("錯誤"), wxOK | wxICON_ERROR, this);
    }
}

void MomoMainFrame::OnUpdateStockClick(wxCommandEvent& /*event*/) {
    if (!m_currentUser || m_currentUser->getRole() != "Admin") return;

    long sel = m_listProducts->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (sel == -1 || sel >= static_cast<long>(m_products.size())) {
        wxMessageBox(ToWx("請先選取一項商品！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    const Product& p = m_products[sel];
    int delta = m_spinStockDelta->GetValue();
    if (delta == 0) {
        wxMessageBox(ToWx("庫存調整量不可為 0（正數補貨、負數扣減）！"),
            ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }
    if (p.getStock() + delta < 0) {
        wxMessageBox(ToWx("庫存數量不可小於 0！\n目前庫存：") + wxString::Format("%d", p.getStock()),
            ToWx("庫存不足"), wxOK | wxICON_WARNING, this);
        return;
    }

    ProductController pc;
    if (pc.updateProductStock(p.getProductId(), delta)) {
        wxString prodName = ToWx(p.getName());
        int newStock = p.getStock() + delta;

        std::string kw, cat;
        GetCurrentSearchFilter(kw, cat);
        LoadProducts(kw, cat);

        wxMessageBox(ToWx("庫存更新成功！\n商品：") + prodName +
            ToWx("\n新庫存：") + wxString::Format("%d", newStock),
            ToWx("完成"), wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(ToWx("庫存更新失敗！可能資料庫庫存已變動或小於 0。"),
            ToWx("錯誤"), wxOK | wxICON_ERROR, this);
    }
}

void MomoMainFrame::OnUpdateOrderStatusClick(wxCommandEvent& /*event*/) {
    if (!m_currentUser || m_currentUser->getRole() != "Admin") return;

    long sel = m_listOrders->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (sel == -1 || sel >= static_cast<long>(m_orders.size())) {
        wxMessageBox(ToWx("請先選取一筆訂單！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    const Order& o = m_orders[sel];
    std::string orderId = o.getOrderId();
    std::string curStatus = o.getStatus();
    std::string newStatus = FromWx(m_choiceOrderStatus->GetStringSelection());

    if (curStatus == "Completed" || curStatus == "Cancelled") {
        wxMessageBox(ToWx("已完成（Completed）或已取消（Cancelled）的訂單不可再變更狀態！"),
            ToWx("無法變更"), wxOK | wxICON_WARNING, this);
        return;
    }
    if (curStatus == newStatus) {
        wxMessageBox(ToWx("該訂單目前已經是 ") + ToWx(newStatus) + ToWx(" 狀態！"),
            ToWx("提示"), wxOK | wxICON_INFORMATION, this);
        return;
    }
    if (curStatus == "Shipped" && newStatus == "Cancelled") {
        wxMessageBox(ToWx("訂單已出貨（Shipped），無法直接取消！"),
            ToWx("無法取消"), wxOK | wxICON_WARNING, this);
        return;
    }

    wxString msg = ToWx("確定將訂單 ") + ToWx(orderId) +
        ToWx(" 狀態由 ") + ToWx(curStatus) +
        ToWx(" 改為 ") + ToWx(newStatus) + ToWx("？");
    if (newStatus == "Completed") {
        msg += ToWx("\n（將自動發放實付金額 1% 之 momo 幣回饋）");
    }
    else if (newStatus == "Cancelled") {
        msg += ToWx("\n（將自動回補商品庫存並退還已折抵 momo 幣）");
    }

    if (wxMessageBox(msg, ToWx("確認變更"), wxYES_NO | wxICON_QUESTION, this) != wxYES) return;

    OrderController oc;
    if (oc.updateOrderStatus(orderId, newStatus)) {
        std::string kw, cat;
        GetCurrentSearchFilter(kw, cat);
        LoadOrders();
        m_listOrderItems->DeleteAllItems();
        LoadProducts(kw, cat);
        wxMessageBox(ToWx("訂單狀態更新成功！"), ToWx("完成"), wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(ToWx("訂單狀態更新失敗！"), ToWx("錯誤"), wxOK | wxICON_ERROR, this);
    }
}

void MomoMainFrame::OnCancelOrderClick(wxCommandEvent& /*event*/) {
    if (!m_currentUser || m_currentUser->getRole() != "Member") return;

    long sel = m_listOrders->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (sel == -1 || sel >= static_cast<long>(m_orders.size())) {
        wxMessageBox(ToWx("請先選取一筆要取消的訂單！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    const Order& o = m_orders[sel];
    std::string orderId = o.getOrderId();
    std::string curStatus = o.getStatus();
    if (curStatus != "Pending" && curStatus != "Paid" && curStatus != "Preparing") {
        wxMessageBox(ToWx("僅未出貨之訂單（Pending / Paid / Preparing）可申請取消！"),
            ToWx("無法取消"), wxOK | wxICON_WARNING, this);
        return;
    }

    wxString msg = ToWx("確定取消訂單 ") + ToWx(orderId) +
        ToWx("？\n系統將自動回補商品庫存並退還已折抵的 momo 幣。");
    if (wxMessageBox(msg, ToWx("確認取消"), wxYES_NO | wxICON_QUESTION, this) != wxYES) return;

    OrderController oc;
    if (oc.updateOrderStatus(orderId, "Cancelled")) {
        SyncMemberCoinsFromDB();
        RefreshUserHeader();
        std::string kw, cat;
        GetCurrentSearchFilter(kw, cat);
        LoadOrders();
        m_listOrderItems->DeleteAllItems();
        LoadProducts(kw, cat);
        wxMessageBox(ToWx("訂單已取消，庫存與 momo 幣已同步回補！"),
            ToWx("完成"), wxOK | wxICON_INFORMATION, this);
    }
    else {
        wxMessageBox(ToWx("取消訂單失敗！"), ToWx("錯誤"), wxOK | wxICON_ERROR, this);
    }
}