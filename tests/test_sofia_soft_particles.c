#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "renderer_vk/vulkan/vk_soft_particles_math.h"

#define TEST_GLS_SRC_ZERO             0x00000001UL
#define TEST_GLS_SRC_ONE              0x00000002UL
#define TEST_GLS_SRC_DST_COLOR        0x00000003UL
#define TEST_GLS_SRC_ALPHA            0x00000005UL
#define TEST_GLS_DST_ZERO             0x00000010UL
#define TEST_GLS_DST_ONE              0x00000020UL
#define TEST_GLS_DST_SRC_COLOR        0x00000030UL
#define TEST_GLS_DST_ONE_MINUS_SRC_CL 0x00000040UL
#define TEST_GLS_DST_ONE_MINUS_SRC_AL 0x00000060UL

static void test_range_clamping(void)
{
	assert(fabsf(VK_ClampSoftParticleRange(0.0f) - 24.0f) < 1e-6f);
	assert(fabsf(VK_ClampSoftParticleRange(-10.0f) - 24.0f) < 1e-6f);
	assert(fabsf(VK_ClampSoftParticleRange(NAN) - 24.0f) < 1e-6f);
	assert(fabsf(VK_ClampSoftParticleRange(1.0f) - 4.0f) < 1e-6f);
	assert(fabsf(VK_ClampSoftParticleRange(24.0f) - 24.0f) < 1e-6f);
	assert(fabsf(VK_ClampSoftParticleRange(256.0f) - 128.0f) < 1e-6f);
}

static void test_eligibility_and_blends(void)
{
	unsigned long alphaBlend = TEST_GLS_SRC_ALPHA | TEST_GLS_DST_ONE_MINUS_SRC_AL;
	unsigned long addBlend   = TEST_GLS_SRC_ONE | TEST_GLS_DST_ONE;
	unsigned long subBlend   = TEST_GLS_SRC_ZERO | TEST_GLS_DST_ONE_MINUS_SRC_CL;
	unsigned long multBlend  = TEST_GLS_SRC_DST_COLOR | TEST_GLS_DST_ZERO;

	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 0, 0, 0, alphaBlend) == 0);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 0, 0, 0, addBlend) == 1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 0, 0, 0, subBlend) == 1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 0, 0, 0, multBlend) == 2);

	/* Exclusions */
	assert(VK_SoftParticleCheckEligible(0, 0, 1, 1, 0, 0, 0, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 1, 1, 1, 0, 0, 0, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 0, 1, 0, 0, 0, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 0, 0, 0, 0, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 1, 0, 0, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 1, 0, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 1, 0, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 1, 0, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 0, 1, 0, alphaBlend) == -1);
	assert(VK_SoftParticleCheckEligible(1, 0, 1, 1, 0, 0, 0, 0, 0, 1, alphaBlend) == -1);
}

static void test_reversed_z_and_fade(void)
{
	const float zNear = 4.0f;
	const float zFar  = 16384.0f;
	const float p10   = zNear / (zFar - zNear);
	const float p14   = (zNear * zFar) / (zFar - zNear);
	float dNear       = VK_SoftParticleReversedZDist(p14, p10, 1.0f);
	float dFar        = VK_SoftParticleReversedZDist(p14, p10, 0.0f);
	float prev        = -1.0f;
	float delta;

	assert(fabsf(dNear - zNear) < 1e-2f);
	assert(fabsf(dFar - zFar) < 1.0f);

	assert(VK_SoftParticleComputeFade(100.0f, 100.0f, 24.0f, 4.0f, 16.0f) == 0.0f);
	assert(VK_SoftParticleComputeFade(90.0f, 100.0f, 24.0f, 4.0f, 16.0f) == 0.0f);
	assert(fabsf(VK_SoftParticleComputeFade(124.0f, 100.0f, 24.0f, 4.0f, 16.0f) - 1.0f) < 1e-6f);

	for (delta = 0.0f; delta <= 24.0f; delta += 2.0f)
	{
		float f = VK_SoftParticleComputeFade(100.0f + delta, 100.0f, 24.0f, 4.0f, 16.0f);
		assert(f >= prev);
		prev = f;
	}
}

int main(void)
{
	test_range_clamping();
	test_eligibility_and_blends();
	test_reversed_z_and_fade();
	printf("test_sofia_soft_particles: all tests passed!\n");
	return 0;
}
