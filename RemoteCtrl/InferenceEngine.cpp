#include "InferenceEngine.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>

InferenceEngine::InferenceEngine()
{
}

InferenceEngine::~InferenceEngine()
{
}

bool InferenceEngine::Init(const std::string& modelDir)
{
    const char* pythonEnv = std::getenv("PYTHON_PATH");
    if (pythonEnv && strlen(pythonEnv) > 0) {
        m_pythonPath = pythonEnv;
    } else {
        const char* candidates[] = {
            "python",
            "python3",
            "C:\\Python39\\python.exe",
            "C:\\Python310\\python.exe",
            "C:\\Python311\\python.exe",
            "C:\\Python312\\python.exe"
        };
        for (auto& cand : candidates) {
            if (GetFileAttributesA(cand) != INVALID_FILE_ATTRIBUTES) {
                m_pythonPath = cand;
                break;
            }
        }
        if (m_pythonPath.empty()) {
            OutputDebugStringA("[InferenceEngine] python.exe not found, set PYTHON_PATH env\n");
            return false;
        }
    }

    if (!modelDir.empty()) {
        m_scriptPath = modelDir;
        if (m_scriptPath.back() != '\\' && m_scriptPath.back() != '/') {
            m_scriptPath += "\\";
        }
        m_scriptPath += "infer.py";
    } else {
        char exePath[MAX_PATH] = { 0 };
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string baseDir = exePath;
        size_t pos = baseDir.find_last_of("\\/");
        if (pos != std::string::npos) {
            baseDir = baseDir.substr(0, pos);
        }
        m_scriptPath = baseDir + "\\RMolBind\\infer.py";
    }

    if (GetFileAttributesA(m_scriptPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        OutputDebugStringA("[InferenceEngine] infer.py not found: ");
        OutputDebugStringA(m_scriptPath.c_str());
        OutputDebugStringA("\n");
        return false;
    }

    OutputDebugStringA("[InferenceEngine] Init OK: ");
    OutputDebugStringA(m_pythonPath.c_str());
    OutputDebugStringA(" ");
    OutputDebugStringA(m_scriptPath.c_str());
    OutputDebugStringA("\n");
    return true;
}

bool InferenceEngine::RunFromFile(const std::string& inputJson, std::string& outJson)
{
    if (m_pythonPath.empty() || m_scriptPath.empty()) {
        outJson = "{\"status\":\"error\",\"message\":\"Engine not initialized\"}";
        return false;
    }

    std::string cmd = "\"" + m_pythonPath + "\" \"" + m_scriptPath + "\" \"" + inputJson + "\"";

    OutputDebugStringA("[InferenceEngine] Running: ");
    OutputDebugStringA(cmd.c_str());
    OutputDebugStringA("\n");

    FILE* pipe = _popen(cmd.c_str(), "r");
    if (!pipe) {
        outJson = "{\"status\":\"error\",\"message\":\"Cannot start Python process\"}";
        return false;
    }

    char buffer[8192];
    std::string result;
    while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }

    int exitCode = _pclose(pipe);

    if (exitCode != 0) {
        OutputDebugStringA("[InferenceEngine] Python exit code: ");
        char codeBuf[32];
        snprintf(codeBuf, sizeof(codeBuf), "%d\n", exitCode);
        OutputDebugStringA(codeBuf);
        OutputDebugStringA(result.c_str());
        outJson = "{\"status\":\"error\",\"message\":\"Python inference failed, exit code " + std::to_string(exitCode) + "\"}";
        return false;
    }

    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }

    outJson = result;
    OutputDebugStringA("[InferenceEngine] Result: ");
    OutputDebugStringA(result.c_str());
    OutputDebugStringA("\n");
    return true;
}
