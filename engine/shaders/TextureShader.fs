#version 330

uniform sampler2D tex; //this is the texture
uniform bool monoColorTexture;

in vec2 fragTexCoord; //this is the texture coord
out vec4 finalColor; //this is the output color of the pixel

void main() {
    
    //if (useTexColor== true)
    //{
   	finalColor = texture(tex, fragTexCoord);

	//this is responsible for the looks of scientific textures like
	//the photospheric magnetic los-field and has to be refined eventually
	if (monoColorTexture)
	{
	    finalColor.y = finalColor.x;
	    finalColor.z = finalColor.x;
	    finalColor.w = 1.0;
	}
    //}
}
