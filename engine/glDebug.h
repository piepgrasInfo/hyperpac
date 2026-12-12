#ifndef GLDEBUG_H
#define GLDEBUG_H

/*!	\file
 * 	\brief GL's diagnostics: the error check after GL calls, and a program's active uniforms for debugging shaders
 *
 * 	Moved out of engine/negotiator at its dissolution (refactor/units/engine/negotiator/). Both need a current GL
 * 	context.
 */

#include <GL/glew.h>

/*!	\brief the last GL error, if there is one, as an exception
 * 	\param	tag	where the check is made, for the message; may be null
 * 	\throw	std::runtime_error naming the error's number and the tag
 */
void checkOGLError(const char *tag);

/*!	\brief prints a program's active uniforms - their locations, GLSL types, names and sizes - to stdout; kept for
 * 	debugging shaders, called nowhere
 * 	\param	program	the linked program
 */
void printAllUniforms(GLuint program);

#endif // GLDEBUG_H
