#version 450

layout(set = 0, binding = 0) uniform sampler2D uTex;

layout(push_constant) uniform PushConstants
{
	float dirX;
	float dirY;
	float pad0;
	float pad1;
} pc;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
	vec2 stepUV = vec2(pc.dirX, pc.dirY);
	vec3 sum    = texture(uTex, fragUV).rgb * 0.22702703;
	sum        += (texture(uTex, fragUV + stepUV * 1.38461538).rgb + texture(uTex, fragUV - stepUV * 1.38461538).rgb) * 0.31621622;
	sum        += (texture(uTex, fragUV + stepUV * 3.23076923).rgb + texture(uTex, fragUV - stepUV * 3.23076923).rgb) * 0.07027027;

	outColor = vec4(max(sum, vec3(0.0)), 1.0);
}
