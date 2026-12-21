///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-0-g80c4cb6)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

#include "MomoUI.h"

///////////////////////////////////////////////////////////////////////////

LoginFrameBase::LoginFrameBase( wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style ) : wxFrame( parent, id, title, pos, size, style )
{
	this->SetSizeHints( wxDefaultSize, wxDefaultSize );

	wxBoxSizer* bSizerLoginOuter;
	bSizerLoginOuter = new wxBoxSizer( wxVERTICAL );

	m_panelLogin = new wxPanel( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerLoginInner;
	bSizerLoginInner = new wxBoxSizer( wxVERTICAL );

	wxFlexGridSizer* fgSizerLogin;
	fgSizerLogin = new wxFlexGridSizer( 2, 2, 12, 10 );
	fgSizerLogin->AddGrowableCol( 1 );
	fgSizerLogin->SetFlexibleDirection( wxBOTH );
	fgSizerLogin->SetNonFlexibleGrowMode( wxFLEX_GROWMODE_SPECIFIED );

	m_lblAccount = new wxStaticText( m_panelLogin, wxID_ANY, wxT("帳號："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblAccount->Wrap( -1 );
	fgSizerLogin->Add( m_lblAccount, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_txtAccount = new wxTextCtrl( m_panelLogin, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerLogin->Add( m_txtAccount, 0, wxALL|wxEXPAND, 5 );

	m_lblPassword = new wxStaticText( m_panelLogin, wxID_ANY, wxT("密碼："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblPassword->Wrap( -1 );
	fgSizerLogin->Add( m_lblPassword, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_txtPassword = new wxTextCtrl( m_panelLogin, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PASSWORD );
	fgSizerLogin->Add( m_txtPassword, 0, wxALL|wxEXPAND, 5 );


	bSizerLoginInner->Add( fgSizerLogin, 1, wxALL|wxEXPAND, 15 );

	wxBoxSizer* bSizerLoginBtns;
	bSizerLoginBtns = new wxBoxSizer( wxHORIZONTAL );

	m_btnLogin = new wxButton( m_panelLogin, wxID_ANY, wxT("登入"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerLoginBtns->Add( m_btnLogin, 0, wxALL, 5 );

	m_btnRegister = new wxButton( m_panelLogin, wxID_ANY, wxT("註冊"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerLoginBtns->Add( m_btnRegister, 0, wxALL, 5 );


	bSizerLoginInner->Add( bSizerLoginBtns, 0, wxALIGN_CENTER_HORIZONTAL|wxALL, 10 );


	m_panelLogin->SetSizer( bSizerLoginInner );
	m_panelLogin->Layout();
	bSizerLoginInner->Fit( m_panelLogin );
	bSizerLoginOuter->Add( m_panelLogin, 1, wxEXPAND, 0 );


	this->SetSizer( bSizerLoginOuter );
	this->Layout();

	this->Centre( wxBOTH );

	// Connect Events
	m_btnLogin->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( LoginFrameBase::OnLoginClick ), NULL, this );
	m_btnRegister->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( LoginFrameBase::OnRegisterClick ), NULL, this );
}

LoginFrameBase::~LoginFrameBase()
{
}

MainShopFrameBase::MainShopFrameBase( wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style ) : wxFrame( parent, id, title, pos, size, style )
{
	this->SetSizeHints( wxDefaultSize, wxDefaultSize );

	wxBoxSizer* bSizerMainOuter;
	bSizerMainOuter = new wxBoxSizer( wxVERTICAL );

	m_panelMain = new wxPanel( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerMainInner;
	bSizerMainInner = new wxBoxSizer( wxVERTICAL );

	wxBoxSizer* bSizerTopBar;
	bSizerTopBar = new wxBoxSizer( wxHORIZONTAL );

	m_lblUserName = new wxStaticText( m_panelMain, wxID_ANY, wxT("歡迎回來，會員"), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblUserName->Wrap( -1 );
	bSizerTopBar->Add( m_lblUserName, 1, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_lblMomoCoin = new wxStaticText( m_panelMain, wxID_ANY, wxT("momo 幣餘額：0"), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblMomoCoin->Wrap( -1 );
	bSizerTopBar->Add( m_lblMomoCoin, 0, wxALIGN_CENTER_VERTICAL|wxRIGHT, 10 );

	m_btnLogout = new wxButton( m_panelMain, wxID_ANY, wxT("登出"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerTopBar->Add( m_btnLogout, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );


	bSizerMainInner->Add( bSizerTopBar, 0, wxALL|wxEXPAND, 8 );

	m_notebook = new wxNotebook( m_panelMain, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0 );
	m_panelBrowse = new wxPanel( m_notebook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerBrowse;
	bSizerBrowse = new wxBoxSizer( wxVERTICAL );

	m_listProducts = new wxListCtrl( m_panelBrowse, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT|wxLC_SINGLE_SEL );
	bSizerBrowse->Add( m_listProducts, 1, wxALL|wxEXPAND, 5 );

	wxBoxSizer* bSizerAddCart;
	bSizerAddCart = new wxBoxSizer( wxHORIZONTAL );

	m_lblQty = new wxStaticText( m_panelBrowse, wxID_ANY, wxT("數量："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblQty->Wrap( -1 );
	bSizerAddCart->Add( m_lblQty, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_spinQty = new wxSpinCtrl( m_panelBrowse, wxID_ANY, wxT("1"), wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 99, 1 );
	bSizerAddCart->Add( m_spinQty, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_btnAddCart = new wxButton( m_panelBrowse, wxID_ANY, wxT("加入購物車"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerAddCart->Add( m_btnAddCart, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );


	bSizerBrowse->Add( bSizerAddCart, 0, wxALIGN_RIGHT|wxALL, 5 );


	m_panelBrowse->SetSizer( bSizerBrowse );
	m_panelBrowse->Layout();
	bSizerBrowse->Fit( m_panelBrowse );
	m_notebook->AddPage( m_panelBrowse, wxT("商品瀏覽"), true );
	m_panelCart = new wxPanel( m_notebook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerCart;
	bSizerCart = new wxBoxSizer( wxVERTICAL );

	m_listCart = new wxListCtrl( m_panelCart, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT|wxLC_SINGLE_SEL );
	bSizerCart->Add( m_listCart, 1, wxALL|wxEXPAND, 5 );

	m_btnRemoveItem = new wxButton( m_panelCart, wxID_ANY, wxT("移除商品"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerCart->Add( m_btnRemoveItem, 0, wxALIGN_RIGHT|wxALL, 5 );

	wxFlexGridSizer* fgSizerCheckout;
	fgSizerCheckout = new wxFlexGridSizer( 2, 4, 8, 8 );
	fgSizerCheckout->AddGrowableCol( 1 );
	fgSizerCheckout->AddGrowableCol( 3 );
	fgSizerCheckout->SetFlexibleDirection( wxBOTH );
	fgSizerCheckout->SetNonFlexibleGrowMode( wxFLEX_GROWMODE_SPECIFIED );

	m_lblCoupon = new wxStaticText( m_panelCart, wxID_ANY, wxT("折價券："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblCoupon->Wrap( -1 );
	fgSizerCheckout->Add( m_lblCoupon, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	wxString m_choiceCouponChoices[] = { wxT("不使用折價券") };
	int m_choiceCouponNChoices = sizeof( m_choiceCouponChoices ) / sizeof( wxString );
	m_choiceCoupon = new wxChoice( m_panelCart, wxID_ANY, wxDefaultPosition, wxDefaultSize, m_choiceCouponNChoices, m_choiceCouponChoices, 0 );
	m_choiceCoupon->SetSelection( 0 );
	fgSizerCheckout->Add( m_choiceCoupon, 0, wxALL|wxEXPAND, 5 );

	m_lblUseCoin = new wxStaticText( m_panelCart, wxID_ANY, wxT("折抵 momo 幣："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblUseCoin->Wrap( -1 );
	fgSizerCheckout->Add( m_lblUseCoin, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_txtUseCoin = new wxTextCtrl( m_panelCart, wxID_ANY, wxT("0"), wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerCheckout->Add( m_txtUseCoin, 0, wxALL|wxEXPAND, 5 );

	m_lblFinalPriceTitle = new wxStaticText( m_panelCart, wxID_ANY, wxT("實付金額："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblFinalPriceTitle->Wrap( -1 );
	fgSizerCheckout->Add( m_lblFinalPriceTitle, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );

	m_lblFinalPrice = new wxStaticText( m_panelCart, wxID_ANY, wxT("$0"), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblFinalPrice->Wrap( -1 );
	fgSizerCheckout->Add( m_lblFinalPrice, 0, wxALIGN_CENTER_VERTICAL|wxALL, 5 );


	fgSizerCheckout->Add( 0, 0, 0, wxALL, 5 );

	m_btnCheckout = new wxButton( m_panelCart, wxID_ANY, wxT("確認結帳"), wxDefaultPosition, wxDefaultSize, 0 );
	fgSizerCheckout->Add( m_btnCheckout, 0, wxALIGN_RIGHT|wxALL, 5 );


	bSizerCart->Add( fgSizerCheckout, 0, wxALL|wxEXPAND, 8 );


	m_panelCart->SetSizer( bSizerCart );
	m_panelCart->Layout();
	bSizerCart->Fit( m_panelCart );
	m_notebook->AddPage( m_panelCart, wxT("購物車與結帳"), false );
	m_panelOrders = new wxPanel( m_notebook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL );
	wxBoxSizer* bSizerOrders;
	bSizerOrders = new wxBoxSizer( wxVERTICAL );

	m_listOrders = new wxListCtrl( m_panelOrders, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT|wxLC_SINGLE_SEL );
	bSizerOrders->Add( m_listOrders, 1, wxALL|wxEXPAND, 5 );

	m_lblOrderItemsTitle = new wxStaticText( m_panelOrders, wxID_ANY, wxT("訂單商品明細："), wxDefaultPosition, wxDefaultSize, 0 );
	m_lblOrderItemsTitle->Wrap( -1 );
	bSizerOrders->Add( m_lblOrderItemsTitle, 0, wxALL, 5 );

	m_listOrderItems = new wxListCtrl( m_panelOrders, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT|wxLC_SINGLE_SEL );
	bSizerOrders->Add( m_listOrderItems, 1, wxALL|wxEXPAND, 5 );

	m_btnRefreshOrders = new wxButton( m_panelOrders, wxID_ANY, wxT("重新整理"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizerOrders->Add( m_btnRefreshOrders, 0, wxALIGN_RIGHT|wxALL, 5 );


	m_panelOrders->SetSizer( bSizerOrders );
	m_panelOrders->Layout();
	bSizerOrders->Fit( m_panelOrders );
	m_notebook->AddPage( m_panelOrders, wxT("歷史訂單"), false );

	bSizerMainInner->Add( m_notebook, 1, wxALL|wxEXPAND, 5 );


	m_panelMain->SetSizer( bSizerMainInner );
	m_panelMain->Layout();
	bSizerMainInner->Fit( m_panelMain );
	bSizerMainOuter->Add( m_panelMain, 1, wxEXPAND, 0 );


	this->SetSizer( bSizerMainOuter );
	this->Layout();

	this->Centre( wxBOTH );

	// Connect Events
	m_btnLogout->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( MainShopFrameBase::OnLogoutClick ), NULL, this );
	m_btnAddCart->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( MainShopFrameBase::OnAddCartClick ), NULL, this );
	m_btnRemoveItem->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( MainShopFrameBase::OnRemoveItemClick ), NULL, this );
	m_btnCheckout->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( MainShopFrameBase::OnCheckoutClick ), NULL, this );
	m_listOrders->Connect( wxEVT_COMMAND_LIST_ITEM_SELECTED, wxListEventHandler( MainShopFrameBase::OnOrderSelected ), NULL, this );
	m_btnRefreshOrders->Connect( wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler( MainShopFrameBase::OnRefreshOrdersClick ), NULL, this );
}

MainShopFrameBase::~MainShopFrameBase()
{
}
