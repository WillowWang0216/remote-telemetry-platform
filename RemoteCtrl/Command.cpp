#include "pch.h"
#include "Command.h"
#include "InferenceEngine.h"
#include <Windows.h>

CCommand::CCommand() : threadid(0)
{
    struct {
        int nCmd;
        CMDFUNC func;
    }data[] = {
        {1,&CCommand::MakerDriverInfo},
        {2,&CCommand::MakeDirectorInfo},
        {3,&CCommand::RunFile},
        {4,&CCommand::DownloadFile},
        {5,&CCommand::MouseEvent},
        {6,&CCommand::SendScreen},
        {7,&CCommand::LockMachine},
        {8,&CCommand::UnlockMachine},
        {9,&CCommand::DeleteLocalFile},
        {1001,&CCommand::UploadSample},
        {1002,&CCommand::StartInfer},
        {1003,&CCommand::InferResult},
        {1004,&CCommand::UploadInit},
        {1981,&CCommand::TestConnect},
        {-1,NULL}
    };
    for (int i = 0; data[i].nCmd != -1; i++) {
        m_mapFunction.insert(std::pair<int, CMDFUNC>(data[i].nCmd, data[i].func));
    }
}

CCommand::~CCommand()
{
}

int CCommand::ExcuteCommand(int nCmd, std::list<CPacket>& lstPacket, CPacket& inPacket)
{
    std::map<int, CMDFUNC>::iterator it = m_mapFunction.find(nCmd);
    if (it == m_mapFunction.end()) {
        return -1;
    }
    return (this->*it->second)(lstPacket, inPacket);
}

int CCommand::UploadSample(std::list<CPacket>& lstPacket, CPacket& inPacket)
{
    lstPacket.push_back(CPacket(1001, (BYTE*)"OK", 2));
    return 0;
}

int CCommand::UploadInit(std::list<CPacket>& lstPacket, CPacket& inPacket)
{
    std::string jsonData = inPacket.strData;
    if (jsonData.empty()) {
        lstPacket.push_back(CPacket(1004, (BYTE*)"ERR_EMPTY", 8));
        return -1;
    }
    SYSTEMTIME st = { 0 };
    GetLocalTime(&st);
    char szName[MAX_PATH] = { 0 };
    snprintf(szName, sizeof(szName), "inference_input_%04d%02d%02d%02d%02d%02d.json",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    FILE* fp = NULL;
    errno_t err = fopen_s(&fp, szName, "wb");
    if (err == 0 && fp) {
        fwrite(jsonData.c_str(), 1, jsonData.size(), fp);
        fclose(fp);
        FILE* fname_fp = NULL;
        fopen_s(&fname_fp, "latest_infer_input.txt", "w");
        if (fname_fp) {
            fprintf(fname_fp, "%s", szName);
            fclose(fname_fp);
        }
        lstPacket.push_back(CPacket(1004, (BYTE*)"OK", 2));
        return 0;
    }
    lstPacket.push_back(CPacket(1004, (BYTE*)"ERR_WRITE", 9));
    return -1;
}

int CCommand::StartInfer(std::list<CPacket>& lstPacket, CPacket& inPacket)
{
    std::string inputPath = "inference_input_latest.json";
    FILE* fpath = NULL;
    if (fopen_s(&fpath, "latest_infer_input.txt", "r") == 0 && fpath) {
        char buf[MAX_PATH] = { 0 };
        if (fgets(buf, sizeof(buf), fpath)) {
            size_t len = strlen(buf);
            while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
                buf[--len] = '\0';
            }
            if (len > 0) inputPath = buf;
        }
        fclose(fpath);
    }

    if (GetFileAttributesA(inputPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        lstPacket.push_back(CPacket(1003, (BYTE*)R"({"status":"error","message":"Input file not found"})", 42));
        return -1;
    }

    static InferenceEngine g_engine;
    static bool g_inited = false;
    if (!g_inited) {
        char exePath[MAX_PATH] = { 0 };
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string baseDir = exePath;
        size_t pos = baseDir.find_last_of("\\/");
        if (pos != std::string::npos) baseDir = baseDir.substr(0, pos);
        std::string modelDir = baseDir + "\\RMolBind";
        g_inited = g_engine.Init(modelDir);
        if (!g_inited) {
            lstPacket.push_back(CPacket(1003, (BYTE*)R"({"status":"error","message":"Engine init failed"})", 35));
            return -2;
        }
    }

    std::string outJson;
    bool ok = g_engine.RunFromFile(inputPath, outJson);

    if (!ok || outJson.empty()) {
        lstPacket.push_back(CPacket(1003, (BYTE*)R"({"status":"error","message":"Inference failed"})", 33));
        return -3;
    }

    lstPacket.push_back(CPacket(1003, (BYTE*)outJson.c_str(), (int)outJson.size()));
    DeleteFileA(inputPath.c_str());
    DeleteFileA("latest_infer_input.txt");

    return 0;
}

int CCommand::InferResult(std::list<CPacket>& lstPacket, CPacket& inPacket)
{
    lstPacket.push_back(CPacket(1003, (BYTE*)R"({"status":"ok","note":"Result already returned in 1002 response"})", 49));
    return 0;
}
