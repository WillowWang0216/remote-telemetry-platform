#pragma once
#include "afxdialogex.h"


class CLockDialog : public CDialog
{
    DECLARE_DYNAMIC(CLockDialog)

public:
    CLockDialog(CWnd* pParent = nullptr);
    virtual ~CLockDialog();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_INFO };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()
};
