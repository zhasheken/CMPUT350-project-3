#include "ShaderManager.h"

#include <iostream>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    sf::Shader& shader = mShaders[shaderName];
    if (!shader.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        std::cerr << "Could not load shader " << shaderPath << "\n";
        mShaders.erase(shaderName);
    }
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    std::unordered_map<std::string, sf::Shader>::iterator found = mShaders.find(shaderName);
    if (found == mShaders.end()) {
        return nullptr;
    }

    // valid until manager is destroyed
    return &found->second;
}

}  // namespace ECSEngine
