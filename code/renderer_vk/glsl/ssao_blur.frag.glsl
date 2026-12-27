#version 450

// 9-tap separable depth-aware bilateral blur for half-res SSAO.

layout(set = 0, binding = 0) uniform sampler2D uSSAO;

layout(push_constant) uniform PushConstants
{
	vec4 dir; // x: texelDx, y: texelDy
} pc;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outSSAO;

void main()
{
	vec2  c      = texture(uSSAO, fragUV).rg;
	float z0     = c.g;
	float sumAO  = c.r;
	float sumW   = 1.0;
	float zScale = max(z0 * 0.04, 2.0);

	if (z0 <= 0.0)
	{
		outSSAO = vec4(1.0, 0.0, 0.0, 1.0);
		return;
	}

	const float weights[4] = float[4](0.92, 0.72, 0.45, 0.22);
	for (int i = 1; i <= 4; i++)
	{
		vec2 off = pc.dir.xy * float(i);
		vec2 s1  = texture(uSSAO, fragUV + off).rg;
		vec2 s2  = texture(uSSAO, fragUV - off).rg;
		float w1 = weights[i - 1] * exp(-abs(s1.g - z0) / zScale);
		float w2 = weights[i - 1] * exp(-abs(s2.g - z0) / zScale);

		sumAO += s1.r * w1 + s2.r * w2;
		sumW  += w1 + w2;
	}

	outSSAO = vec4(sumAO / sumW, z0, 0.0, 1.0);
}
