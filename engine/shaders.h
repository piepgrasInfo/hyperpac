#ifndef HCSHADERS_H
#define HCSHADERS_H

#include <GL/glew.h>

#include <string>


/*!	\file
 * 	\brief loading the GLSL programs the engine draws with
 */

/*!	\brief reads a vertex and a fragment shader, compiles them and links them into a new program
 * 	\param	vertex_file_path	the vertex shader's GLSL file
 * 	\param	fragment_file_path	the fragment shader's GLSL file
 * 	\return	the program; 0 when a file cannot be opened, a shader does not compile or the program does not link —
 * 			the reason and GL's log are reported through PRINTERR, and nothing created is left behind
 *
 * 	Needs a current GL context with GLEW initialised. Prints its progress to stdout. The shaders are deleted
 * 	once linked; the program is the caller's to delete.
 */
GLuint LoadShaders(const std::string &vertex_file_path,const std::string &fragment_file_path);

#endif // HCSHADERS_H
