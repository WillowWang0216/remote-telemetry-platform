#pragma once
#include "ClientSocket.h"
#include "StatusDlg.h"
#ifndef WM_SEND_PACK_ACK
#define WM_SEND_PACK_ACK (WM_USER+2)
#endif

class CRemoteClientDlg : public CDialogEx
{
public:
    CRemoteClientDlg(CWnd* pParent = nullptr);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_REMOTECLIENT_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

public:
    void LoadFileInfo();
private:
    bool m_isClosed;
    void DealCommand(WORD nCmd, const std::string& strData, LPARAM lParam);
    void InitUIData();
    void LoadFileCurrent();
    void Str2Tree(const std::string& driver,CTreeCtrl& tree);
    void UpdateFileInfo(const FILEINFO& finfo, HTREEITEM hParent);
    void UpdateDownloadFile(const std::string& strData, FILE* pFile);
    CString GetPath(HTREEITEM hTree);
    void DeleteTreeChildrenItem(HTREEITEM hTree);

protected:
    HICON m_hIcon;
    CStatusDlg m_dlgStatus;

    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnBnClickedBtnTest();
    DWORD m_server_address;
    CString m_nPort;
    afx_msg void OnBnClickedBtnFileinfo();
    CTreeCtrl m_Tree;
    afx_msg void OnTvnSelchangedTreeDir(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnNMClickTreeDir(NMHDR* pNMHDR, LRESULT* pResult);
    CListCtrl m_List;
    afx_msg void OnNMRClickListFile(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDownloadFile();
    afx_msg void OnDeleteFile();
    afx_msg void OnRunFile();
    afx_msg void OnBnClickedBtnStartWatch();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnIpnFieldchangedIpaddressServ(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnEnChangeEditPort();
    afx_msg LRESULT OnSendPackAck(WPARAM wParam, LPARAM lParam);
};
