#pragma once
#include <string>

// Inference engine: runs Python script via subprocess for PyG model inference
class InferenceEngine
{
public:
    InferenceEngine();
    ~InferenceEngine();
    bool Init(const std::string& modelDir);
    bool RunFromFile(const std::string& inputJson, std::string& outJson);

private:
    std::string m_pythonPath;
    std::string m_scriptPath;
};
