#version 330

uniform sampler2D tex;
uniform bool useTexColor;
uniform bool monoColorTexture;
uniform bool computeLighting;
uniform bool seamlessTextures;
uniform bool shadowsEnabled;

in vec2 prelimTexCoord1;
in vec2 prelimTexCoord2;
in vec2 stdTexCoord;
in vec3 worldNormal;
in vec4 worldPos;
in vec4 fragColor;

//shadow stuff
in vec4 shadowCoord;
uniform sampler2DShadow shadowMap;

out vec4 finalColor; 

struct directionalLight{
	vec3 color;
	float ambientIntensity;
	float diffuseIntensity;
	vec3 direction;
};

uniform directionalLight gDirectionalLight;

void main() {

    // see Marco Tarini - "Cylindrical and toroidal parameterizations
    // without vertex seams" for explanation

    vec2 fragTexCoord;
    if(seamlessTextures)
    {
	float u1 = prelimTexCoord1.x;
    	float v1 = prelimTexCoord1.y;
    	float u2 = prelimTexCoord2.x;
    	float v2 = prelimTexCoord2.y;
    	if (fwidth(u1) <= fwidth(u2))
    	{
	    if(fwidth(v1) <= fwidth(v2))
	        fragTexCoord = vec2(u1, v1);
	    else
		fragTexCoord = vec2(u1, v2);
    	}
    	else
    	{
	    if(fwidth(v1) <= fwidth(v2))
		fragTexCoord = vec2(u2, v1);
	    else
		fragTexCoord = vec2(u2, v2);
        }
    }
    else
        fragTexCoord = stdTexCoord;
   
    vec4 ambientColor = vec4(gDirectionalLight.color, 1.0f) * gDirectionalLight.ambientIntensity; 
    vec3 direction = worldPos.xyz - gDirectionalLight.direction;
    float diffuseFactor = dot(normalize(worldNormal), -direction); 
    
    //somehow i have to take care of normals pointing in the wrong direction...
    //if(diffuseFactor < 0)
    //	diffuseFactor = dot(normalize(-worldNormal), -direction);

    vec4 diffuseColor;    
    if (diffuseFactor > 0)       
    {  
        diffuseColor = vec4(gDirectionalLight.color, 1.0f) * gDirectionalLight.diffuseIntensity * diffuseFactor;        
	diffuseColor.w = 1.0f;
    }
    else 
    {
	if (worldNormal.x == 0 && worldNormal.y == 0 && worldNormal.z == 0)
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
	
    if(shadowsEnabled)
    {
	float visibility = 1.0;
	vec3 bias = vec3(0.0005, 0.0005, 0.0005);
	float w = shadowCoord.w;
	if(w > 0.0 && shadowCoord.x/w >= 0.0 && shadowCoord.x/w <= 1.0 && shadowCoord.y/w >= 0.0 && shadowCoord.y/w <= 1.0)
	    visibility = texture(shadowMap, (vec3(shadowCoord.xy, shadowCoord.z) - bias) / w);
	
	if(visibility == 0.0) // TODO: this should be amended so that ambient light is not affected
            visibility = 0.5;
 	else
	    visibility = 1.0;

    	finalColor.xyz = finalColor.xyz * visibility;
    }

}
