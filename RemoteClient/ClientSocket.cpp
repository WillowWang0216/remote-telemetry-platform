#include "pch.h"
#include "ClientSocket.h"
#include "LabQueue.h"

CLabClient::CLabClient()
    :m_isbusy(false), m_flags(0), m_received(0),
    m_recv(new RECVOVERLAPPED()),
    m_send(new SENDOVERLAPPED()),
    m_vecSend(this,(SENDCALLBACK)& CLabClient::SendData)
{
    m_sock = WSASocket(PF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
    memset(&m_recv->m_overlapped, 0, sizeof(m_recv->m_overlapped));
    memset(&m_send->m_overlapped, 0, sizeof(m_send->m_overlapped));
}

CLabClient::operator LPOVERLAPPED() {
    return &m_recv->m_overlapped;
}

LPWSABUF CLabClient::RecvWSABuffer()
{
    return &m_recv->m_wsabuffer;
}

LPWSAOVERLAPPED CLabClient::RecvOverlapped()
{
    return &m_recv->m_overlapped;
}

LPWSABUF CLabClient::SendWSABuffer()
{
    return &m_send->m_wsabuffer;
}

LPWSAOVERLAPPED CLabClient::SendOverlapped()
{
    return &m_send->m_overlapped;
}

int CLabClient::SendData(std::vector<char>& data)
{
    if (m_vecSend.Size() > 0) {
        int ret = WSASend(m_sock, SendWSABuffer(), 1, &m_received, m_flags, &m_send->m_overlapped, NULL);
        if (ret != 0 && (WSAGetLastError() != WSA_IO_PENDING)) {
            return -1;
        }
    }
    return 0;
}

CClientSocket* CClientSocket::m_instance = NULL;
CClientSocket::CHelper CClientSocket::m_helper;

CClientSocket* pclient = CClientSocket::getInstance();

std::string GetErrInfo(int wsaErrCode)
{
    std::string ret;
    LPVOID lpMsgBuf = NULL;
    FormatMessage(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
        NULL,
        wsaErrCode,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR)&lpMsgBuf, 0, NULL);
    ret = (char*)lpMsgBuf;
    LocalFree(lpMsgBuf);
    return ret;
}

void Dump(BYTE* pData, size_t nSize)
{
    std::string strOut;
    for (size_t i = 0; i < nSize; i++)
    {
        char buf[8] = "";
        if (i > 0 && (i % 16 == 0)) strOut += "\n";
        snprintf(buf, sizeof(buf), "%02X ", pData[i] & 0xFF);
        strOut += buf;
    }
    strOut += "\n";
    OutputDebugStringA(strOut.c_str());
}
CClientSocket::CClientSocket(const CClientSocket& ss)
{
    m_hThread = INVALID_HANDLE_VALUE;
    m_bAutoClose = ss.m_bAutoClose;
    m_sock = ss.m_sock;
    m_nIP = ss.m_nIP;
    m_nPort = ss.m_nPort;
    std::map<UINT, CClientSocket::MSGFUNC>::const_iterator it = ss.m_mapFunc.begin();
    for (; it != ss.m_mapFunc.end(); it++) {
        m_mapFunc.insert(std::pair<UINT, MSGFUNC>(it->first, it->second));
    }
}
CClientSocket::CClientSocket():
    m_nIP(INADDR_ANY), m_nPort(0), m_sock(INVALID_SOCKET), m_bAutoClose(true), m_hThread(INVALID_HANDLE_VALUE)
{
    if (InitSockEnv() == FALSE) {
        MessageBox(NULL, _T("Cannot init socket. Check settings."), _T("Init error"), MB_OK | MB_ICONERROR);
        exit(0);
    }
    m_eventInvoke = CreateEvent(NULL, TRUE, FALSE, NULL);
    m_hThread = (HANDLE)_beginthreadex(NULL, 0, &CClientSocket::threadEntry, this, 0, &m_nThreadID);
    if (WaitForSingleObject(m_eventInvoke, 100) == WAIT_TIMEOUT) {
        TRACE("Message thread init timeout!\r\n");
    }
    CloseHandle(m_eventInvoke);
    m_buffer.resize(BUFFER_SIZE);
    memset(m_buffer.data(), 0, BUFFER_SIZE);
    struct {
        UINT message;
        MSGFUNC func;
    }funcs[] = {
        {WM_SEND_PACK,&CClientSocket::SendPack},
        {0,NULL}
    };
    for (int i = 0; funcs[i].message != 0; i++) {
        if (m_mapFunc.insert(std::pair<UINT, MSGFUNC>(funcs[i].message, funcs[i].func)).second == false) {
            TRACE("Insert failed: msg=%d func:%08X idx:%d\r\n", funcs[i].message, funcs[i].func, i);
        }
    }
}
bool CClientSocket::InitSocket()
{
    if (m_sock != INVALID_SOCKET)CloseSocket();
    m_sock = socket(PF_INET, SOCK_STREAM, 0);
    if (m_sock == -1) return false;
    sockaddr_in serv_adr;
    memset(&serv_adr, 0, sizeof(serv_adr));
    serv_adr.sin_family = AF_INET;
    TRACE("addr %08X nIP %08X\r\n", inet_addr("127.0.0.1"), m_nIP);
    serv_adr.sin_addr.s_addr = htonl(m_nIP);
    serv_adr.sin_port = htons(m_nPort);
    if (serv_adr.sin_addr.s_addr == INADDR_NONE) {
        AfxMessageBox("Invalid IP address.");
        return false;
    }
    int ret = connect(m_sock, (sockaddr*)&serv_adr, sizeof(serv_adr));
    if (ret == -1) {
        AfxMessageBox("Connection failed.");
        TRACE("Connect failed: %d %s\r\n", WSAGetLastError(), GetErrInfo(WSAGetLastError()).c_str());
        return false;
    }
    TRACE("socket init done!\r\n");
    return true;
}

bool CClientSocket::SendPacket(HWND hWnd, const CPacket& pack, bool isAutoClosed,WPARAM wParam)
{
    UINT nMode = isAutoClosed ? CSM_AUTOCLOSE : 0;
    std::string strOut;
    pack.Data(strOut);
    PACKET_DATA* pData = new PACKET_DATA(strOut.c_str(), strOut.size(), nMode, wParam);
    bool ret = PostThreadMessage(m_nThreadID, WM_SEND_PACK, (WPARAM)pData, (LPARAM)hWnd);
    if (ret == false) {
        delete pData;
    }
    return ret;
}

bool CClientSocket::SendUpload(HWND hWnd, const std::string& filePath, bool isAutoClosed, WPARAM wParam)
{
    FILE* fp = NULL;
    errno_t err = fopen_s(&fp, filePath.c_str(), "rb");
    if (err != 0 || fp == NULL) return false;
    fseek(fp, 0, SEEK_END);
    size_t fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    std::vector<char> jsonData(fsize + 1);
    size_t r = fread(jsonData.data(), 1, fsize, fp);
    fclose(fp);
    if (r != fsize) return false;
    jsonData[fsize] = '\0';

    CPacket pack(1004, (BYTE*)jsonData.data(), (int)fsize);
    return SendPacket(hWnd, pack, isAutoClosed, wParam);
}

bool CClientSocket::SendStartInfer(HWND hWnd, const std::string& taskInfo, bool isAutoClosed, WPARAM wParam)
{
    CPacket pack(1002, (BYTE*)taskInfo.c_str(), taskInfo.size());
    return SendPacket(hWnd, pack, isAutoClosed, wParam);
}
unsigned CClientSocket::threadEntry(void* arg)
{
    CClientSocket* thiz = (CClientSocket*)arg;
    thiz->threadFunc2();
    _endthreadex(0);
    return 0;
}

void CClientSocket::threadFunc2()
{
    SetEvent(m_eventInvoke);
    MSG msg;
    while (::GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (m_mapFunc.find(msg.message) != m_mapFunc.end()) {
            (this->*m_mapFunc[msg.message])(msg.message, msg.wParam, msg.lParam);
        }
    }
}

bool CClientSocket::Send(const CPacket& pack)
{
    TRACE("m_sock = %d\r\n", m_sock);
    if (m_sock == -1) return false;
    std::string strOut;
    pack.Data(strOut);
    return send(m_sock, strOut.c_str(), strOut.size(), 0) > 0;
}

void CClientSocket::SendPack(UINT nMsg, WPARAM wParam, LPARAM lParam)
{
    PACKET_DATA data = *(PACKET_DATA*)wParam;
    delete (PACKET_DATA*)wParam;
    HWND hWnd = (HWND)lParam;
    size_t nTemp = data.strData.size();
    CPacket current((BYTE*)data.strData.c_str(), nTemp);
    if (InitSocket() == true) {
        int ret = send(m_sock, (char*)data.strData.c_str(),(int)data.strData.size(), 0);
        if (ret > 0) {
            size_t index = 0;
            std::string strBuffer;
            strBuffer.resize(BUFFER_SIZE);
            char* pBuffer = (char*)strBuffer.c_str();
            while (m_sock != INVALID_SOCKET) {
                int length = recv(m_sock, pBuffer + index, BUFFER_SIZE - index, 0);
                if (length > 0 || (index > 0)) {
                    index += (size_t)length;
                    size_t nLen = index;
                    CPacket pack((BYTE*)pBuffer, nLen);
                    if (nLen > 0) {
                        TRACE("ack pack %d to hWnd %08X %d %d\r\n", pack.sCmd, hWnd, index, nLen);
                        ::SendMessage(hWnd, WM_SEND_PACK_ACK, (WPARAM)new CPacket(pack), data.wParam);
                        if (data.nMode & CSM_AUTOCLOSE) {
                            CloseSocket();
                            return;
                        }
                        index -= nLen;
                        memmove(pBuffer, pBuffer +nLen ,index);
                    }
                }
                else {
                    TRACE("recv failed length %d index %d cmd %d\r\n",length, index, current.sCmd);
                    CloseSocket();
                    ::SendMessage(hWnd, WM_SEND_PACK_ACK, (WPARAM)new CPacket(current.sCmd,NULL,0), 1);
                }
            }
        }
        else {
            CloseSocket();
            ::SendMessage(hWnd, WM_SEND_PACK_ACK, NULL, -1);
        }
    }
    else {
        ::SendMessage(hWnd, WM_SEND_PACK_ACK, NULL, -2);
    }
}
