# 🌐 Remote Telemetry Platform

> Cross-Platform Remote Control & Data Telemetry System

---

## 📋 Overview

A complete **remote control + data inference platform** — server runs on the target host, client runs wherever you are.

```
┌──────────────────────────────────────────────────────────────┐
│                    Remote Telemetry Platform                   │
│  ┌───────────────────────┐      ┌───────────────────────┐  │
│  │   LabCtrl             │      │   Lab Client          │  │
│  │   (Server)            │◄────►│   (Controller)        │  │
│  │   🖥️ Controlled       │  TCP  │   🖱️ Controller       │  │
│  └───────────────────────┘      └───────────────────────┘  │
│           │                            │                    │
│     ┌────┴────┐              ┌───────┴───────┐            │
│     │ IOCP     │              │ MFC UI         │            │
│     │ Async I/O│              │ Dialog UI       │            │
│     └──────────┘              └────────────────┘            │
└──────────────────────────────────────────────────────────────┘
```

---

## 🏗️ Project Structure

```
remote-telemetry-platform/
│
├── 📂 RemoteCtrl/          🖥️ Server — MFC + TCP IOCP
│   ├── LabTool.h/cpp      🛠️ Utilities (permission, MFC init)
│   ├── LabThread.h         🧵 Thread wrapper
│   ├── LabServer.h/cpp     🌐 TCP IOCP server core
│   ├── LabQueue.h          📬 Async send queue
│   ├── ServerSocket.h/cpp   🔌 Sync socket wrapper
│   ├── Packet.h            📦 Binary protocol packet
│   ├── Command.h/cpp       ⚡ Command handler (cmds 1-9 + inference)
│   ├── LockDialog.h/cpp    🔒 Screen lock dialog
│   ├── CUdpHolePunch.h/cpp 🌪️ UDP hole punching (NAT traversal)
│   ├── InferenceEngine.h/cpp 🧠 Python inference engine
│   └── RemoteCtrl.cpp       🚪 Entry point
│
├── 📂 RemoteClient/         🖱️ Client — MFC dialog
│   ├── LabTool.h           🛠️ Utilities (image parsing)
│   ├── LabQueue.h          📬 Async queue
│   ├── ClientSocket.h/cpp   🔌 Client socket wrapper
│   ├── ClientController.h/cpp 🎮 Business controller
│   ├── CWatchDialog.h/cpp   📺 Screen monitoring window
│   ├── StatusDlg.h/cpp      📝 Status window
│   ├── RemoteClientDlg.h/cpp 🖼️ Main dialog (file browser)
│   └── RemoteClient.cpp      🚪 Entry point
│
└── 📂 RMolBind/            🧠 ML inference (PyG, Python)
    ├── dataset.py            PyG RNA-Ligand dataset
    ├── dataset_adapter.py    Dataset construction helper
    ├── models.py            GATv2Conv + Cross-Attention model
    ├── train.py             Training & evaluation logic
    ├── train_mlp.py         Full training entry point
    ├── utils.py             Focal loss & metrics
    ├── visualization.py      ROC/PR/CM plotting
    ├── inference_service.py  FastAPI inference service
    ├── infer.py             🔗 Called by C++ server
    ├── export_torchscript.py TorchScript export
    ├── export_wrapper.py     Generic export wrapper
    └── preprocess.py         Binary data preprocessing
```

---

## ⚙️ Core Features

### 🖥️ Server Commands

| Feature | Cmd | Description |
|---------|-----|-------------|
| 📂 List Drives | `1` | Enumerate system drive letters |
| 📁 Browse Directory | `2` | List files and subdirectories |
| ▶️ Run Program | `3` | Execute a file on host |
| ⬇️ Download File | `4` | Pull file from host to client |
| 🖱️ Mouse Control | `5` | Remote mouse simulation |
| 🖼️ Screenshot | `6` | Capture screen (PNG compressed) |
| 🔒 Lock Machine | `7` | Fullscreen overlay + block TaskMgr |
| 🔓 Unlock Machine | `8` | Press A to unlock |
| 🗑️ Delete File | `9` | Delete file on host |
| 🧠 Inference Upload | `1004` | Upload inference input JSON |
| ⚡ Run Inference | `1002` | Call Python inference script |
| 🔗 Heartbeat | `1981` | Keep-alive ping |

### 🖱️ Client Features

| Feature | Description |
|---------|-------------|
| 🌐 Connection | Connect via IP and port |
| 📂 File Browser | Tree view + file list |
| 📥 File Download | Right-click → Download |
| 📺 Screen Monitor | Live desktop view + mouse control |
| 🔒 Machine Lock | Lock / unlock the host |

---

## 🔬 Technical Architecture

### 🌐 Network Communication

```
┌──────────────────────────────────────────────────────────────┐
│                    Communication Modes                        │
├──────────────────────────────────────────────────────────────┤
│                                                              │
│  🏠  LAN Mode (default)                                     │
│  └── TCP IOCP ── High-performance async I/O ── Scalable      │
│                                                              │
│  🌍  Cross-NAT Mode                                          │
│  └── UDP Hole Punching ── NAT Traversal ── Relay coordination │
│                                                              │
└──────────────────────────────────────────────────────────────┘
```

### 📦 Protocol Design

```
┌────────┬────────┬────────┬─────────────────┬────────┐
│  HEAD  │ LENGTH │  CMD   │      DATA       │  SUM   │
│  0xFEFF│ 4 bytes│ 2 bytes│   Variable      │ 2 bytes│
└────────┴────────┴────────┴─────────────────┴────────┘
```

- **HEAD**: Fixed magic `0xFEFF`
- **LENGTH**: Bytes from CMD to SUM
- **CMD**: Command ID (1-9, 1001-1004, 1981)
- **DATA**: Payload
- **SUM**: Checksum (sum of DATA bytes)

### 🧵 Thread Model

```
┌────────────────────────────────────────────────────────────┐
│                 LabThreadPool (Thread Pool)                  │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐  │
│  │LabThread │  │LabThread │  │LabThread │  │LabThread │  │
│  │ Thread1  │  │ Thread2  │  │ Thread3  │  │ Thread4  │  │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬─────┘  │
│       └──────────────┼─────────────┼──────────────┘        │
│                      ▼                                     │
│             IOCP Completion Port                            │
│                      │                                     │
│       ┌──────────────┼──────────────┐                     │
│       ▼              ▼              ▼                     │
│   [Accept]       [Recv]         [Send]                   │
└────────────────────────────────────────────────────────────┘
```

---

## 🚀 Quick Start

### Launch Server

```bash
# Default TCP IOCP (LAN)
RemoteCtrl.exe

# UDP traversal mode (cross-NAT, needs relay)
RemoteCtrl.exe --udp --relay 192.168.1.100 --port 9528
```

### Launch Client

```bash
# Connects to 127.0.0.1:9527 by default
RemoteClient.exe
```

### 🔧 Port Config

| Port | Use | Default |
|------|-----|---------|
| TCP Server | Client connections | `9527` |
| UDP Relay | NAT traversal coordination | `9528` |

---

## 🧠 ML Inference

The server invokes a Python inference script via subprocess. The model is a PyG graph neural network (GATv2Conv + Cross-Attention) for RNA-ligand binding site prediction.

```
Host ── cmd 1004 ──► writes input JSON
Host ── cmd 1002 ──► calls infer.py
Host ── cmd 1003 ──► receives results
```

Inference script: `RMolBind/infer.py`

---

## 📊 Performance

| Metric | Value |
|--------|-------|
| ⚡ Max Connections | Thread pool size (default 4) |
| 📺 Screen FPS | ~10-20 FPS (network dependent) |
| 🔄 Mouse Latency | < 100ms (LAN) |
| 📦 Protocol Overhead | ~12 bytes/packet |
| 🗜️ Screen Compression | PNG (JPEG optional) |

---

## 🔐 Security

> ⚠️ For **learning/research** only — do not use for unauthorized remote control.

- No encryption by default; recommended for internal networks
- Use VPN or SSH tunnel for anything beyond LAN
- Screen transfer can be upgraded to E2E encryption

---

## 🛠️ Dev Environment

- **IDE**: Visual Studio 2022
- **Framework**: MFC (Microsoft Foundation Classes)
- **Language**: C++17
- **Deps**: Windows SDK, GdiPlus, WinSock2, Python 3.8+ (ML module)

---

## 📝 Rename Log

All `Edoyun*` → `Lab*` throughout the codebase:

| Before | After | What |
|--------|-------|------|
| `CEdoyunTool` | `CLabTool` | Utility class |
| `EdoyunThread` | `LabThread` | Thread wrapper |
| `EdoyunServer` | `LabServer` | IOCP server |
| `EdoyunClient` | `LabClient` | IOCP client |
| `CEdoyunQueue` | `CLabQueue` | Async queue |

---

## 📜 License

MIT License — free to use, modify, and distribute.

---

> 💡 If useful, drop a ⭐
>
> 🔗 Related: [RMolBind](RMolBind) — RNA-Ligand binding site prediction
