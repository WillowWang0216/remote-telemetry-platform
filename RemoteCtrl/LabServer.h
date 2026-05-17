#pragma once
#include "pch.h"
#include "LabTool.h"
#include "Packet.h"
#include <map>

enum EdoyunOperator { EAccept, ERecv, ESend, EError };

class LabThread;
class LabThreadPool;
class LabClient;

class EdoyunOverlapped
{
public:
    OVERLAPPED m_overlapped;
    EdoyunOperator m_operator;
    LabThread* m_worker;
    LabThreadPool* m_pool;
    LabServer* m_server;
};

class LabServer;

typedef EdoyunOverlapped ACCEPTOVERLAPPED;
typedef EdoyunOverlapped RECVOVERLAPPED;
typedef EdoyunOverlapped SENDOVERLAPPED;
typedef EdoyunOverlapped ERROROVERLAPPED;
typedef EdoyunOverlapped* PCLIENT;

class LabClient
{
public:
    LabClient();
    void SetOverlapped(LabClient* ptr);
    operator LPOVERLAPPED();
    LPWSABUF RecvWSABuffer();
    LPWSAOVERLAPPED RecvOverlapped();
    LPWSABUF SendWSABuffer();
    LPWSAOVERLAPPED SendOverlapped();
    int Recv();
    int Send(void* buffer, size_t nSize);
    int SendData(std::vector<char>& data);
    sockaddr_in* GetLocalAddr() { return &m_laddr; }
    sockaddr_in* GetRemoteAddr() { return &m_raddr; }
    SOCKET m_sock;
    bool m_isbusy;
    DWORD m_flags;
    size_t m_used;
    DWORD m_received;
    std::vector<char> m_buffer;
    sockaddr_in m_laddr;
    sockaddr_in m_raddr;

    typedef int(LabClient::*SENDCALLBACK)(std::vector<char>&);
    typedef CLabQueue<std::vector<char>, LabClient, SENDCALLBACK> VEC_SEND;

    PCLIENT m_overlapped;
    PRECVOVERLAPPED m_recv;
    PSENDOVERLAPPED m_send;
    VEC_SEND m_vecSend;

    template<typename T> friend class CLabQueue;
};

class LabServer
{
public:
    LabServer() {
        m_sock = INVALID_SOCKET;
        m_hIOCP = INVALID_HANDLE_VALUE;
    }
    ~LabServer();
    bool StartService();
    bool NewAccept();
    void BindNewSocket(SOCKET s);
protected:
    void CreateSocket();
    int threadIocp();
private:
    SOCKET m_sock;
    HANDLE m_hIOCP;
    sockaddr_in m_addr;
    std::map<SOCKET, PCLIENT> m_client;
    LabThreadPool m_pool;
};
