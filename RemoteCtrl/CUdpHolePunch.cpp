#include "pch.h"
#include "CUdpHolePunch.h"
#include <time.h>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

#define HEARTBEAT_INTERVAL 10
#define PUNCH_RETRY_INTERVAL 3

CUdpHolePunch::CUdpHolePunch()
    : m_sock(INVALID_SOCKET)
    , m_udpSock(INVALID_SOCKET)
    , m_registered(false)
    , m_connected(false)
    , m_lastHeartbeat(0)
    , m_lastPunch(0)
    , m_tcpPort(9527)
    , m_relayPort(9528)
    , m_relayDataPort(9529)
    , m_initOk(false)
{
    memset(&m_serverAddr, 0, sizeof(m_serverAddr));
    memset(&m_peerAddr, 0, sizeof(m_peerAddr));
}

CUdpHolePunch::~CUdpHolePunch()
{
    Shutdown();
}

bool CUdpHolePunch::Init(const std::string& serverId,
                          const std::string& relayIp,
                          int relayPort,
                          int tcpPort)
{
    if (m_initOk) return true;

    m_serverId = serverId;
    m_relayIp = relayIp;
    m_relayPort = relayPort;
    m_tcpPort = tcpPort;

    m_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_sock == INVALID_SOCKET) {
        OutputDebugStringA("[UDP] socket create failed\n");
        return false;
    }

    m_udpSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_udpSock == INVALID_SOCKET) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
        OutputDebugStringA("[UDP] direct socket create failed\n");
        return false;
    }

    sockaddr_in bindAddr = {0};
    bindAddr.sin_family = AF_INET;
    bindAddr.sin_port = htons(0);
    bindAddr.sin_addr.s_addr = INADDR_ANY;
    bind(m_udpSock, (sockaddr*)&bindAddr, sizeof(bindAddr));

    m_serverAddr.sin_family = AF_INET;
    m_serverAddr.sin_port = htons((u_short)m_relayPort);
    m_serverAddr.sin_addr.s_addr = inet_addr(m_relayIp.c_str());
    if (m_serverAddr.sin_addr.s_addr == INADDR_NONE) {
        OutputDebugStringA("[UDP] invalid relay IP\n");
        return false;
    }

    if (!DoRegister()) {
        OutputDebugStringA("[UDP] register failed\n");
        return false;
    }

    m_initOk = true;
    OutputDebugStringA("[UDP] module init OK\n");
    return true;
}

void CUdpHolePunch::Shutdown()
{
    if (!m_initOk) return;

    if (m_registered) {
        char buf[512];
        snprintf(buf, sizeof(buf),
            "{\"type\":\"unregister\",\"server_id\":\"%s\"}", m_serverId.c_str());
        SendToServer(buf, (int)strlen(buf));
    }

    if (m_sock != INVALID_SOCKET) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
    }
    if (m_udpSock != INVALID_SOCKET) {
        closesocket(m_udpSock);
        m_udpSock = INVALID_SOCKET;
    }

    m_initOk = false;
    m_registered = false;
    m_connected = false;
}

bool CUdpHolePunch::DoRegister()
{
    char buf[512];
    snprintf(buf, sizeof(buf),
        "{\"type\":\"register\",\"server_id\":\"%s\",\"tcp_port\":%d}",
        m_serverId.c_str(), m_tcpPort);

    if (!SendToServer(buf, (int)strlen(buf))) return false;

    char resp[1024];
    for (int i = 0; i < 20; i++) {
        Sleep(100);
        int len = RecvFromServer(resp, sizeof(resp) - 1);
        if (len > 0) {
            resp[len] = '\0';
            if (strstr(resp, "\"code\":0") != nullptr ||
                strstr(resp, "\"code\": 0") != nullptr) {
                m_registered = true;
                OutputDebugStringA("[UDP] registered\n");
                return true;
            }
        }
    }
    return false;
}

bool CUdpHolePunch::DoHeartbeat()
{
    char buf[512];
    snprintf(buf, sizeof(buf),
        "{\"type\":\"heartbeat\",\"server_id\":\"%s\"}", m_serverId.c_str());
    return SendToServer(buf, (int)strlen(buf));
}

bool CUdpHolePunch::PunchTo(const std::string& ip, int port)
{
    sockaddr_in peerAddr = {0};
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons((u_short)port);
    peerAddr.sin_addr.s_addr = inet_addr(ip.c_str());
    if (peerAddr.sin_addr.s_addr == INADDR_NONE) return false;

    m_peerIp = ip;
    m_peerPort = port;
    memcpy(&m_peerAddr, &peerAddr, sizeof(peerAddr));

    char punchMsg[64];
    snprintf(punchMsg, sizeof(punchMsg),
        "PUNCH_%s_%d", m_serverId.c_str(), GetTickCount());
    int sent = sendto(m_udpSock, punchMsg, (int)strlen(punchMsg), 0,
        (sockaddr*)&peerAddr, sizeof(peerAddr));

    OutputDebugStringA("[UDP] punch to ");
    OutputDebugStringA(ip.c_str());
    OutputDebugStringA(":");
    char portStr[16];
    snprintf(portStr, sizeof(portStr), "%d\n", port);
    OutputDebugStringA(portStr);

    return sent > 0;
}

void CUdpHolePunch::OnPunchRequest(const std::string& json)
{
    std::string clientIp;
    int clientPort = 0;

    size_t ipPos = json.find("\"client_ip\"");
    if (ipPos != std::string::npos) {
        size_t colon = json.find(':', ipPos);
        size_t start = json.find('"', colon);
        size_t end = json.find('"', start + 1);
        if (start != std::string::npos && end != std::string::npos) {
            clientIp = json.substr(start + 1, end - start - 1);
        }
    }

    size_t portPos = json.find("\"client_port\"");
    if (portPos != std::string::npos) {
        size_t colon = json.find(':', portPos);
        if (colon != std::string::npos) {
            clientPort = atoi(json.c_str() + colon + 1);
        }
    }

    size_t relayPos = json.find("\"relay_port\"");
    if (relayPos != std::string::npos) {
        size_t colon = json.find(':', relayPos);
        if (colon != std::string::npos) {
            m_relayDataPort = atoi(json.c_str() + colon + 1);
        }
    }

    if (clientIp.empty() || clientPort == 0) return;

    PunchTo(clientIp, clientPort);

    char ack[256];
    snprintf(ack, sizeof(ack),
        "{\"type\":\"punch_ack\",\"server_id\":\"%s\"}", m_serverId.c_str());
    SendToServer(ack, (int)strlen(ack));
}

void CUdpHolePunch::Tick()
{
    if (!m_initOk) return;

    time_t now = time(nullptr);

    char buffer[2048];
    int len = RecvFromServer(buffer, sizeof(buffer) - 1);
    if (len > 0) {
        buffer[len] = '\0';
        std::string msg(buffer);
        if (msg.find("\"type\":\"punch\"") != std::string::npos) {
            OnPunchRequest(msg);
        }
    }

    char directBuf[4096];
    sockaddr_in fromAddr = {0};
    int fromLen = sizeof(fromAddr);
    int directLen = recvfrom(m_udpSock, directBuf, sizeof(directBuf) - 1, 0,
        (sockaddr*)&fromAddr, &fromLen);

    if (directLen > 0 && !m_connected) {
        char fromIp[64];
        inet_ntop(AF_INET, &fromAddr.sin_addr, fromIp, sizeof(fromIp));
        int fromPort = ntohs(fromAddr.sin_port);

        char relayIpStr[64];
        inet_ntop(AF_INET, &m_serverAddr.sin_addr, relayIpStr, sizeof(relayIpStr));

        if (strcmp(fromIp, relayIpStr) != 0 || fromPort != m_relayDataPort) {
            OutputDebugStringA("[UDP] direct packet received, connection established\n");
            memcpy(&m_peerAddr, &fromAddr, sizeof(m_peerAddr));
            m_peerIp = fromIp;
            m_peerPort = fromPort;
            m_connected = true;
        }
    }

    if (m_registered && (now - m_lastHeartbeat) >= HEARTBEAT_INTERVAL) {
        DoHeartbeat();
        m_lastHeartbeat = now;
    }

    if (!m_connected && !m_peerIp.empty() && m_peerPort > 0) {
        if ((now - m_lastPunch) >= PUNCH_RETRY_INTERVAL) {
            PunchTo(m_peerIp, m_peerPort);
            m_lastPunch = now;
        }
    }
}

int CUdpHolePunch::SendTo(const char* data, int nSize)
{
    if (!m_connected || m_udpSock == INVALID_SOCKET) return -1;
    return sendto(m_udpSock, data, nSize, 0,
        (sockaddr*)&m_peerAddr, sizeof(m_peerAddr));
}

int CUdpHolePunch::RecvFrom(char* buffer, int nSize,
                             std::string& outFromIp, int& outFromPort)
{
    if (!m_connected || m_udpSock == INVALID_SOCKET) return -1;

    sockaddr_in fromAddr = {0};
    int fromLen = sizeof(fromAddr);
    int ret = recvfrom(m_udpSock, buffer, nSize, 0,
        (sockaddr*)&fromAddr, &fromLen);

    if (ret > 0) {
        char ipStr[64];
        inet_ntop(AF_INET, &fromAddr.sin_addr, ipStr, sizeof(ipStr));
        outFromIp = ipStr;
        outFromPort = ntohs(fromAddr.sin_port);
    }
    return ret;
}

bool CUdpHolePunch::SendToServer(const char* data, int nSize)
{
    if (m_sock == INVALID_SOCKET) return false;
    return sendto(m_sock, data, nSize, 0,
        (sockaddr*)&m_serverAddr, sizeof(m_serverAddr)) == nSize;
}

int CUdpHolePunch::RecvFromServer(char* buffer, int nSize)
{
    if (m_sock == INVALID_SOCKET) return -1;
    sockaddr_in from = {0};
    int fromLen = sizeof(from);
    return recvfrom(m_sock, buffer, nSize, 0, (sockaddr*)&from, &fromLen);
}
