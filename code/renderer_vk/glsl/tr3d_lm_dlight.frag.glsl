#version 450

// Lightmapped (base * lightmap) static 3D geometry fragment shader with
// the dlight pass folded in (static batches, tr3d_lm_static_dlight.vert):
// tr3d_lm.frag, then renderer1's dlight pass blend (GLS_SRCBLEND_DST_COLOR |
// GLS_DSTBLEND_ONE: dst * light + dst) per light, after fog (renderer1 draws
// the dlight pass with fog off over the fogged result). uBase is bound in
// descriptor set 0, uLightmap in set 1 (vk.uiDescriptorSetLayout); the
// dlights themselves are only read by the vertex shader (set 2).

layout(set = 0, binding = 0) uniform sampler2D uBase;
layout(set = 1, binding = 0) uniform sampler2D uLightmap;
layout(set = 2, binding = 0) uniform Dlights
{
	vec4 info;
	vec4 lights[3 * 32];
} dl;

layout(push_constant) uniform PushConstants
{
	mat4 mvp;
	mat4 modelView;
	vec4 alphaTest; // x: 0=off, 1=GT_0, 2=LT_80, 3=GE_80; y: texenv 0=modulate, 1=add, 2=replace, 3=decal
	                // z: fog mode 0=linear, 1=exp (GL_EXP); w: fog density (exp)
	vec4 fogColor;
	vec4 fogParams; // x: fog enabled, y: start, z: end, w: clip plane enabled
	vec4 clipPlane; // portal/mirror eye-space clip plane (xyz=normal, w=dist)
} pc;

layout(location = 0) in vec2 fragUV0;
layout(location = 1) in vec2 fragUV1;
layout(location = 2) in vec4 fragColor;
layout(location = 3) in float fragFogDepth;
layout(location = 4) in vec3 fragEyePos;
layout(location = 5) in vec3 fragDlight[8];
layout(location = 13) in vec3 fragWorldPos;

layout(location = 0) out vec4 outColor;

void main()
{
	// renderer1's DrawMultitextured(): unit 0 is base * vertex color
	// (GL_MODULATE), unit 1 combines with it per shader->multitextureEnv.
	vec4 prev  = texture(uBase, fragUV0) * fragColor;
	vec4 tex1  = texture(uLightmap, fragUV1);
	vec4 color;

	if (pc.alphaTest.y < 0.5)
	{
		color = prev * tex1;
	}
	else if (pc.alphaTest.y < 1.5)
	{
		color = vec4(prev.rgb + tex1.rgb, prev.a * tex1.a);
	}
	else if (pc.alphaTest.y < 2.5)
	{
		color = tex1;
	}
	else
	{
		color = vec4(mix(prev.rgb, tex1.rgb, tex1.a), prev.a);
	}

	// Portal/mirror clip plane (see tr3d.frag.glsl for details).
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
			// GL_EXP: f = e^(-density * z)
			fogFactor = clamp(exp(-pc.alphaTest.w * fragFogDepth), 0.0, 1.0);
		}
		else
		{
			// GL_LINEAR: f = (end - z) / (end - start)
			fogFactor = clamp((pc.fogParams.z - fragFogDepth) / max(pc.fogParams.z - pc.fogParams.y, 0.001), 0.0, 1.0);
		}

		color.rgb = mix(pc.fogColor.rgb, color.rgb, fogFactor);
	}

	if (dl.info.z > 0.5)
	{
		int   count     = int(dl.info.x);
		vec3  dlightSum = vec3(0.0);
		vec3  N         = cross(dFdx(fragWorldPos), dFdy(fragWorldPos));
		float nLen      = length(N);
		vec3  Ne        = cross(dFdx(fragEyePos), dFdy(fragEyePos));

		N = (nLen > 1e-6) ? (N / nLen) : vec3(0.0, 0.0, 1.0);
		if (dot(Ne, -fragEyePos) < 0.0)
		{
			N = -N;
		}

		for (int i = 0; i < count && i < 32; i++)
		{
			vec4  o     = dl.lights[3 * i];
			vec4  c     = dl.lights[3 * i + 1];
			vec3  delta = o.xyz - fragWorldPos;
			float d     = length(delta);

			if (d >= o.w || o.w <= 0.0)
			{
				continue;
			}

			vec3  L       = delta / max(d, 1e-4);
			float ndl     = max(dot(N, L), 0.0);
			float falloff = 1.0 - (d / o.w);
			float atten   = min(falloff * falloff * c.w, 1.0) * ndl;

			dlightSum += (c.rgb / 255.0) * atten;
		}

		dlightSum = min(dlightSum, vec3(1.5));
		color.rgb = color.rgb * (vec3(1.0) + dlightSum) + prev.rgb * dlightSum * 0.08;
	}
	else
	{
		// one combined light (r_dynamicLight 1) or one pass per light (2);
		// unused entries are 0. Clamped like the 8-bit framebuffer after each pass.
		for (int i = 0; i < 8; i++)
		{
			color.rgb = min(color.rgb * (vec3(1.0) + fragDlight[i]), vec3(1.0));
		}
	}

	outColor = color;
}
