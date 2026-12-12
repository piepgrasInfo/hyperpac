#include "engine/glDebug.h"

#include <cstdio>
#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

/*!	\brief a GLSL type: its GL enum and its name in GLSL, a row of printAllUniforms()'s table	*/
struct glsl_type_set {
  GLenum      type;     /*!< \brief the type's GL enum, as glGetActiveUniform() reports it	*/
  const char* name;     /*!< \brief its name in GLSL										*/
};

const glsl_type_set type_set [] = {
    {GL_INVALID_ENUM,                              "invalid"},
    {GL_FLOAT,                                     "float"},
    {GL_FLOAT_VEC2,                                "vec2"},
    {GL_FLOAT_VEC3,                                "vec3"},
    {GL_FLOAT_VEC4,                                "vec4"},
    {GL_DOUBLE,                                    "double"},
    {GL_INT,                                       "int"},
    {GL_INT_VEC2,                                  "ivec2"},
    {GL_INT_VEC3,                                  "ivec3"},
    {GL_INT_VEC4,                                  "ivec4"},
    {GL_UNSIGNED_INT,                              "unsigned int"},
    {GL_UNSIGNED_INT_VEC2,                         "uvec2"},
    {GL_UNSIGNED_INT_VEC3,                         "uvec3"},
    {GL_UNSIGNED_INT_VEC4,                         "uvec4"},
    {GL_BOOL,                                      "bool"},
    {GL_BOOL_VEC2,                                 "bvec2"},
    {GL_BOOL_VEC3,                                 "bvec3"},
    {GL_BOOL_VEC4,                                 "bvec4"},
    {GL_FLOAT_MAT2,                                "mat2"},
    {GL_FLOAT_MAT3,                                "mat3"},
    {GL_FLOAT_MAT4,                                "mat4"},
    {GL_FLOAT_MAT2x3,                              "mat2x3"},
    {GL_FLOAT_MAT2x4,                              "mat2x4"},
    {GL_FLOAT_MAT3x2,                              "mat3x2"},
    {GL_FLOAT_MAT3x4,                              "mat3x4"},
    {GL_FLOAT_MAT4x2,                              "mat4x2"},
    {GL_FLOAT_MAT4x3,                              "mat4x3"},
    {GL_SAMPLER_1D,                                "sampler1D"},
    {GL_SAMPLER_2D,                                "sampler2D"},
    {GL_SAMPLER_3D,                                "sampler3D"},
    {GL_SAMPLER_CUBE,                              "samplerCube"},
    {GL_SAMPLER_1D_SHADOW,                         "sampler1DShadow"},
    {GL_SAMPLER_2D_SHADOW,                         "sampler2DShadow"},
    {GL_SAMPLER_1D_ARRAY,                          "sampler1DArray"},
    {GL_SAMPLER_2D_ARRAY,                          "sampler2DArray"},
    {GL_SAMPLER_1D_ARRAY_SHADOW,                   "sampler1DArrayShadow"},
    {GL_SAMPLER_2D_ARRAY_SHADOW,                   "sampler2DArrayShadow"},
    {GL_SAMPLER_2D_MULTISAMPLE,                    "sampler2DMS"},
    {GL_SAMPLER_2D_MULTISAMPLE_ARRAY,              "sampler2DMSArray"},
    {GL_SAMPLER_CUBE_SHADOW,                       "samplerCubeShadow"},
    {GL_SAMPLER_BUFFER,                            "samplerBuffer"},
    {GL_SAMPLER_2D_RECT,                           "sampler2DRect"},
    {GL_SAMPLER_2D_RECT_SHADOW,                    "sampler2DRectShadow"},
    {GL_INT_SAMPLER_1D,                            "isampler1D"},
    {GL_INT_SAMPLER_2D,                            "isampler2D"},
    {GL_INT_SAMPLER_3D,                            "isampler3D"},
    {GL_INT_SAMPLER_CUBE,                          "isamplerCube"},
    {GL_INT_SAMPLER_1D_ARRAY,                      "isampler1DArray"},
    {GL_INT_SAMPLER_2D_ARRAY,                      "isampler2DArray"},
    {GL_INT_SAMPLER_2D_MULTISAMPLE,                "isampler2DMS"},
    {GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY,          "isampler2DMSArray"},
    {GL_INT_SAMPLER_BUFFER,                        "isamplerBuffer"},
    {GL_INT_SAMPLER_2D_RECT,                       "isampler2DRect"},
    {GL_UNSIGNED_INT_SAMPLER_1D,                   "usampler1D"},
    {GL_UNSIGNED_INT_SAMPLER_2D,                   "usampler2D"},
    {GL_UNSIGNED_INT_SAMPLER_3D,                   "usampler3D"},
    {GL_UNSIGNED_INT_SAMPLER_CUBE,                 "usamplerCube"},
    {GL_UNSIGNED_INT_SAMPLER_1D_ARRAY,             "usampler2DArray"},
    {GL_UNSIGNED_INT_SAMPLER_2D_ARRAY,             "usampler2DArray"},
    {GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE,       "usampler2DMS"},
    {GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY, "usampler2DMSArray"},
    {GL_UNSIGNED_INT_SAMPLER_BUFFER,               "usamplerBuffer"},
    {GL_UNSIGNED_INT_SAMPLER_2D_RECT,              "usampler2DRect"}
};

}   // namespace

void checkOGLError(const char *tag)
{
    const GLenum errorCheckValue = glGetError();

    if(errorCheckValue != GL_NO_ERROR)
        throw std::runtime_error("OpenGL error " + std::to_string(errorCheckValue)
        		+ " at " + (tag != nullptr ? tag : "(no tag given)"));
}

void printAllUniforms(GLuint program)
{
	GLint uniform_count;
	glGetProgramiv (program, GL_ACTIVE_UNIFORMS, &uniform_count);

	GLchar name [256] = {};

	for (GLint i = 0; i < uniform_count; i++)
	{
		std::fill(std::begin(name), std::end(name), '\0');
		GLint  size;
		GLenum type;

		glGetActiveUniform (program, static_cast<GLuint>(i), 255, nullptr, &size, &type, name);

		GLint location = glGetUniformLocation (program, name);

		for (uint j = 0; j < sizeof (type_set) / sizeof (glsl_type_set); j++)
		{
			if (type_set [j].type != type)
				continue;

			const char* type_name = type_set [j].name;

			if (size > 1)
				printf ( "Uniform %d (loc=%d):\t%20s %-20s <Size: %d>\n", i, location, type_name, name, size );
			else
				printf ( "Uniform %d (loc=%d):\t%20s %-20s\n",
			i, location, type_name, name );

			break;
		}

		if (i == (uniform_count - 1))
			printf ("\n");
	}
}
