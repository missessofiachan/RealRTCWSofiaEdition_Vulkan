#version 450

// Multiplicative composite of blurred half-res SSAO onto the opaque scene.

layout(set = 0, binding = 0) uniform sampler2D uSSAO;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main()
{
	float ao = texture(uSSAO, fragUV).r;
	outColor = vec4(vec3(ao), 1.0);
}
