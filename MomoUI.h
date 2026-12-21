///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-0-g80c4cb6)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/string.h>
#include <wx/stattext.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>
#include <wx/frame.h>
#include <wx/listctrl.h>
#include <wx/spinctrl.h>
#include <wx/choice.h>
#include <wx/notebook.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class LoginFrameBase
///////////////////////////////////////////////////////////////////////////////
class LoginFrameBase : public wxFrame
{
	private:

	protected:
		wxPanel* m_panelLogin;
		wxStaticText* m_lblAccount;
		wxTextCtrl* m_txtAccount;
		wxStaticText* m_lblPassword;
		wxTextCtrl* m_txtPassword;
		wxButton* m_btnLogin;
		wxButton* m_btnRegister;

		// Virtual event handlers, override them in your derived class
		virtual void OnLoginClick( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnRegisterClick( wxCommandEvent& event ) { event.Skip(); }


	public:

		LoginFrameBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = wxT("momo 購物網 - 登入與註冊"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize( 420,240 ), long style = wxDEFAULT_FRAME_STYLE|wxTAB_TRAVERSAL );

		~LoginFrameBase();

};

///////////////////////////////////////////////////////////////////////////////
/// Class MainShopFrameBase
///////////////////////////////////////////////////////////////////////////////
class MainShopFrameBase : public wxFrame
{
	private:

	protected:
		wxPanel* m_panelMain;
		wxStaticText* m_lblUserName;
		wxStaticText* m_lblMomoCoin;
		wxButton* m_btnLogout;
		wxNotebook* m_notebook;
		wxPanel* m_panelBrowse;
		wxListCtrl* m_listProducts;
		wxStaticText* m_lblQty;
		wxSpinCtrl* m_spinQty;
		wxButton* m_btnAddCart;
		wxPanel* m_panelCart;
		wxListCtrl* m_listCart;
		wxButton* m_btnRemoveItem;
		wxStaticText* m_lblCoupon;
		wxChoice* m_choiceCoupon;
		wxStaticText* m_lblUseCoin;
		wxTextCtrl* m_txtUseCoin;
		wxStaticText* m_lblFinalPriceTitle;
		wxStaticText* m_lblFinalPrice;
		wxButton* m_btnCheckout;
		wxPanel* m_panelOrders;
		wxListCtrl* m_listOrders;
		wxStaticText* m_lblOrderItemsTitle;
		wxListCtrl* m_listOrderItems;
		wxButton* m_btnRefreshOrders;

		// Virtual event handlers, override them in your derived class
		virtual void OnLogoutClick( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnAddCartClick( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnRemoveItemClick( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnCheckoutClick( wxCommandEvent& event ) { event.Skip(); }
		virtual void OnOrderSelected( wxListEvent& event ) { event.Skip(); }
		virtual void OnRefreshOrdersClick( wxCommandEvent& event ) { event.Skip(); }


	public:

		MainShopFrameBase( wxWindow* parent, wxWindowID id = wxID_ANY, const wxString& title = wxT("momo 購物系統"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize( 850,620 ), long style = wxDEFAULT_FRAME_STYLE|wxTAB_TRAVERSAL );

		~MainShopFrameBase();

};

