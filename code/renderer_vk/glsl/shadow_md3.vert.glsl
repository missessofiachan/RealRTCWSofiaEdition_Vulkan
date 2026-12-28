#version 450

// Depth-only MD3/MDC shadow caster vertex shader.

layout(push_constant) uniform PushConstants
{
	mat4 mvp;
	vec4 lerp;  // newXyzScale, oldXyzScale, newNormalScale, oldNormalScale
	vec4 flags; // x: meshFlags (1=MDC, 2=NEW_COMP, 4=OLD_COMP)
} pc;

layout(location = 0) in ivec4 inNew;
layout(location = 1) in ivec4 inOld;
layout(location = 2) in vec2  inUV;
layout(location = 3) in uint  inNewComp;
layout(location = 4) in uint  inOldComp;

#define MESH_MDC      1
#define MESH_NEW_COMP 2
#define MESH_OLD_COMP 4

vec3 CompOffset(uint v)
{
	return (vec3(float(v & 255u), float((v >> 8) & 255u), float((v >> 16) & 255u)) - 127.0) * 0.05;
}

void main()
{
	int  f      = int(pc.flags.x + 0.5);
	vec3 newPos = vec3(inNew.xyz) * pc.lerp.x;
	vec3 oldPos = vec3(inOld.xyz) * pc.lerp.y;

	if ((f & MESH_MDC) != 0)
	{
		if ((f & MESH_NEW_COMP) != 0)
		{
			newPos += CompOffset(inNewComp) * pc.lerp.z;
		}
		if ((f & MESH_OLD_COMP) != 0)
		{
			oldPos += CompOffset(inOldComp) * pc.lerp.w;
		}
	}

	vec3 pos = (pc.lerp.w < 0.0) ? newPos : (oldPos + newPos);
	gl_Position = pc.mvp * vec4(pos, 1.0);
}
