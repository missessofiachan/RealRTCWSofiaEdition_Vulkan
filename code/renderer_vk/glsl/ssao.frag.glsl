#version 450

// Half-res reversed-Z SSAO fragment shader (r_ssao 1).
// Outputs vec4(ao, linearDepth, 0, 1) to VK_FORMAT_R16G16_SFLOAT.

layout(set = 0, binding = 0) uniform sampler2D uDepth;

layout(push_constant) uniform PushConstants
{
	vec4 proj;    // x: proj[14], y: proj[10], z: 1/|proj[0]|, w: 1/|proj[5]|
	vec4 params;  // x: radius, y: intensity, z: fullWidth, w: fullHeight
	vec4 quality; // x: tapCount (8/12/16), y: pixelStep (4/2/1)
} pc;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outSSAO;

float FetchDepth(ivec2 coord)
{
	ivec2 maxC = ivec2(pc.params.zw) - ivec2(1);
	coord      = clamp(coord, ivec2(0), maxC);
	return texelFetch(uDepth, coord, 0).r;
}

float LinZ(float d)
{
	return pc.proj.x / max(d + pc.proj.y, 1e-6);
}

vec3 ViewPos(vec2 uv, float z)
{
	return vec3((uv * 2.0 - 1.0) * pc.proj.zw * z, z);
}

void main()
{
	ivec2 fullC = ivec2(fragUV * pc.params.zw);
	float d0    = FetchDepth(fullC);

	// Skybox (depth == 0.0) or RF_DEPTHHACK viewmodel (depth >= 0.70): no AO
	if (d0 <= 1e-6 || d0 >= 0.70)
	{
		outSSAO = vec4(1.0, 0.0, 0.0, 1.0);
		return;
	}

	float z0  = LinZ(d0);
	vec2  uv0 = (vec2(fullC) + 0.5) / pc.params.zw;
	vec3  P0  = ViewPos(uv0, z0);

	// Smooth normal from minimum-depth-difference neighbors
	int   stepPx = max(int(pc.quality.y), 1);
	ivec2 stepC  = ivec2(stepPx, stepPx);
	float dL    = FetchDepth(fullC - ivec2(stepC.x, 0));
	float dR    = FetchDepth(fullC + ivec2(stepC.x, 0));
	float dU    = FetchDepth(fullC - ivec2(0, stepC.y));
	float dD    = FetchDepth(fullC + ivec2(0, stepC.y));

	vec2  invFull = 1.0 / pc.params.zw;
	vec3  pL      = ViewPos(uv0 - vec2(float(stepC.x) * invFull.x, 0.0), LinZ(max(dL, 1e-6)));
	vec3  pR      = ViewPos(uv0 + vec2(float(stepC.x) * invFull.x, 0.0), LinZ(max(dR, 1e-6)));
	vec3  pU      = ViewPos(uv0 - vec2(0.0, float(stepC.y) * invFull.y), LinZ(max(dU, 1e-6)));
	vec3  pD      = ViewPos(uv0 + vec2(0.0, float(stepC.y) * invFull.y), LinZ(max(dD, 1e-6)));

	vec3  dPdx    = (abs(dR - d0) < abs(d0 - dL)) ? (pR - P0) : (P0 - pL);
	vec3  dPdy    = (abs(dD - d0) < abs(d0 - dU)) ? (pD - P0) : (P0 - pU);
	vec3  N       = normalize(cross(dPdy, dPdx));
	if (N.z > 0.0)
	{
		N = -N;
	}

	float radius  = max(pc.params.x, 1.0);
	float screenR = clamp((radius / max(z0, 1.0)) * 0.5 / pc.proj.z, 2.0 * invFull.x, 0.08);
	float ign     = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
	float angle   = ign * 6.2831853;

	int   taps = clamp(int(pc.quality.x), 4, 16);
	float occ  = 0.0;
	for (int i = 0; i < taps; i++)
	{
		float r     = sqrt((float(i) + 0.5) / float(taps)) * screenR;
		float theta = angle + float(i) * 2.3999632;
		vec2  suv   = uv0 + vec2(cos(theta), sin(theta)) * r;
		ivec2 sc    = ivec2(suv * pc.params.zw);
		float ds    = FetchDepth(sc);

		if (ds <= 1e-6 || ds >= 0.70)
		{
			continue;
		}

		float zs    = LinZ(ds);
		vec3  Ps    = ViewPos(suv, zs);
		vec3  v     = Ps - P0;
		float dist  = length(v);
		float ndotv = dot(N, v / max(dist, 1e-4));
		float range = smoothstep(radius, radius * 0.15, dist);

		occ += max(ndotv - 0.10, 0.0) * range;
	}

	float ao = clamp(1.0 - (occ / float(taps)) * pc.params.y * 2.4, 0.20, 1.0);
	outSSAO  = vec4(ao, z0, 0.0, 1.0);
}
