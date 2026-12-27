#version 450

// renderer1's tr_gamma.c screen gamma program - copies the
// offscreen scene image to the swapchain applying CAS sharpening,
// optional bloom composite, r_gamma, overbright, and 8-bit dithering.

layout(set = 0, binding = 0) uniform sampler2D uScene;
layout(set = 1, binding = 0) uniform sampler2D uBloom;

layout(push_constant) uniform PushConstants
{
	float gamma;
	float overbright;
	float sharpen;
	float bloomIntensity;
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

	if (pc.bloomIntensity > 0.001)
	{
		e += texture(uBloom, fragUV).rgb * pc.bloomIntensity;
	}

	vec3 col = pow(max(e, vec3(0.0)), vec3(1.0 / pc.gamma)) * pc.overbright;

	// Triangular-noise dithering to eliminate 8-bit swapchain banding in dark gradients
	float n      = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453);
	float dither = (n - 0.5) / 255.0;
	col          = clamp(col + dither, 0.0, 1.0);

	outColor = vec4(col, 1.0);
}
