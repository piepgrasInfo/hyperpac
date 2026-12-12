#ifndef HCDRAWOPTIONS_H
#define HCDRAWOPTIONS_H

#include <GL/glew.h>

using uint = unsigned int;	/*!< \brief the project's spelling of unsigned int, as engine/hcTools.h's		*/

/*!	\file
 * 	\brief hcDrawOptions: how a fragment of a drawable object is drawn
 */

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDrawOptions
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief how a fragment is drawn: the GL state the renderers set for it and the flags its shader gets
 *
 * 	Every fragment carries one (hcDFragmentND::drawOptions); hcScene3D::draw() and hcScene2D::draw() apply it per
 * 	fragment, every frame. The defaults draw a visible, lit, textured mesh of triangles, depth-tested, with back
 * 	faces culled and alpha blending on. Some flags only the 3D renderer and its shader (3DShader.fs) know: they are
 * 	marked "3D only" below.
 *
 * 	A plain value: ten public fields, copied with the fragment, set by the code that makes the fragment.
 */
class hcDrawOptions{
public:

    bool depthTest          = true;     /*!< \brief GL_DEPTH_TEST with GL_LESS; off, the fragment is drawn over what is there	*/
    bool backfaceCulling    = true;     /*!< \brief GL_CULL_FACE: faces turned away are not drawn							*/
    bool useTexColor        = true;     /*!< \brief the colour from the object's texture at the fragment's texturePointer; off,
                                                    the vertices' colours (3D; the 2D shader always samples the texture)	*/
    bool monoColorTexture   = false;    /*!< \brief the texture's red channel as grey — science textures such as
                                                    magnetograms; 3D draws them at alpha 0.2, 2D opaque					*/
    bool computeLighting    = true;     /*!< \brief the texture colour times the directional light's ambient and diffuse
                                                    terms; off, unlit (3D only)											*/
    bool useBlending        = true;     /*!< \brief GL_BLEND with source alpha over one minus source alpha				*/
    bool seamlessTextures   = false;    /*!< \brief texture coordinates without the seam of a wrapped sphere or cylinder,
                                                    chosen per pixel from two parameterisations (Tarini) (3D only)		*/
    bool visible            = true;     /*!< \brief drawn at all, and casting a shadow (3D only: hcScene2D asks the object)	*/
    uint color              = 0xFFC8C8C8;   /*!< \brief RGBA8 (char2RGBA8): the colour of the one-texel texture an object makes
                                                    for this fragment; opaque light grey, char2RGBA8(200, 200, 200, 255)	*/
    GLuint renderingMode    = GL_TRIANGLES; /*!< \brief the primitive glDrawElements() draws: GL_TRIANGLES, GL_LINES, …	*/

    hcDrawOptions() = default;          /*!< \brief the defaults above: a visible, lit, textured, depth-tested mesh		*/

    /*!	\brief every field, in their order
     * 	\param	depth		depthTest
     * 	\param	culling		backfaceCulling
     * 	\param	texColor	useTexColor
     * 	\param	monoColor	monoColorTexture
     * 	\param	lighting	computeLighting
     * 	\param	blending	useBlending
     * 	\param	seamless	seamlessTextures
     * 	\param	shown		visible
     * 	\param	colour		color
     * 	\param	mode		renderingMode
     */
    hcDrawOptions(bool depth, bool culling, bool texColor, bool monoColor, bool lighting,
                  bool blending, bool seamless, bool shown, uint colour, GLuint mode);

    void dump() const;                  /*!< \brief prints every field to stdout, one per line						*/
};

#endif // HCDRAWOPTIONS_H
