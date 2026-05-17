#pragma once
#include <string>

// UDP Hole Punching module (server-side)
// Workflow:
//  1. Register with relay server
//  2. Relay records our public IP:Port
//  3. Periodic heartbeat to relay
//  4. Relay sends punch request when client connects
//  5. Punch to client's public address
//  6. Check for direct UDP packets from client
//  7. If direct packet received, connection established

class CUdpHolePunch
{
public:
    CUdpHolePunch();
    ~CUdpHolePunch();

    bool Init(const std::string& serverId,
              const std::string& rendezvousIp,
              int rendezvousPort,
              int tcpPort);
    void Shutdown();
    void Tick();
    bool IsConnected() const { return m_connected; }
    int RecvFrom(char* buffer, int nSize,
                 std::string& outFromIp, int& outFromPort);
    int SendTo(const char* data, int nSize);

private:
    bool SendToServer(const char* data, int nSize);
    int RecvFromServer(char* buffer, int nSize);
    bool DoRegister();
    bool DoHeartbeat();
    bool PunchTo(const std::string& ip, int port);
    void OnPunchRequest(const std::string& json);

private:
    SOCKET m_sock;
    SOCKET m_udpSock;
    std::string m_serverId;
    std::string m_relayIp;
    int m_relayPort;
    int m_tcpPort;
    bool m_registered;
    bool m_connected;
    time_t m_lastHeartbeat;
    time_t m_lastPunch;
    sockaddr_in m_serverAddr;
    sockaddr_in m_peerAddr;
    std::string m_peerIp;
    int m_peerPort;
    int m_relayDataPort;
    bool m_initOk;
};
