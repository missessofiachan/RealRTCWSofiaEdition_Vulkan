#ifndef VK_SOFT_PARTICLES_MATH_H
#define VK_SOFT_PARTICLES_MATH_H

#define VK_SOFT_PARTICLE_DEPTH_DEFAULT 24.0f
#define VK_SOFT_PARTICLE_DEPTH_MIN     4.0f
#define VK_SOFT_PARTICLE_DEPTH_MAX     128.0f
#define VK_SOFT_PARTICLE_NEAR_START    4.0f
#define VK_SOFT_PARTICLE_NEAR_FADE     16.0f

static inline float VK_ClampSoftParticleRange(float range)
{
	if (!(range > 0.0f))
	{
		return VK_SOFT_PARTICLE_DEPTH_DEFAULT;
	}
	if (range < VK_SOFT_PARTICLE_DEPTH_MIN)
	{
		return VK_SOFT_PARTICLE_DEPTH_MIN;
	}
	if (range > VK_SOFT_PARTICLE_DEPTH_MAX)
	{
		return VK_SOFT_PARTICLE_DEPTH_MAX;
	}
	return range;
}

static inline int VK_SoftParticleBlendModeFromBits(unsigned long src, unsigned long dst)
{
	if (src == 0x00000005UL) /* GLS_SRCBLEND_SRC_ALPHA */
	{
		return 0;
	}
	if (src == 0x00000002UL && /* GLS_SRCBLEND_ONE */
	    (dst == 0x00000020UL || dst == 0x00000040UL || dst == 0x00000060UL))
	{
		return 1;
	}
	if (src == 0x00000001UL && dst == 0x00000040UL) /* ZERO / ONE_MINUS_SRC_COLOR */
	{
		return 1;
	}
	if ((src == 0x00000003UL && dst == 0x00000010UL) || /* DST_COLOR / ZERO */
	    (src == 0x00000001UL && dst == 0x00000030UL))   /* ZERO / SRC_COLOR */
	{
		return 2;
	}
	return -1;
}

static inline int VK_SoftParticleCheckEligible(
    int isSoftSurf,
    int isNotSoft,
    int cvarEnabled,
    int frameKeepsDepth,
    int is2D,
    int isPortal,
    int clipPlaneEnabled,
    int depthMaskTrue,
    int polygonOffset,
    int sortBelowOrEqDecal,
    unsigned long stateBits)
{
	if (!isSoftSurf || isNotSoft || !cvarEnabled || !frameKeepsDepth || is2D || isPortal ||
	    clipPlaneEnabled || depthMaskTrue || polygonOffset || sortBelowOrEqDecal)
	{
		return -1;
	}
	return VK_SoftParticleBlendModeFromBits(stateBits & 0x0000000FUL, stateBits & 0x000000F0UL);
}

static inline float VK_SoftParticleReversedZDist(float proj14, float proj10, float depth)
{
	float denom = depth + proj10;
	if (denom < 1e-6f)
	{
		denom = 1e-6f;
	}
	return proj14 / denom;
}

static inline float VK_SoftParticleComputeFade(
    float sceneDist,
    float fragDist,
    float fadeRange,
    float nearStart,
    float nearFade)
{
	float dFade = (sceneDist - fragDist) / fadeRange;
	float nFade = (fragDist - nearStart) / nearFade;
	if (dFade < 0.0f) dFade = 0.0f;
	if (dFade > 1.0f) dFade = 1.0f;
	if (nFade < 0.0f) nFade = 0.0f;
	if (nFade > 1.0f) nFade = 1.0f;
	return dFade * nFade;
}

#endif /* VK_SOFT_PARTICLES_MATH_H */
