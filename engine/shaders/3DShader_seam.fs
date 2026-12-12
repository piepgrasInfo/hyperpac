#version 330

uniform sampler2D tex;
uniform bool useTexColor;
uniform bool monoColorTexture;
uniform bool computeLighting;

in vec2 fragTexCoord;
in vec3 normal0;
in vec4 fragPos;
in vec4 fragColor;

out vec4 finalColor; 

struct directionalLight{
	vec3 color;
	float ambientIntensity;
	float diffuseIntensity;
	vec3 direction;
};

uniform directionalLight gDirectionalLight;
//uniform mat4 projection;

void main() {

    vec4 ambientColor = vec4(gDirectionalLight.color, 1.0f) * gDirectionalLight.ambientIntensity; 
    vec3 direction = fragPos.xyz - gDirectionalLight.direction;
    float diffuseFactor = dot(normalize(normal0), -direction); 
    
    //somehow i have to take care of normals pointing in the wrong direction...
    //if(diffuseFactor < 0)
    //	diffuseFactor = dot(normalize(-normal0), -direction);

    vec4 diffuseColor;    
    if (diffuseFactor > 0)       
    {  
        diffuseColor = vec4(gDirectionalLight.color, 1.0f) * gDirectionalLight.diffuseIntensity * diffuseFactor;        
		diffuseColor.w = 1.0f;
    }
    else 
    {
		if (normal0.x == 0 && normal0.y == 0 && normal0.z == 0)
		    diffuseColor = vec4(0, 1, 0, 1);
		else
            diffuseColor = vec4(0, 0, 0, 1);                    
    }

    if (useTexColor== true)
    {
		if(computeLighting == true)
		    finalColor = texture(tex, fragTexCoord) * (ambientColor + diffuseColor); 
		else
		    finalColor = texture(tex, fragTexCoord);
	
		//tests, if texture is empty
		//if(texture(tex, fragTexCoord) == vec4(0.0, 0.0, 0.0, 0.0))	
		//    finalColor = vec4(1, 1, 1, 1);
		
		//this is responsible for the looks of scientific textures like
		//the photospheric magnetic los-field and has to be refined eventually
		if (monoColorTexture)
		{
		    finalColor.y = finalColor.x;
		    finalColor.z = finalColor.x;
		    finalColor.w = 0.2;
		}
    }
    else
        finalColor = fragColor / 255.0;
}
