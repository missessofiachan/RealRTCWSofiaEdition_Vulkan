#version 450

// renderer1's tr_gamma.c screen gamma program - copies the
// offscreen scene image to the swapchain applying r_gamma and the
// overbright multiplier (1 << tr.overbrightBits).

layout(set = 0, binding = 0) uniform sampler2D uScene;

layout(push_constant) uniform PushConstants
{
	float gamma;
	float overbright;
	float sharpen;
	float pad;
} pc;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
	vec3 e = texture(uScene, fragUV).rgb;

	if (pc.sharpen > 0.001)
	{
		vec2 texel = 1.0 / vec2(textureSize(uScene, 0));
		vec3 b     = texture(uScene, fragUV + vec2(0.0, -texel.y)).rgb;
		vec3 d     = texture(uScene, fragUV + vec2(-texel.x, 0.0)).rgb;
		vec3 f     = texture(uScene, fragUV + vec2(texel.x, 0.0)).rgb;
		vec3 h     = texture(uScene, fragUV + vec2(0.0, texel.y)).rgb;

		vec3  mn  = min(e, min(min(b, d), min(f, h)));
		vec3  mx  = max(e, max(max(b, d), max(f, h)));
		vec3  amp = sqrt(clamp(min(mn, 1.0 - mx) / max(mx, vec3(1e-5)), 0.0, 1.0));
		float s   = clamp(pc.sharpen, 0.0, 1.0);
		vec3  w   = amp * (-0.2 * s);

		e = clamp((e + w * (b + d + f + h)) / (1.0 + 4.0 * w), 0.0, 1.0);
	}

	outColor = vec4(pow(max(e, vec3(0.0)), vec3(1.0 / pc.gamma)) * pc.overbright, 1.0);
}
