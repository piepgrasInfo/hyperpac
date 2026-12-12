#include "engine/shaders.h"
#include "engine/hcTools.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

// a GLSL file's lines, each after a newline; false when the file cannot be opened
bool readSource(const std::string &path, std::string &source)
{
    std::ifstream stream(path, std::ios::in);
    if(!stream.is_open())
    {
        PRINTERR("'" + path + "' could not be opened");
        return false;
    }
    std::string line;
    while(std::getline(stream, line))
        source += "\n" + line;
    return true;
}

// a shader's or a program's info log, read through the matching pair of GL getters; empty when there is none
template<class GetParameter, class GetLog>
std::string infoLog(GLuint object, GetParameter getParameter, GetLog getLog)
{
    GLint length = 0;
    getParameter(object, GL_INFO_LOG_LENGTH, &length);
    if(length <= 0)
        return "";
    std::vector<char> log(static_cast<size_t>(length) + 1);
    getLog(object, length, nullptr, log.data());
    return log.data();
}

// compiles a shader from its source; GL's log, when there is one, is reported. False when it does not compile
bool compile(GLuint shader, const std::string &source, const std::string &path)
{
    std::cout << "Compiling shader: " << path << "\n";
    const char *text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    const std::string log = infoLog(shader, glGetShaderiv, glGetShaderInfoLog);
    if(!log.empty())
        PRINTERR("'" + path + "': " + log);
    return status == GL_TRUE;
}

}	// namespace

GLuint LoadShaders(const std::string &vertex_file_path, const std::string &fragment_file_path)
{
    const GLuint vertexShader   = glCreateShader(GL_VERTEX_SHADER);
    const GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    const auto deleteShaders    = [&]() { glDeleteShader(vertexShader); glDeleteShader(fragmentShader); };

    std::string vertexSource, fragmentSource;
    if(!readSource(vertex_file_path, vertexSource) || !readSource(fragment_file_path, fragmentSource)
       || !compile(vertexShader, vertexSource, vertex_file_path) || !compile(fragmentShader, fragmentSource, fragment_file_path))
    {
        deleteShaders();
        return 0;
    }

    std::cout << "Linking program ";
    const GLuint program = glCreateProgram();
    std::cout << "(ProgramID: " << program << ")\n";
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint status = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    const std::string log = infoLog(program, glGetProgramiv, glGetProgramInfoLog);
    if(!log.empty())
        PRINTERR("linking '" + vertex_file_path + "' and '" + fragment_file_path + "': " + log);

    deleteShaders();					// the program keeps them while it lives
    if(status != GL_TRUE)
    {
        glDeleteProgram(program);
        return 0;
    }
    return program;
}
