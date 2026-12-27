#version 450

layout(set = 0, binding = 0) uniform sampler2D uScene;

layout(push_constant) uniform PushConstants
{
	float threshold;
	float knee;
	float texelW;
	float texelH;
} pc;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
	vec2 h = vec2(pc.texelW, pc.texelH) * 0.5;
	vec3 c = 0.25 * (
		texture(uScene, fragUV + vec2(-h.x, -h.y)).rgb +
		texture(uScene, fragUV + vec2( h.x, -h.y)).rgb +
		texture(uScene, fragUV + vec2(-h.x,  h.y)).rgb +
		texture(uScene, fragUV + vec2( h.x,  h.y)).rgb
	);
	c = max(c, vec3(0.0));

	float lum    = max(c.r, max(c.g, c.b));
	float soft   = clamp(lum - pc.threshold + pc.knee, 0.0, 2.0 * pc.knee);
	soft         = (soft * soft) / (4.0 * pc.knee + 1e-5);
	float weight = max(soft, lum - pc.threshold) / max(lum, 1e-5);

	outColor = vec4(c * max(weight, 0.0), 1.0);
}
