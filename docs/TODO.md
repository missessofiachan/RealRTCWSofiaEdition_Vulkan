# Sofia Edition TODOs

## Vulkan Renderer

- [x] **ET SP / Wolf:ET `.shadow` Model Decal Shaders (Opel Blitz / Tanks):** fixed in `R_LoadModelShadow()` (`code/renderer_vk/tr_model.c`).
  - Root cause: `R_LoadModelShadow()` (`code/renderer_vk/tr_model.c:94`) reads Wolf:ET `.shadow` files (for example `models/mapobjects/blitz_sd/blitzbody.shadow` -> `models/mapobjects/tanks_sd/shadow_tank`), which OpenGL1 ignores. In ET SP, `models/mapobjects/tanks_sd/shadow_tank.jpg` exists (black corners, bright center intended for `blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR`) with no `.shader` script, so `R_FindShader(..., LIGHTMAP_NONE)` synthesizes an opaque `CGEN_LIGHTING_DIFFUSE` shader with no `polygonOffset` and no `blendFunc`, rendering pure black z-fighting triangles under the truck.
  - Planned fix: in `R_LoadModelShadow()` / `tr_shader.c`, synthesize a `polygonOffset` + `blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR` + `rgbGen identity` decal shader when a `.shadow` references a raw image without a shader script, or skip `.shadow` projection when the resolved shader is an opaque auto-generated shader.

- [ ] **Hybrid Hardware Ray-Traced Shadows (`r_rtShadows` Phase 2):**
  - Phase 1 static BSP world BLAS/TLAS (`VK_KHR_ray_query` + `VK_KHR_acceleration_structure`) is implemented behind `r_rtShadows` (off by default).
  - Phase 2: append per-frame dynamic `MDS` NPCs, `MD3`/`MDC` props, and moving doors (`bmodels[1..]`) into a 2-mask TLAS (`mask 0x02`) and add sun/directional shadows across all static world surfaces so characters and props cast grounded shadows on every map.

- [x] **Quarter-Res Reversed-Z SSAO (`r_ssao`, `r_ssao_intensity`, `r_ssao_radius`)** — implemented in `code/renderer_vk/` (opt-in `r_ssao 1`, MSAA-aware, bilateral blur, viewmodel/sky guards, applied before translucent passes).
  - **Depth source:** Reuse the opaque-only reversed-Z depth copy (`vk.softDepthImage`) captured before translucent passes so smoke, flames, fog, and 2D HUD are never darkened.
  - **Quality & performance:** Half-resolution SSAO pass + depth-aware bilateral blur to keep doorway/pillar edges crisp without haloing.
  - **RTCW-specific guards:**
    - Mask out the `RF_DEPTHHACK` viewmodel depth range so first-person weapons/hands do not cast dark halos onto nearby walls.
    - Skip skybox depth (`depth == 0.0` in reversed-Z).
    - Tune default intensity subtly so it grounds crates, wall seams, and NPC feet without crushing baked lightmaps.
  - **CVars (auto-on in `cvar_sofia_manifest.h`):** `r_ssao` (`1`), `r_ssao_intensity`, `r_ssao_radius`.

- [ ] **NPC & World Prop Shadows (`cg_shadows 2` Stencil Volumes / Vulkan Soft Shadow Maps):**
  - **Stencil shadow volumes (`cg_shadows 2`):** Currently defaulted to `1` (GL1 blob parity); investigate/fix `cg_shadows 2` stencil shadow volumes (`RB_ShadowTessEnd` / `VK_DrawShadowVolume` / `VK_DrawShadowFinish`) for `MDS` NPCs and `MD3`/`MDC` world props.
  - **Modern Vulkan Shadow Mapping (`r_vkShadows`, `r_vkShadowRes`):**
    - Add a dedicated depth-only shadow map pass rendering `MDS` characters, `MD3`/`MDC` world props, and static world occluders from the map's sun/lightgrid direction (plus optional local dlight shadows).
    - Sample with PCF (Percentage-Closer Filtering) in the world/model fragment shaders so NPCs and props cast soft, grounded shadows onto floors and walls without stencil volume artifacts.
    - Exclude `RF_DEPTHHACK` first-person viewmodels from casting shadows onto world geometry.

- [x] **Per-Pixel Dynamic Lights on Models & Weapons (`r_dlightMode 2`)** — implemented in `tr3d_model_dlight.frag.glsl` for `MDS`, `MD3`, and `MDC` entities (`r_dlightMode 2` default on).
  - Extend per-pixel radial HDR dynamic lighting (`r_dlightMode`) to `MD3`, `MDC`, and `MDS` entities (`tr3d_md3*.vert` / `tr3d_skin*.vert` + fragment shaders) so torchlight, muzzle flashes, and explosions wrap smoothly across viewmodels, weapons, and NPCs.

- [ ] **Filmic Tone Mapping (`r_tonemap`: ACES / AgX)**
  - Add optional filmic tonemapping in `gamma.frag.glsl` paired with the 16-bit HDR scene target (`r_hdr 1`) and Bloom (`r_bloom 1`) so bright flamethrower blasts, explosions, and sunlit snow roll off smoothly without hard-clipping to flat white.

- [ ] **Normal & Specular Mapping for Stone, Metal & Weapons**
  - Support optional `*_n` normal maps (or auto-derived micro-normals from albedo at load time) combined with `r_dlightMode` so castle stonework, metal doors, and weapon barrels catch crisp directional highlights.

- [ ] **Enhanced Water & Wet Surface Reflections (Fresnel + Ripples / SSR)**
  - Add animated surface ripples, Fresnel sky/environment reflections, and depth-based water absorption/clarity (reusing `vk.softDepthImage`) for canals, crypt water, and rain-slicked floors.

- [ ] **Screen-Space Light Shafts (God Rays)**
  - Add a lightweight half-res radial scatter pass using the reversed-Z depth buffer and map sun/window light directions for atmospheric beams in castle halls, crypts, and courtyards.

- [ ] **Heat-Haze & Underwater Distortion**
  - Add subtle screen-space refraction in `gamma.frag.glsl` when underwater or near active fire/flamethrower effects with zero extra geometry passes.
