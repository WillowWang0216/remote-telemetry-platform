// RemoteCtrl: Remote Control Server
// Default (LAN): TCP IOCP async I/O
// UDP punch-through: NAT traversal for cross-LAN control

#include "pch.h"
#include "framework.h"
#include "RemoteCtrl.h"
#include "Command.h"
#include "LabTool.h"
#include "CUdpHolePunch.h"
#include <conio.h>
#include "LabQueue.h"
#include <MSWSock.h>
#include "LabServer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CWinApp theApp;
using namespace std;

#define RENDEZVOUS_IP   "127.0.0.1"
#define RENDEZVOUS_PORT 9528
#define SERVER_TCP_PORT 9527

static std::string GetServerId()
{
    char name[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD size = sizeof(name);
    if (GetComputerNameA(name, &size)) {
        return std::string(name);
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "server_%d", GetCurrentProcessId());
    return std::string(buf);
}

void UdpServer_Main(const std::string& serverId,
                    const std::string& relayIp,
                    int relayPort)
{
    CUdpHolePunch holePunch;

    if (!holePunch.Init(serverId, relayIp, relayPort, SERVER_TCP_PORT)) {
        printf("UDP punch init failed!\n");
        printf("Check relay server: %s:%d\n", relayIp.c_str(), relayPort);
        return;
    }

    printf("============================================\n");
    printf("  UDP Punch-through mode\n");
    printf("============================================\n");
    printf("  Server ID:    %s\n", serverId.c_str());
    printf("  Relay:        %s:%d\n", relayIp.c_str(), relayPort);
    printf("  Local TCP:    %d\n", SERVER_TCP_PORT);
    printf("--------------------------------------------\n");
    printf("  Waiting for client...\n");
    printf("============================================\n");

    while (true) {
        holePunch.Tick();
        if (holePunch.IsConnected()) {
            char buf[4096];
            std::string fromIp;
            int fromPort;
            int len = holePunch.RecvFrom(buf, sizeof(buf), fromIp, fromPort);
            if (len > 0) {
                printf("[UDP] Direct data %d bytes from %s:%d\n",
                    len, fromIp.c_str(), fromPort);
            }
        }
        Sleep(100);
    }

    holePunch.Shutdown();
}

void TcpServer_Main()
{
    LabServer server;

    if (!server.StartService()) {
        printf("IOCP server start failed\n");
        return;
    }

    printf("============================================\n");
    printf("  TCP IOCP mode (LAN)\n");
    printf("============================================\n");
    printf("  Listening port: %d\n", SERVER_TCP_PORT);
    printf("--------------------------------------------\n");
    printf("  Waiting for client...\n");
    printf("============================================\n");

    printf("Press Enter to stop...\n");
    getchar();
}

int main(int argc, char* argv[])
{
    if (!CLabTool::Init()) return 1;

    bool udpMode = false;
    std::string relayIp = RENDEZVOUS_IP;
    int relayPort = RENDEZVOUS_PORT;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--udp") == 0 || strcmp(argv[i], "-u") == 0) {
            udpMode = true;
        }
        else if (strcmp(argv[i], "--relay") == 0 && i + 1 < argc) {
            relayIp = argv[++i];
        }
        else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            relayPort = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: RemoteCtrl.exe [options]\n"
                   "\n"
                   "Options:\n"
                   "  --udp              Enable UDP punch-through (cross-LAN)\n"
                   "  --relay <IP>       Relay server IP (default %s)\n"
                   "  --port <port>      Relay server port (default %d)\n"
                   "  --help, -h         Show this help\n"
                   "\n"
                   "Examples:\n"
                   "  RemoteCtrl.exe                  # TCP LAN mode\n"
                   "  RemoteCtrl.exe --udp            # UDP punch-through\n"
                   "  RemoteCtrl.exe --udp --relay 1.2.3.4\n",
                RENDEZVOUS_IP, RENDEZVOUS_PORT);
            return 0;
        }
    }

    if (udpMode) {
        std::string serverId = GetServerId();
        UdpServer_Main(serverId, relayIp, relayPort);
    }
    else {
        TcpServer_Main();
    }

    return 0;
}
