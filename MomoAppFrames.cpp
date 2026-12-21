// 防止 Windows 標頭檔污染 min/max 巨集，並避開 winsock 與 mysql.h 衝突
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include "MomoAppFrames.h"
#include "MomoControllers.h"

#include <wx/textdlg.h>
#include <wx/choicdlg.h>
#include <algorithm>

// ==========================================
// MomoLoginFrame 實作
// ==========================================
MomoLoginFrame::MomoLoginFrame(wxWindow* parent, LoginSuccessCallback onLoginSuccess)
    : LoginFrameBase(parent),
    m_onLoginSuccess(std::move(onLoginSuccess)) {
    Centre();
}

void MomoLoginFrame::OnLoginClick(wxCommandEvent& event) {
    std::string username = ToUtf8(m_txtAccount->GetValue().Trim(true).Trim(false));
    std::string password = ToUtf8(m_txtPassword->GetValue());

    if (username.empty() || password.empty()) {
        wxMessageBox(ToWx("請輸入帳號與密碼！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    AuthController authCtrl;
    std::unique_ptr<User> loggedUser(authCtrl.login(username, password));
    if (!loggedUser) {
        wxMessageBox(ToWx("帳號或密碼錯誤，請重新確認！"), ToWx("登入失敗"), wxOK | wxICON_ERROR, this);
        return;
    }

    // 切換到主視窗後直接 return，不要再存取已被 Destroy() 的 this
    if (m_onLoginSuccess) {
        m_onLoginSuccess(std::move(loggedUser), this);
    }
}

void MomoLoginFrame::OnRegisterClick(wxCommandEvent& event) {
    std::string username = ToUtf8(m_txtAccount->GetValue().Trim(true).Trim(false));
    std::string password = ToUtf8(m_txtPassword->GetValue());

    if (username.empty() || password.empty()) {
        wxMessageBox(ToWx("請先在帳號與密碼欄輸入想註冊的內容！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    // MomoUI 登入視窗沒有 Email 與地址欄位，改用彈出對話框補收
    wxTextEntryDialog emailDlg(this, ToWx("請輸入 Email："), ToWx("會員註冊 (1/2)"));
    if (emailDlg.ShowModal() != wxID_OK) return;
    std::string email = ToUtf8(emailDlg.GetValue().Trim(true).Trim(false));
    if (email.empty()) {
        wxMessageBox(ToWx("Email 不可空白！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    wxTextEntryDialog addrDlg(this, ToWx("請輸入收件地址："), ToWx("會員註冊 (2/2)"));
    if (addrDlg.ShowModal() != wxID_OK) return;
    std::string address = ToUtf8(addrDlg.GetValue().Trim(true).Trim(false));
    if (address.empty()) {
        wxMessageBox(ToWx("收件地址不可空白！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    AuthController authCtrl;
    if (!authCtrl.registerMember(username, password, email, address)) {
        wxMessageBox(ToWx("註冊失敗！此帳號可能已被註冊，或資料庫寫入錯誤。"),
            ToWx("註冊失敗"), wxOK | wxICON_ERROR, this);
        return;
    }

    wxMessageBox(ToWx("註冊成功！已贈送 100 momo 幣，現在可以按「登入」進入商城。"),
        ToWx("完成"), wxOK | wxICON_INFORMATION, this);
}

// ==========================================
// MomoMainFrame 實作
// ==========================================
MomoMainFrame::MomoMainFrame(wxWindow* parent,
    std::unique_ptr<User> user,
    LogoutCallback onLogout)
    : MainShopFrameBase(parent),
    m_currentUser(std::move(user)),
    m_cart(m_currentUser ? m_currentUser->getUserId() : 0),
    m_onLogout(std::move(onLogout)) {
    Centre();
    InitTables();
    RefreshUserHeader();
    LoadProducts();
    LoadCoupons();
    LoadOrders();
    RefreshCartUI();

    // 如果是管理員帳號，停用購買與結帳控制項，但保留瀏覽商品與檢視全部訂單
    if (dynamic_cast<Member*>(m_currentUser.get()) == nullptr) {
        m_btnAddCart->Enable(false);
        m_spinQty->Enable(false);
        m_btnRemoveItem->Enable(false);
        m_choiceCoupon->Enable(false);
        m_txtUseCoin->Enable(false);
        m_btnCheckout->Enable(false);
        m_lblFinalPrice->SetLabel(ToWx("管理員模式"));
    }

    // 初始化完畢後再動態綁定，改選折價券或輸入點數就會即時試算
    m_choiceCoupon->Bind(wxEVT_CHOICE, &MomoMainFrame::OnCouponChanged, this);
    m_txtUseCoin->Bind(wxEVT_TEXT, &MomoMainFrame::OnUseCoinChanged, this);
}

void MomoMainFrame::InitTables() {
    // 1. 商品列表欄位
    m_listProducts->ClearAll();
    m_listProducts->InsertColumn(0, ToWx("品號"), wxLIST_FORMAT_LEFT, 70);
    m_listProducts->InsertColumn(1, ToWx("分類"), wxLIST_FORMAT_LEFT, 100);
    m_listProducts->InsertColumn(2, ToWx("品名"), wxLIST_FORMAT_LEFT, 340);
    m_listProducts->InsertColumn(3, ToWx("價格"), wxLIST_FORMAT_RIGHT, 110);
    m_listProducts->InsertColumn(4, ToWx("庫存"), wxLIST_FORMAT_RIGHT, 90);

    // 2. 購物車列表欄位
    m_listCart->ClearAll();
    m_listCart->InsertColumn(0, ToWx("品號"), wxLIST_FORMAT_LEFT, 70);
    m_listCart->InsertColumn(1, ToWx("品名"), wxLIST_FORMAT_LEFT, 300);
    m_listCart->InsertColumn(2, ToWx("單價"), wxLIST_FORMAT_RIGHT, 100);
    m_listCart->InsertColumn(3, ToWx("數量"), wxLIST_FORMAT_RIGHT, 80);
    m_listCart->InsertColumn(4, ToWx("小計"), wxLIST_FORMAT_RIGHT, 110);

    // 3. 歷史訂單列表欄位
    m_listOrders->ClearAll();
    m_listOrders->InsertColumn(0, ToWx("訂單編號"), wxLIST_FORMAT_LEFT, 145);
    m_listOrders->InsertColumn(1, ToWx("下單時間"), wxLIST_FORMAT_LEFT, 155);
    m_listOrders->InsertColumn(2, ToWx("原價"), wxLIST_FORMAT_RIGHT, 80);
    m_listOrders->InsertColumn(3, ToWx("券折"), wxLIST_FORMAT_RIGHT, 70);
    m_listOrders->InsertColumn(4, ToWx("幣折"), wxLIST_FORMAT_RIGHT, 70);
    m_listOrders->InsertColumn(5, ToWx("實付"), wxLIST_FORMAT_RIGHT, 90);
    m_listOrders->InsertColumn(6, ToWx("狀態"), wxLIST_FORMAT_LEFT, 90);

    // 4. 訂單商品明細欄位
    m_listOrderItems->ClearAll();
    m_listOrderItems->InsertColumn(0, ToWx("品號"), wxLIST_FORMAT_LEFT, 80);
    m_listOrderItems->InsertColumn(1, ToWx("品名"), wxLIST_FORMAT_LEFT, 340);
    m_listOrderItems->InsertColumn(2, ToWx("單價"), wxLIST_FORMAT_RIGHT, 110);
    m_listOrderItems->InsertColumn(3, ToWx("數量"), wxLIST_FORMAT_RIGHT, 90);
    m_listOrderItems->InsertColumn(4, ToWx("小計"), wxLIST_FORMAT_RIGHT, 110);

    m_spinQty->SetRange(1, 99);
    m_spinQty->SetValue(1);
    m_txtUseCoin->ChangeValue("0");
}

void MomoMainFrame::RefreshUserHeader() {
    if (!m_currentUser) return;

    m_lblUserName->SetLabel(ToWx("歡迎回來，") + ToWx(m_currentUser->getUsername())
        + ToWx("（") + ToWx(m_currentUser->getRole()) + ToWx("）"));

    if (auto* member = dynamic_cast<Member*>(m_currentUser.get())) {
        m_lblMomoCoin->SetLabel(ToWx("momo 幣餘額：") + wxString::Format("%d", member->getMomoCoins()));
    }
    else {
        m_lblMomoCoin->SetLabel(ToWx("權限：系統管理員"));
    }
    m_panelMain->Layout();
}

void MomoMainFrame::LoadProducts() {
    ProductController prodCtrl;
    m_products = prodCtrl.searchProducts("", "全部");

    m_listProducts->DeleteAllItems();
    for (size_t i = 0; i < m_products.size(); ++i) {
        const auto& p = m_products[i];
        long row = m_listProducts->InsertItem(static_cast<long>(i), wxString::Format("%d", p.getProductId()));
        m_listProducts->SetItem(row, 1, ToWx(p.getCategory()));
        m_listProducts->SetItem(row, 2, ToWx(p.getName()));
        m_listProducts->SetItem(row, 3, wxString::Format("$%.0f", p.getPrice()));
        m_listProducts->SetItem(row, 4, wxString::Format("%d", p.getStock()));
    }
}

void MomoMainFrame::LoadCoupons() {
    m_coupons.clear();
    m_choiceCoupon->Clear();
    m_choiceCoupon->Append(ToWx("不使用折價券"));

    DBHelper& db = DBHelper::getInstance();
    std::string sql = "SELECT couponCode, discountValue, minSpend FROM coupons WHERE isUsed = 0";
    MYSQL_RES* res = db.executeQuery(sql);
    if (res) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            UiCoupon c;
            c.code = row[0] ? row[0] : "";
            c.discountValue = row[1] ? std::stod(row[1]) : 0.0;
            c.minSpend = row[2] ? std::stod(row[2]) : 0.0;
            m_coupons.push_back(c);

            wxString label = ToWx(c.code)
                + wxString::Format(ToWx("（折 $%.0f，滿 $%.0f 可用）"), c.discountValue, c.minSpend);
            m_choiceCoupon->Append(label);
        }
        mysql_free_result(res);
    }
    m_choiceCoupon->SetSelection(0);
}

void MomoMainFrame::LoadOrders() {
    OrderController orderCtrl;
    auto* member = dynamic_cast<Member*>(m_currentUser.get());
    int targetMemberId = member ? member->getUserId() : -1; // -1 = 管理員查全部
    m_orders = orderCtrl.getOrders(targetMemberId);

    m_listOrders->DeleteAllItems();
    m_listOrderItems->DeleteAllItems();
    for (size_t i = 0; i < m_orders.size(); ++i) {
        const auto& o = m_orders[i];
        long row = m_listOrders->InsertItem(static_cast<long>(i), ToWx(o.getOrderId()));
        m_listOrders->SetItem(row, 1, ToWx(o.getOrderDate()));
        m_listOrders->SetItem(row, 2, wxString::Format("$%.0f", o.getOriginalAmount()));
        m_listOrders->SetItem(row, 3, wxString::Format("-$%.0f", o.getDiscountAmount()));
        m_listOrders->SetItem(row, 4, wxString::Format("-%d", o.getUsedMomoCoins()));
        m_listOrders->SetItem(row, 5, wxString::Format("$%.0f", o.getFinalAmount()));
        m_listOrders->SetItem(row, 6, ToWx(o.getStatus()));
    }
}

void MomoMainFrame::RefreshCartUI() {
    const auto& items = m_cart.getItems();
    m_listCart->DeleteAllItems();
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        long row = m_listCart->InsertItem(static_cast<long>(i), wxString::Format("%d", item.getProductId()));
        m_listCart->SetItem(row, 1, ToWx(item.getProductName()));
        m_listCart->SetItem(row, 2, wxString::Format("$%.0f", item.getUnitPrice()));
        m_listCart->SetItem(row, 3, wxString::Format("%d", item.getQuantity()));
        m_listCart->SetItem(row, 4, wxString::Format("$%.0f", item.getSubTotal()));
    }
    RecalculateFinalPrice();
}

void MomoMainFrame::RecalculateFinalPrice() {
    auto* member = dynamic_cast<Member*>(m_currentUser.get());
    if (!member) {
        m_lblFinalPrice->SetLabel(ToWx("管理員模式"));
        return;
    }

    double subtotal = m_cart.getTotalPrice();
    if (m_cart.getItems().empty()) {
        m_lblFinalPrice->SetLabel(wxT("$0"));
        m_panelCart->Layout();
        return;
    }

    std::string couponCode = "";
    int couponIdx = m_choiceCoupon->GetSelection();
    if (couponIdx > 0 && static_cast<size_t>(couponIdx - 1) < m_coupons.size()) {
        couponCode = m_coupons[couponIdx - 1].code;
    }

    long rawUseCoins = 0;
    wxString coinStr = m_txtUseCoin->GetValue().Trim(true).Trim(false);
    if (!coinStr.IsEmpty() && !coinStr.ToLong(&rawUseCoins)) {
        rawUseCoins = 0;
    }
    if (rawUseCoins < 0) rawUseCoins = 0;

    // 先把點數限制在會員餘額內，避開 applyDiscountPreview 同時超額又超 30% 時的判斷順序問題
    int safeCoins = static_cast<int>(std::min<long>(rawUseCoins, member->getMomoCoins()));

    OrderController orderCtrl;
    double couponDisc = 0.0;
    int actualCoins = 0;
    std::string msg;
    double finalPrice = orderCtrl.applyDiscountPreview(
        subtotal, couponCode, member, safeCoins, couponDisc, actualCoins, msg);

    wxString text = wxString::Format("$%.0f", finalPrice);
    if (couponDisc > 0.0 || actualCoins > 0) {
        text += wxString::Format(ToWx("（原 $%.0f / 券 -$%.0f / 幣 -%d）"),
            subtotal, couponDisc, actualCoins);
    }
    else if (!couponCode.empty() && couponDisc == 0.0) {
        text += ToWx("（未達折價券門檻）");
    }
    m_lblFinalPrice->SetLabel(text);
    m_panelCart->Layout();
}

void MomoMainFrame::OnLogoutClick(wxCommandEvent& event) {
    if (m_onLogout) {
        m_onLogout(this);
    }
}

void MomoMainFrame::OnAddCartClick(wxCommandEvent& event) {
    if (dynamic_cast<Member*>(m_currentUser.get()) == nullptr) {
        wxMessageBox(ToWx("管理員帳號無法使用購物車！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    long sel = m_listProducts->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (sel == -1 || static_cast<size_t>(sel) >= m_products.size()) {
        wxMessageBox(ToWx("請先在表格裡點選一項商品！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    const auto& prod = m_products[sel];
    int addQty = m_spinQty->GetValue();

    CartController cartCtrl;
    if (!cartCtrl.addToCart(&m_cart, prod.getProductId(), addQty)) {
        wxMessageBox(ToWx("庫存不足（含購物車內既有數量）！"), ToWx("庫存不足"), wxOK | wxICON_WARNING, this);
        return;
    }

    RefreshCartUI();
    wxMessageBox(ToWx("已加入購物車！"), ToWx("完成"), wxOK | wxICON_INFORMATION, this);
}

void MomoMainFrame::OnRemoveItemClick(wxCommandEvent& event) {
    long sel = m_listCart->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    const auto& items = m_cart.getItems();
    if (sel == -1 || static_cast<size_t>(sel) >= items.size()) {
        wxMessageBox(ToWx("請先點選要移除的購物車商品！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    m_cart.removeItem(items[sel].getProductId());
    RefreshCartUI();
}

void MomoMainFrame::OnCouponChanged(wxCommandEvent& event) {
    RecalculateFinalPrice();
}

void MomoMainFrame::OnUseCoinChanged(wxCommandEvent& event) {
    RecalculateFinalPrice();
}

void MomoMainFrame::OnCheckoutClick(wxCommandEvent& event) {
    auto* member = dynamic_cast<Member*>(m_currentUser.get());
    if (!member) {
        wxMessageBox(ToWx("管理員帳號無法結帳！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }
    if (m_cart.getItems().empty()) {
        wxMessageBox(ToWx("購物車是空的，先去挑點商品吧！"), ToWx("提示"), wxOK | wxICON_WARNING, this);
        return;
    }

    long rawUseCoins = 0;
    wxString coinStr = m_txtUseCoin->GetValue().Trim(true).Trim(false);
    if (!coinStr.IsEmpty() && !coinStr.ToLong(&rawUseCoins)) {
        wxMessageBox(ToWx("momo 幣折抵欄位請輸入整數數字！"), ToWx("格式錯誤"), wxOK | wxICON_WARNING, this);
        return;
    }
    if (rawUseCoins < 0) {
        wxMessageBox(ToWx("momo 幣折抵不可為負數！"), ToWx("格式錯誤"), wxOK | wxICON_WARNING, this);
        return;
    }

    std::string couponCode = "";
    int couponIdx = m_choiceCoupon->GetSelection();
    if (couponIdx > 0 && static_cast<size_t>(couponIdx - 1) < m_coupons.size()) {
        couponCode = m_coupons[couponIdx - 1].code;
    }

    // 先限制在餘額內，再讓後端套用 30% 上限與折價券門檻試算
    int safeCoins = static_cast<int>(std::min<long>(rawUseCoins, member->getMomoCoins()));

    OrderController orderCtrl;
    double subtotal = m_cart.getTotalPrice();
    double couponDisc = 0.0;
    int actualCoins = 0;
    std::string previewMsg;
    double finalPrice = orderCtrl.applyDiscountPreview(
        subtotal, couponCode, member, safeCoins, couponDisc, actualCoins, previewMsg);

    if (!couponCode.empty() && couponDisc == 0.0) {
        int ans = wxMessageBox(
            ToWx(previewMsg) + ToWx("\n是否要在不使用折價券的情況下繼續結帳？"),
            ToWx("折價券未生效"), wxYES_NO | wxICON_WARNING, this);
        if (ans != wxYES) return;
        couponCode = "";
    }

    // MomoUI 沒有付款方式欄位，結帳時跳出選擇視窗（對應後端 Paid / Pending 狀態）
    wxArrayString payChoices;
    payChoices.Add(ToWx("信用卡"));
    payChoices.Add(ToWx("貨到付款"));
    wxSingleChoiceDialog payDlg(this, ToWx("請選擇付款方式："), ToWx("確認結帳"), payChoices);
    if (payDlg.ShowModal() != wxID_OK) return;
    std::string paymentMethod = ToUtf8(payDlg.GetStringSelection());

    wxString confirmText = wxString::Format(
        ToWx("商品小計：$%.0f\n折價券折抵：-$%.0f\nmomo 幣折抵：-%d 點\n付款方式：%s\n\n實付金額：$%.0f\n\n確定送出訂單嗎？"),
        subtotal, couponDisc, actualCoins, ToWx(paymentMethod), finalPrice);
    if (wxMessageBox(confirmText, ToWx("結帳確認"), wxYES_NO | wxICON_QUESTION, this) != wxYES) {
        return;
    }

    std::string errMsg;
    std::unique_ptr<Order> createdOrder(
        orderCtrl.checkout(member, &m_cart, couponCode, actualCoins, paymentMethod, errMsg));
    if (!createdOrder) {
        wxMessageBox(ToWx(errMsg.empty() ? "結帳失敗，請檢查庫存或資料庫狀態" : errMsg),
            ToWx("結帳失敗"), wxOK | wxICON_ERROR, this);
        return;
    }

    wxString doneMsg = wxString::Format(
        ToWx("結帳成功！\n訂單編號：%s\n實付金額：$%.0f\n狀態：%s"),
        ToWx(createdOrder->getOrderId()),
        createdOrder->getFinalAmount(),
        ToWx(createdOrder->getStatus()));
    wxMessageBox(doneMsg, ToWx("完成"), wxOK | wxICON_INFORMATION, this);

    // 清空輸入欄位並重新整理所有頁面資料
    m_txtUseCoin->ChangeValue("0");
    RefreshUserHeader();
    LoadProducts();
    LoadCoupons();
    LoadOrders();
    RefreshCartUI();
}

void MomoMainFrame::OnRefreshOrdersClick(wxCommandEvent& event) {
    LoadOrders();
}

void MomoMainFrame::OnOrderSelected(wxListEvent& event) {
    long sel = event.GetIndex();
    if (sel < 0 || static_cast<size_t>(sel) >= m_orders.size()) {
        return;
    }

    DBHelper& db = DBHelper::getInstance();
    std::string orderId = m_orders[sel].getOrderId();
    std::string sql = "SELECT productId, productName, unitPrice, quantity FROM order_items WHERE orderId = '"
        + db.escape(orderId) + "'";

    m_listOrderItems->DeleteAllItems();
    MYSQL_RES* res = db.executeQuery(sql);
    if (!res) return;

    MYSQL_ROW row;
    long idx = 0;
    while ((row = mysql_fetch_row(res))) {
        int pid = row[0] ? std::stoi(row[0]) : 0;
        std::string pname = row[1] ? row[1] : "";
        double price = row[2] ? std::stod(row[2]) : 0.0;
        int qty = row[3] ? std::stoi(row[3]) : 0;

        long rowIdx = m_listOrderItems->InsertItem(idx++, wxString::Format("%d", pid));
        m_listOrderItems->SetItem(rowIdx, 1, ToWx(pname));
        m_listOrderItems->SetItem(rowIdx, 2, wxString::Format("$%.0f", price));
        m_listOrderItems->SetItem(rowIdx, 3, wxString::Format("%d", qty));
        m_listOrderItems->SetItem(rowIdx, 4, wxString::Format("$%.0f", price * qty));
    }
    mysql_free_result(res);
}