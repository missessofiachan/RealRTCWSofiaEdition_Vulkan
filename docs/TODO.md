# Sofia Edition TODOs

## Vulkan Renderer

- [x] **Microsecond Frame Pacing (`com_microFramePacing 1`):** implemented in `Com_Frame()` (`code/qcommon/common.c`) using `Sys_Microseconds()` for exact 144/165/240 Hz frame pacing.

- [x] **Vulkan Mipmap LOD Bias (`r_mipLodBias -0.35`):** implemented in `VK_CreateMipSampler()` (`code/renderer_vk/vulkan/vk.c`) with automatic `r_scale` supersampling bias and live reload.

- [x] **ET SP / Wolf:ET `.shadow` Model Decal Shaders (Opel Blitz / Tanks):** fixed in `R_LoadModelShadow()` (`code/renderer_vk/tr_model.c`).
  - Root cause: `R_LoadModelShadow()` (`code/renderer_vk/tr_model.c:94`) reads Wolf:ET `.shadow` files (for example `models/mapobjects/blitz_sd/blitzbody.shadow` -> `models/mapobjects/tanks_sd/shadow_tank`), which OpenGL1 ignores. In ET SP, `models/mapobjects/tanks_sd/shadow_tank.jpg` exists (black corners, bright center intended for `blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR`) with no `.shader` script, so `R_FindShader(..., LIGHTMAP_NONE)` synthesizes an opaque `CGEN_LIGHTING_DIFFUSE` shader with no `polygonOffset` and no `blendFunc`, rendering pure black z-fighting triangles under the truck.
  - Planned fix: in `R_LoadModelShadow()` / `tr_shader.c`, synthesize a `polygonOffset` + `blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR` + `rgbGen identity` decal shader when a `.shadow` references a raw image without a shader script, or skip `.shadow` projection when the resolved shader is an opaque auto-generated shader.

- [ ] **Shadow Modes (Beyond Default Blob Shadows `cg_shadows 1`):**
  - **Vulkan Soft Shadow Maps (`r_vkShadows`, `r_vkShadowRes`):** Scaffolded (`D32_SFLOAT` pass + 9-tap PCF composite, defaulted off `0`); debug why projected shadows are not visibly darkening world/entity surfaces (verify `shadowViewProj` Z/Y convention, `invViewProj` reversed-Z world reconstruction, and entity caster recording).
  - **Stencil Shadow Volumes (`cg_shadows 2`):** Defaulted to `1` (GL1 blob parity); debug `RB_ShadowTessEnd` / `VK_DrawShadowVolume` / `VK_DrawShadowFinish` under reversed-Z depth/stencil.
  - **Hybrid Hardware Ray-Traced Shadows (`r_rtShadows` Phase 2):** Phase 1 static BSP BLAS/TLAS (`VK_KHR_ray_query` + `VK_KHR_acceleration_structure`) is implemented (defaulted off `0`); add dynamic `MDS` NPCs, `MD3`/`MDC` props, and moving doors (`bmodels[1..]`) plus directional sun rays.

- [ ] **Post-Processing Tuning & Fixes (Bloom, CAS Sharpening, Reversed-Z SSAO):**
  - **Bloom (`r_bloom`, `r_bloom_threshold`, `r_bloom_intensity`):** Implemented as a quarter-res extract + separable blur composite, but still too subtle in-game; upgrade to a Quake3e-style progressive 4-5 mip pyramid (`r_bloom_passes`, `r_bloom_reflection`) with soft-knee threshold so torches, flames, muzzle flashes, and stained glass glow clearly.
  - **Contrast Adaptive Sharpening (`r_vkSharpen`):** Implemented in `gamma.frag.glsl` in display space, but barely noticeable at current tuning; verify tap radius/contrast curve and make the sharpening visibly crisp at 1440p/4K.
  - **Reversed-Z SSAO (`r_ssao 0/1/2/3`, `r_ssao_intensity`, `r_ssao_radius`):** Implemented with low/med/high resolution tiers (defaulted off `0`), but needs better visual contrast and lower GPU cost at 4K MSAA before enabling by default.


- [x] **Per-Pixel Dynamic Lights on Models & Weapons (`r_dlightMode 2`):** implemented in `tr3d_model_dlight.frag.glsl` for `MDS`, `MD3`, and `MDC` entities (`r_dlightMode 2` default on).
  - Extend per-pixel radial HDR dynamic lighting (`r_dlightMode`) to `MD3`, `MDC`, and `MDS` entities (`tr3d_md3*.vert` / `tr3d_skin*.vert` + fragment shaders) so torchlight, muzzle flashes, and explosions wrap smoothly across viewmodels, weapons, and NPCs.

- [ ] **Filmic Tone Mapping (`r_tonemap`: ACES / AgX)**
  - Add optional filmic tonemapping in `gamma.frag.glsl` paired with the 16-bit HDR scene target (`r_hdr 1`) and Bloom (`r_bloom 1`) so bright flamethrower blasts, explosions, and sunlit snow roll off smoothly without hard-clipping to flat white.

- [ ] **Normal & Specular Mapping for Stone, Metal & Weapons**
  - Support optional `*_n` normal maps (or auto-derived micro-normals from albedo at load time) combined with `r_dlightMode` so castle stonework, metal doors, and weapon barrels catch crisp directional highlights.

- [ ] **Enhanced Water & Wet Surface Reflections (Fresnel + Ripples / SSR)**
  - Add animated surface ripples, Fresnel sky/environment reflections, and depth-based water absorption/clarity (reusing `vk.softDepthImage`) for canals, crypt water, and rain-slicked floors.

- [ ] **Screen-Space Light Shafts (God Rays)**
  - Add a lightweight half-res radial scatter pass using the reversed-Z depth buffer and map sun/window light directions for atmospheric beams in castle halls, crypts, and courtyards.

- [ ] **Fast GPU Depth-Tested Light Flares (`r_flares 1`):**
  - Port Quake3e `renderervk` GPU occlusion-tested light flares (using Vulkan occlusion queries or `vk.softDepthImage` instead of the commented-out `glReadPixels`) so castle sconces, torches, and streetlamps bloom and fade smoothly behind pillars/walls/NPCs.

- [ ] **Per-Pixel Dynamic Light Tuning (`r_dlightIntensity`, `r_dlightSaturation`):**
  - Expose `r_dlightIntensity` and `r_dlightSaturation` in `tr3d_lm_dlight.frag.glsl` and `tr3d_model_dlight.frag.glsl` (from Quake3e) to dial in torchlight and muzzle-flash warmth without clipping.

- [ ] **Live `r_ext_multisample` / `r_scale` Scene-Target Rebuild:**
  - Port ET:Legacy's `0d6239307` split between swapchain and scene-target recreation so changing MSAA or `r_scale` rebuilds only scene targets and pipelines in ~50 ms instead of a full `vid_restart`.

- [ ] **Heat-Haze & Underwater Distortion**
  - Add subtle screen-space refraction in `gamma.frag.glsl` when underwater or near active fire/flamethrower effects with zero extra geometry passes.
