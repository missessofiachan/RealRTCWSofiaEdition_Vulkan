#version 450

// Fullscreen 9-tap PCF shadow map composite (MSAA depth).

layout(set = 0, binding = 0) uniform sampler2DMS uDepth;
layout(set = 1, binding = 0) uniform sampler2DShadow uShadowMap;
layout(set = 2, binding = 0) uniform ShadowApplyUBO
{
	mat4 invViewProj;
	mat4 shadowViewProj;
	vec4 camOriginRadius; // xyz = camera world origin, w = coverage radius
	vec4 sunDirBias;      // xyz = normalized sun direction, w = normal bias
	vec4 params;          // x = shadow strength, y = 1.0 / shadowRes, z = width, w = height
} ubo;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

const vec2 POISSON_9[9] = vec2[9](
	vec2( 0.000000,  0.000000),
	vec2( 0.527837, -0.085868),
	vec2(-0.040088,  0.536087),
	vec2(-0.670445, -0.179949),
	vec2(-0.419418, -0.616039),
	vec2( 0.440453, -0.639399),
	vec2(-0.757088,  0.349334),
	vec2( 0.574619,  0.685879),
	vec2( 0.038511, -0.939059)
);

void main()
{
	ivec2 coord = clamp(ivec2(fragUV * ubo.params.zw), ivec2(0), ivec2(ubo.params.zw) - ivec2(1));
	float d     = texelFetch(uDepth, coord, 0).r;

	// Skybox (depth == 0.0) or RF_DEPTHHACK viewmodel (depth >= 0.70): no shadow
	if (d <= 1e-6 || d >= 0.70)
	{
		outColor = vec4(1.0);
		return;
	}

	vec4 ndc      = vec4(fragUV * 2.0 - 1.0, d, 1.0);
	vec4 worldH   = ubo.invViewProj * ndc;
	vec3 worldPos = worldH.xyz / max(abs(worldH.w), 1e-6);

	vec3 worldN = normalize(cross(dFdy(worldPos), dFdx(worldPos)));
	if (dot(worldN, ubo.camOriginRadius.xyz - worldPos) < 0.0)
	{
		worldN = -worldN;
	}

	float ndotl    = dot(worldN, ubo.sunDirBias.xyz);
	float faceFade = smoothstep(0.02, 0.25, ndotl);
	if (faceFade <= 0.001)
	{
		outColor = vec4(1.0);
		return;
	}

	vec4 sc   = ubo.shadowViewProj * vec4(worldPos + worldN * ubo.sunDirBias.w, 1.0);
	vec3 proj = sc.xyz / max(abs(sc.w), 1e-6);
	vec2 uv   = proj.xy * 0.5 + 0.5;
	float refZ = proj.z;

	if (uv.x <= 0.002 || uv.x >= 0.998 || uv.y <= 0.002 || uv.y >= 0.998 || refZ <= 0.0 || refZ >= 1.0)
	{
		outColor = vec4(1.0);
		return;
	}

	float ign   = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
	float angle = ign * 6.2831853;
	float ca    = cos(angle);
	float sa    = sin(angle);
	mat2  rot   = mat2(ca, -sa, sa, ca);
	float rad   = 2.0 * ubo.params.y;

	float lit = 0.0;
	for (int i = 0; i < 9; i++)
	{
		lit += texture(uShadowMap, vec3(uv + (rot * POISSON_9[i]) * rad, refZ));
	}
	lit /= 9.0;

	float distFade = 1.0 - smoothstep(ubo.camOriginRadius.w * 0.75, ubo.camOriginRadius.w,
	                                  length(worldPos.xy - ubo.camOriginRadius.xy));
	float shade    = mix(1.0, 1.0 - ubo.params.x, (1.0 - lit) * faceFade * distFade);
	outColor       = vec4(vec3(shade), 1.0);
}
