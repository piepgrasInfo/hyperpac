#version 330

layout (location = 0) in vec3 position;
layout (location = 1) in vec2 vertTexCoord;
layout (location = 2) in vec3 normal;
layout (location = 3) in vec4 color_in;

//layout (location = 4) in ivec4 boneIDs;
//layout (location = 5) in vec4 weights;

uniform mat4 tf_ModelWorld;
uniform mat4 tf_MVP;

//const int MAX_BONES = 110;
uniform bool skeletalAnimEnabled;
uniform mat4 bones[100];

// these preliminary texture coordinates take care of seamless
// edges when using spherical, toroidal or cylindrical geometries
out vec2 prelimTexCoord1;
out vec2 prelimTexCoord2;
out vec2 stdTexCoord;
out vec3 worldNormal;
out vec4 worldPos;
out vec4 fragColor;

//shadow stuff
out vec4 shadowCoord;
uniform mat4 tf_DepthBiasMVP;

void main() {

    // according to Marco Tarini - Cylindrical and toroidal parameterizations
    // without vertex seams
    float u1 = vertTexCoord.x - floor(vertTexCoord.x);
    float u2 = vertTexCoord.x + 0.5 - floor(vertTexCoord.x + 0.5) - 0.5;
    float v1 = vertTexCoord.y - floor(vertTexCoord.y);
    float v2 = vertTexCoord.y + 0.5 - floor(vertTexCoord.y + 0.5) - 0.5;
    prelimTexCoord1 = vec2(u1, v1);
    prelimTexCoord2 = vec2(u2, v2);
    stdTexCoord = vertTexCoord;

    worldNormal = (tf_ModelWorld * vec4(normal, 0.0)).xyz;
    
    worldPos 	= tf_ModelWorld * vec4(position, 1.0);
    gl_Position = tf_MVP * vec4(position, 1.0);

/*
    if(false)
    {
	
	fragColor.x=255.0;
	fragColor.y=0.0;
	fragColor.z=0.0;
	fragColor.w=255.0;

	//mat4 boneTF = bones[boneIDs[0]] * weights[0];
	//mat4 boneTF = bones[boneIDs.x];
    	//boneTF	    += bones[boneIDs[1]] * weights[1];
    	//boneTF	    += bones[boneIDs[2]] * weights[2];
    	//boneTF	    += bones[boneIDs[3]] * weights[3];
	mat4 boneTF;
	boneTF[0][0]=1.0;
	boneTF[1][1]=1.0;
	boneTF[2][2]=1.0;
	boneTF[3][3]=0.0;
	worldPos    = tf_ModelWorld * boneTF * vec4(position, 1.0);
	gl_Position = tf_MVP * boneTF * vec4(position, 1.0);
    }
    else
    {
    	worldPos    = tf_ModelWorld * vec4(position, 1.0);
	gl_Position = tf_MVP * vec4(position, 1.0);
	fragColor = color_in;
	//fragColor = vec4(255.0, 255.0, 1.0, 255.0);
    }*/

    fragColor = color_in;

    //shadow stuff
    shadowCoord = tf_DepthBiasMVP * vec4(position,1.0);
}
