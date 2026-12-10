// MsgBoxIGSBuyConfirm.cpp: implementation of the CMsgBoxIGSBuyConfirm class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "I18N/All.h"

#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM
#include "MsgBoxIGSBuyConfirm.h"
#include "CyberShopStyle.h"
#include "Audio/DSPlaySound.h"

#include "Core/Platform/StrSafe.h"

CMsgBoxIGSBuyConfirm::CMsgBoxIGSBuyConfirm()
{
    m_iMiddleCount = 7;
    m_wItemCode = 0;
    m_iPackageSeq = 0;
    m_iDisplaySeq = 0;
    m_iPriceSeq = 0;
    m_iCashType = 0;
    m_szItemName[0] = '\0';
    m_szItemSecondOption[0] = '\0';
    m_szItemPrice[0] = '\0';
    m_szItemPeriod[0] = '\0';

    for (int i = 0; i < NUM_LINE_CMB; i++)
    {
        m_szNotice[i][0] = '\0';
    }

    m_iNumNoticeLine = 0;
}

CMsgBoxIGSBuyConfirm::~CMsgBoxIGSBuyConfirm()
{
    Release();
}

bool CMsgBoxIGSBuyConfirm::Create(float fPriority)
{
    SetAddCallbackFunc();
    CNewUIMessageBoxBase::Create((IMAGE_IGS_WINDOW_WIDTH / 2) - (IMAGE_IGS_FRAME_WIDTH / 2), (IMAGE_IGS_WINDOW_HEIGHT / 2) - (IMAGE_IGS_FRAME_HEIGHT / 2), IMAGE_IGS_FRAME_WIDTH, IMAGE_IGS_FRAME_HEIGHT, fPriority);
    SetButtonInfo();
    SetMsgBackOpacity();
    return true;
}

void CMsgBoxIGSBuyConfirm::Initialize(WORD wItemCode, int iPackageSeq, int iDisplaySeq, int iPriceSeq, int iCashType, wchar_t* pszName, wchar_t* pszPrice, wchar_t* pszPeriod)
{
    m_wItemCode = wItemCode;
    m_iPackageSeq = iPackageSeq;
    m_iDisplaySeq = iDisplaySeq;
    m_iPriceSeq = iPriceSeq;
    m_iCashType = iCashType;

    // MU Cyber: the server names a variant by its excellent options, joined by " + ". Each option gets its own line,
    // because both together don't fit, and a duration of "-" isn't shown.
    wchar_t firstOption[MAX_TEXT_LENGTH] = { L'\0' };
    m_szItemSecondOption[0] = L'\0';
    if (const wchar_t* separator = wcsstr(pszName, L" + "))
    {
        const auto length = static_cast<size_t>(separator - pszName) < MAX_TEXT_LENGTH - 1 ? static_cast<size_t>(separator - pszName) : MAX_TEXT_LENGTH - 1;
        wcsncpy(firstOption, pszName, length);
        firstOption[length] = L'\0';
        mu_swprintf(m_szItemSecondOption, L"%ls", separator + 3);
    }
    else
    {
        mu_swprintf(firstOption, L"%ls", pszName);
    }

    mu_swprintf(m_szItemName, I18N::Game::ItemS, firstOption);
    mu_swprintf(m_szItemPrice, I18N::Game::PriceS, pszPrice);
    if (wcscmp(pszPeriod, L"-") != 0)
    {
        mu_swprintf(m_szItemPeriod, I18N::Game::DurationS, pszPeriod);
    }
    else
    {
        m_szItemPeriod[0] = L'\0';
    }

    //int m_iNumNoticeLine = SeparateTextIntoLines( I18N::Game::BoughtItemsUsedOrTakenOutOfStorageCannotBeReturned, txtline[0], NUM_LINE_CMB, MAX_LENGTH_CMB);
    m_iNumNoticeLine = ::DivideStringByPixel(&m_szNotice[0][0], NUM_LINE_CMB, MAX_TEXT_LENGTH, I18N::Game::BoughtItemsUsedOrTakenOutOfStorageCannotBeReturned, IGS_TEXT_NOTICE_WIDTH);
}

void CMsgBoxIGSBuyConfirm::Release()
{
    CNewUIMessageBoxBase::Release();
}

bool CMsgBoxIGSBuyConfirm::Update()
{
    m_BtnOk.Update();
    m_BtnCancel.Update();

    return true;
}

bool CMsgBoxIGSBuyConfirm::Render()
{
    EnableAlphaTest();

    RenderMsgBackColor(true);

    RenderFrame();
    RenderTexts();
    RenderButtons();
    DisableAlphaBlend();

    return true;
}

void CMsgBoxIGSBuyConfirm::SetAddCallbackFunc()
{
    AddCallbackFunc(CMsgBoxIGSBuyConfirm::LButtonUp, MSGBOX_EVENT_MOUSE_LBUTTON_UP);
    AddCallbackFunc(CMsgBoxIGSBuyConfirm::OKButtonDown, MSGBOX_EVENT_USER_COMMON_OK);
    AddCallbackFunc(CMsgBoxIGSBuyConfirm::CancelButtonDown, MSGBOX_EVENT_USER_COMMON_CANCEL);
}

CALLBACK_RESULT CMsgBoxIGSBuyConfirm::LButtonUp(class CNewUIMessageBoxBase* pOwner, const leaf::xstreambuf& xParam)
{
    auto* pOwnMsgBox = dynamic_cast<CMsgBoxIGSBuyConfirm*>(pOwner);
    if (pOwnMsgBox)
    {
        if (pOwnMsgBox->m_BtnOk.IsMouseIn() == true)
        {
            g_MessageBox->SendEvent(pOwner, MSGBOX_EVENT_USER_COMMON_OK);
            return CALLBACK_BREAK;
        }

        if (pOwnMsgBox->m_BtnCancel.IsMouseIn() == true)
        {
            g_MessageBox->SendEvent(pOwner, MSGBOX_EVENT_USER_COMMON_CANCEL);
            return CALLBACK_BREAK;
        }
    }

    return CALLBACK_CONTINUE;
}

CALLBACK_RESULT CMsgBoxIGSBuyConfirm::OKButtonDown(class CNewUIMessageBoxBase* pOwner, const leaf::xstreambuf& xParam)
{
    auto* pOwnMsgBox = dynamic_cast<CMsgBoxIGSBuyConfirm*>(pOwner);
    SocketClient->ToGameServer()->SendCashShopItemBuyRequest(pOwnMsgBox->m_iPackageSeq, pOwnMsgBox->m_iDisplaySeq, pOwnMsgBox->m_iPriceSeq, pOwnMsgBox->m_wItemCode, pOwnMsgBox->m_iCashType, 0);
    PlayBuffer(SOUND_CLICK01);
    g_MessageBox->SendEvent(pOwner, MSGBOX_EVENT_DESTROY);
    return CALLBACK_BREAK;
}

CALLBACK_RESULT CMsgBoxIGSBuyConfirm::CancelButtonDown(class CNewUIMessageBoxBase* pOwner, const leaf::xstreambuf& xParam)
{
    PlayBuffer(SOUND_CLICK01);
    g_MessageBox->SendEvent(pOwner, MSGBOX_EVENT_DESTROY);
    return CALLBACK_BREAK;
}

void CMsgBoxIGSBuyConfirm::SetButtonInfo()
{
    m_BtnOk.SetInfo(IMAGE_IGS_BUTTON, GetPos().x + IGS_BTN_OK_POS_X, GetPos().y + IGS_BTN_POS_Y, IMAGE_IGS_BTN_WIDTH, IMAGE_IGS_BTN_HEIGHT, CNewUIMessageBoxButton::MSGBOX_BTN_CUSTOM, true);
    m_BtnOk.MoveTextPos(0, -1);
    m_BtnOk.SetText(I18N::Game::OK);
    m_BtnCancel.SetInfo(IMAGE_IGS_BUTTON, GetPos().x + IGS_BTN_CANCEL_POS_X, GetPos().y + IGS_BTN_POS_Y, IMAGE_IGS_BTN_WIDTH, IMAGE_IGS_BTN_HEIGHT, CNewUIMessageBoxButton::MSGBOX_BTN_CUSTOM, true);
    m_BtnCancel.MoveTextPos(0, -1);
    m_BtnCancel.SetText(I18N::Game::Cancel);
}

void CMsgBoxIGSBuyConfirm::RenderFrame()
{
    namespace Style = GameShop::CyberStyle;
    const float x = static_cast<float>(GetPos().x);
    const float y = static_cast<float>(GetPos().y);
    Style::DrawMessageBox(x, y, IMAGE_IGS_FRAME_WIDTH, IMAGE_IGS_FRAME_HEIGHT, I18N::Game::PurchaseConfirmation);
    Style::DrawInset(x + IGS_TEXTBOX_POS_X, y + IGS_TEXTBOX_POS_Y, IMAGE_IGS_TEXTBOX_WIDTH, IMAGE_IGS_TEXTBOX_HEIGHT);
    EndRenderColor();
}

void CMsgBoxIGSBuyConfirm::RenderTexts()
{
    g_pRenderText->SetBgColor(0, 0, 0, 0);
    g_pRenderText->SetTextColor(241, 233, 238, 255);
    g_pRenderText->SetFont(g_hFontBold);
    g_pRenderText->SetFont(g_hFont);
    g_pRenderText->RenderText(GetPos().x, GetPos().y + IGS_TEXT_QUESTION_POS_Y, I18N::Game::DoYouWishToBuyTheFollowingItemS, IMAGE_IGS_FRAME_WIDTH, 0, RT3_SORT_CENTER);
    g_pRenderText->SetTextColor(255, 233, 168, 255);
    // The lines of the item, one under the other: name, second option, price and duration, if they have a text.
    const wchar_t* lines[] = { m_szItemName, m_szItemSecondOption, m_szItemPrice, m_szItemPeriod };
    const int lineHeight = IGS_TEXT_ITEM_INFO_PRICE_POS_Y - IGS_TEXT_ITEM_INFO_NAME_POS_Y;
    int lineY = IGS_TEXT_ITEM_INFO_NAME_POS_Y;
    for (const wchar_t* line : lines)
    {
        if (line[0] == L'\0' || lineY > IGS_TEXT_ITEM_INFO_PERIOD_POS_Y)
        {
            continue;
        }

        g_pRenderText->RenderText(GetPos().x + IGS_TEXT_ITEM_INFO_POS_X, GetPos().y + lineY, line, IGS_TEXT_ITEM_INFO_WIDTH, 0, RT3_SORT_LEFT);
        lineY += lineHeight;
    }
    g_pRenderText->SetTextColor(241, 233, 238, 255);
    for (int i = 0; i < m_iNumNoticeLine; i++)
    {
        g_pRenderText->RenderText(GetPos().x, GetPos().y + IGS_TEXT_NOTICE_POS_Y + (i * 10), m_szNotice[i], IMAGE_IGS_FRAME_WIDTH, 0, RT3_SORT_CENTER);
    }
}

void CMsgBoxIGSBuyConfirm::RenderButtons()
{
    GameShop::CyberStyle::RenderMessageBoxButton(m_BtnOk, true);
    GameShop::CyberStyle::RenderMessageBoxButton(m_BtnCancel, false);
}

bool CMsgBoxIGSBuyConfirmLayout::SetLayout()
{
    CMsgBoxIGSBuyConfirm* pMsgBox = GetMsgBox();
    if (pMsgBox == nullptr)
        return false;

    if (false == pMsgBox->Create())
        return false;

    return true;
}

#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM
