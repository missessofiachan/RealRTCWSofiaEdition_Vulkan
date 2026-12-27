#version 450

// Per-pixel radial HDR dynamic lighting for GPU-skinned MDS and GPU-animated
// MD3/MDC models (r_dlightMode 2). Reuses vk.skinPipelineLayout (set 0 = uTexture,
// set 2 = EnvParams + dlights).

layout(push_constant) uniform PushConstants
{
	mat4 mvp;
	mat4 modelView;
	vec4 alphaTest; // x: 0=off, 1=GT_0, 2=LT_80, 3=GE_80; y: 1=env, 2=fog
	                // z: fog mode 0=linear, 1=exp (GL_EXP); w: fog density (exp)
	vec4 fogColor;
	vec4 fogParams; // x: fog enabled, y: start, z: end, w: clip plane enabled
	vec4 clipPlane; // portal/mirror eye-space clip plane (xyz=normal, w=dist)
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTexture;
layout(set = 2, binding = 0) uniform ModelDlights
{
	vec4 envP[3];
	vec4 dlightInfo;     // x: count (0..16)
	vec4 lights[2 * 16]; // [2*i] = (modelSpaceOrigin.xyz, radius), [2*i+1] = (color.rgb, intensity)
} md;

layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;
layout(location = 2) in float fragFogDepth;
layout(location = 3) in vec3 fragEyePos;
layout(location = 4) in vec3 fragModelPos;
layout(location = 5) in vec3 fragModelNormal;

layout(location = 0) out vec4 outColor;

void main()
{
	vec4 tex   = texture(uTexture, fragUV);
	vec4 color = tex * fragColor;

	if (pc.fogParams.w > 0.5)
	{
		if (dot(fragEyePos, pc.clipPlane.xyz) + pc.clipPlane.w < 0.0)
		{
			discard;
		}
	}

	if (pc.alphaTest.x > 0.5)
	{
		if (pc.alphaTest.x < 1.5 && color.a <= 0.0)
		{
			discard;
		}
		else if (pc.alphaTest.x >= 1.5 && pc.alphaTest.x < 2.5 && color.a >= 0.5)
		{
			discard;
		}
		else if (pc.alphaTest.x >= 2.5 && color.a < 0.5)
		{
			discard;
		}
	}

	if (pc.fogParams.x > 0.5)
	{
		float fogFactor;

		if (pc.alphaTest.z > 0.5)
		{
			fogFactor = clamp(exp(-pc.alphaTest.w * fragFogDepth), 0.0, 1.0);
		}
		else
		{
			fogFactor = clamp((pc.fogParams.z - fragFogDepth) / max(pc.fogParams.z - pc.fogParams.y, 0.001), 0.0, 1.0);
		}

		color.rgb = mix(pc.fogColor.rgb, color.rgb, fogFactor);
	}

	if (pc.alphaTest.y < 1.5 && md.dlightInfo.x > 0.5)
	{
		int   count     = min(int(md.dlightInfo.x), 16);
		float nLen      = length(fragModelNormal);
		vec3  N         = (nLen > 1e-6) ? (fragModelNormal / nLen) : vec3(0.0, 0.0, 1.0);
		vec3  dlightSum = vec3(0.0);

		for (int i = 0; i < count; i++)
		{
			vec4  o     = md.lights[2 * i];
			vec4  c     = md.lights[2 * i + 1];
			vec3  delta = o.xyz - fragModelPos;
			float d     = length(delta);

			if (d >= o.w || o.w <= 0.0)
			{
				continue;
			}

			float ndl     = clamp((dot(N, delta / max(d, 1e-4)) + 0.15) / 1.15, 0.0, 1.0);
			float falloff = 1.0 - (d / o.w);
			float atten   = min(falloff * falloff * c.w, 1.0) * ndl;

			dlightSum += c.rgb * atten;
		}

		dlightSum  = min(dlightSum, vec3(1.5));
		color.rgb += tex.rgb * dlightSum * 0.85;
	}

	outColor = color;
}
