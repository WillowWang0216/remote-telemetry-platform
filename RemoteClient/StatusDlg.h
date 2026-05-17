#pragma once
#include "afxdialogex.h"


class CStatusDlg : public CDialog
{
    DECLARE_DYNAMIC(CStatusDlg)

public:
    CStatusDlg(CWnd* pParent = nullptr);
    virtual ~CStatusDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DLG_STATUS };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()
public:
    CEdit m_info;
};
