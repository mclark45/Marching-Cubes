#pragma once
#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    void use() const;
    GLuint getID() const;

    // Uniform setters
    void setMat4(const std::string& name, const glm::mat4& matrix) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setFloat(const std::string& name, float value) const;

private:
    GLuint ID;
    GLuint compileShader(GLenum type, const std::string& source);
    std::string loadSource(const std::string& filePath);
    void checkCompileErrors(GLuint shader, const std::string& type);
};