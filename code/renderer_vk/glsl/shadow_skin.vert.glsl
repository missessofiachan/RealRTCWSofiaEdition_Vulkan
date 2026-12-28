#version 450

// Depth-only GPU-skinned MDM/MDS shadow caster vertex shader.

layout(push_constant) uniform PushConstants
{
	mat4 mvp;
} pc;

layout(set = 0, binding = 0) uniform Bones
{
	vec4 rows[3 * 256];
} bones;

layout(location = 0) in vec2  inUV;
layout(location = 1) in vec3  inNormal;
layout(location = 2) in uvec4 inBones;
layout(location = 3) in vec4  inWeights;
layout(location = 4) in vec3  inOffset0;
layout(location = 5) in vec3  inOffset1;
layout(location = 6) in vec3  inOffset2;
layout(location = 7) in vec3  inOffset3;
layout(location = 8) in uvec4 inBones2;
layout(location = 9) in vec4  inWeights2;
layout(location = 10) in vec3 inOffset4;
layout(location = 11) in vec3 inOffset5;
layout(location = 12) in vec3 inOffset6;
layout(location = 13) in vec3 inOffset7;

vec3 BonePoint(uint b, vec3 offset)
{
	vec4 p = vec4(offset, 1.0);
	return vec3(dot(bones.rows[3u * b], p), dot(bones.rows[3u * b + 1u], p), dot(bones.rows[3u * b + 2u], p));
}

void main()
{
	vec3 pos = inWeights.x * BonePoint(inBones.x, inOffset0) +
	           inWeights.y * BonePoint(inBones.y, inOffset1) +
	           inWeights.z * BonePoint(inBones.z, inOffset2) +
	           inWeights.w * BonePoint(inBones.w, inOffset3);

	if (inWeights2.x > 0.0)
	{
		pos += inWeights2.x * BonePoint(inBones2.x, inOffset4) +
		       inWeights2.y * BonePoint(inBones2.y, inOffset5) +
		       inWeights2.z * BonePoint(inBones2.z, inOffset6) +
		       inWeights2.w * BonePoint(inBones2.w, inOffset7);
	}

	gl_Position = pc.mvp * vec4(pos, 1.0);
}
