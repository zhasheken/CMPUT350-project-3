#ifndef SHADERMANAGER_H
#define SHADERMANAGER_H

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

class ShaderManager {
public:
	ShaderManager() = default;
	~ShaderManager() = default;
	ShaderManager(const ShaderManager &) = delete;
	ShaderManager &operator=(const ShaderManager &) = delete;
	void RegisterShader(const std::string &shaderPath, const std::string &shaderName);
	sf::Shader *GetShader(const std::string &shaderName);
private:
	std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine

#endif  // SHADERMANAGER_H
