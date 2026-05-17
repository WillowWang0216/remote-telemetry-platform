#include "pch.h"
#include "RemoteClient.h"
#include "afxdialogex.h"
#include "CWatchDialog.h"
#include "RemoteClientDlg.h"
#include "ClientController.h"

IMPLEMENT_DYNAMIC(CWatchDialog, CDialogEx)

CWatchDialog::CWatchDialog(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_DLG_WATCH, pParent)
{
    m_isFull = false;
    m_nObjWidth = -1;
    m_nObjHeight = -1;
}

CWatchDialog::~CWatchDialog()
{
}

void CWatchDialog::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_WATCH, m_picture);
}


BEGIN_MESSAGE_MAP(CWatchDialog, CDialogEx)
    ON_WM_TIMER()
    ON_STN_CLICKED(IDC_WATCH, &CWatchDialog::OnStnClickedWatch)
    ON_WM_LBUTTONDBLCLK()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_RBUTTONDBLCLK()
    ON_WM_RBUTTONDOWN()
    ON_WM_RBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_BN_CLICKED(IDC_BTN_LOCK, &CWatchDialog::OnBnClickedBtnLock)
    ON_BN_CLICKED(IDC_BTN_UNLOCK, &CWatchDialog::OnBnClickedBtnUnlock)
    ON_MESSAGE(WM_SEND_PACK_ACK,&CWatchDialog::OnSendPackAck)
END_MESSAGE_MAP()


CPoint CWatchDialog::UserPoint2RemoteScreenPoint(CPoint& point,bool isScreen)
{
    CRect clientRect;
    if(!isScreen) ClientToScreen(&point);
    m_picture.ScreenToClient(&point);
    TRACE("x=%d y=%d\r\n", point.x, point.y);
    m_picture.GetWindowRect(clientRect);
    float width0 = clientRect.Width();
    float height0 = clientRect.Height();
    int width = m_nObjWidth, height = m_nObjHeight;
    int x = point.x * width / width0;
    int y = point.y * height / height0;
    TRACE("x=%d y=%d\r\n", clientRect.Width(), clientRect.Height());
    return CPoint(x,y);
}

BOOL CWatchDialog::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    m_isFull = false;
    return TRUE;
}

void CWatchDialog::OnTimer(UINT_PTR nIDEvent)
{
    CDialogEx::OnTimer(nIDEvent);
}

LRESULT CWatchDialog::OnSendPackAck(WPARAM wParam, LPARAM lParam)
{
    if (lParam == -1 || ( lParam == -2)) {
    }
    else if (lParam == 1) {
    }
    else {
        CPacket* pPacket = (CPacket*)wParam;
        if (pPacket != NULL) {
            CPacket head = *(CPacket*)wParam;
            delete (CPacket*)wParam;
            switch (head.sCmd) {
            case 6:
            {
                CLabTool::Bytes2Image(m_image, head.strData);
                CRect rect;
                m_picture.GetWindowRect(rect);
                m_nObjWidth = m_image.GetWidth();
                m_nObjHeight = m_image.GetHeight();
                m_image.StretchBlt(
                    m_picture.GetDC()->GetSafeHdc(), 0, 0, rect.Width(), rect.Height(), SRCCOPY);
                m_picture.InvalidateRect(NULL);
                TRACE("Image updated %d %d %08X\r\n", m_nObjWidth, m_nObjHeight, (HBITMAP)m_image);
                m_image.Destroy();
                break;
            }
            case 5:
                TRACE("Remote responded to mouse action\r\n");
                break;
            case 7:
            case 8:
            default:
                break;
            }
        }
    }

    return 0;
}

void CWatchDialog::OnLButtonDblClk(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 0;
        event.nAction = 2;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(),5,true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnLButtonDblClk(nFlags, point);
}


void CWatchDialog::OnLButtonDown(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        TRACE("x=%d y=%d\r\n", point.x, point.y);
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        TRACE("x=%d y=%d\r\n", point.x, point.y);
        TRACE("remote:%d %d\r\n", remote.x, remote.y);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 0;
        event.nAction = 2;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(),5, true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnLButtonDown(nFlags, point);
}


void CWatchDialog::OnLButtonUp(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 0;
        event.nAction = 3;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 5, true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnLButtonUp(nFlags, point);
}


void CWatchDialog::OnRButtonDblClk(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 1;
        event.nAction = 1;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 5, true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnRButtonDblClk(nFlags, point);
}


void CWatchDialog::OnRButtonDown(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 1;
        event.nAction = 2;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 5, true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnRButtonDown(nFlags, point);
}


void CWatchDialog::OnRButtonUp(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 1;
        event.nAction = 3;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 5, true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnRButtonUp(nFlags, point);
}


void CWatchDialog::OnMouseMove(UINT nFlags, CPoint point)
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint remote = UserPoint2RemoteScreenPoint(point);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 8;
        event.nAction = 0;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 5, true, (BYTE*)&event, sizeof(event));
    }
    CDialog::OnMouseMove(nFlags, point);
}



void CWatchDialog::OnStnClickedWatch()
{
    if ((m_nObjWidth != -1) && (m_nObjHeight != -1)) {
        CPoint point;
        GetCursorPos(&point);
        CPoint remote = UserPoint2RemoteScreenPoint(point, true);
        MOUSEEV event;
        event.ptXY = remote;
        event.nButton = 0;
        event.nAction = 0;
        CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 5, true, (BYTE*)&event, sizeof(event));
    }
}


void CWatchDialog::OnOK()
{
}


void CWatchDialog::OnBnClickedBtnLock()
{
    CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 7);
}


void CWatchDialog::OnBnClickedBtnUnlock()
{
    CClientController::getInstance()->SendCommandPacket(GetSafeHwnd(), 8);
}
