# Sofia Edition TODOs

## Vulkan Renderer

- [ ] **Half-Res Reversed-Z SSAO (`r_ssao`, `r_ssao_intensity`, `r_ssao_radius`)**
  - **Depth source:** Reuse the opaque-only reversed-Z depth copy (`vk.softDepthImage`) captured before translucent passes so smoke, flames, fog, and 2D HUD are never darkened.
  - **Quality & performance:** Half-resolution SSAO pass + depth-aware bilateral blur to keep doorway/pillar edges crisp without haloing.
  - **RTCW-specific guards:**
    - Mask out the `RF_DEPTHHACK` viewmodel depth range so first-person weapons/hands do not cast dark halos onto nearby walls.
    - Skip skybox depth (`depth == 0.0` in reversed-Z).
    - Tune default intensity subtly so it grounds crates, wall seams, and NPC feet without crushing baked lightmaps.
  - **CVars (auto-on in `cvar_sofia_manifest.h`):** `r_ssao` (`1`), `r_ssao_intensity`, `r_ssao_radius`.

- [ ] **NPC & World Prop Shadows (`r_shadows` / Vulkan Soft Shadow Maps)**
  - **Quick parity (`r_shadows 2` / `3`):** Verify and enable stencil shadow volumes (`VK_DrawShadowVolume`) and projection shadows for `MDS` NPCs and `MD3`/`MDC` world props.
  - **Modern Vulkan Shadow Mapping (`r_vkShadows`, `r_vkShadowRes`):**
    - Add a dedicated depth-only shadow map pass rendering `MDS` characters, `MD3`/`MDC` world props, and static world occluders from the map's sun/lightgrid direction (plus optional local dlight shadows).
    - Sample with PCF (Percentage-Closer Filtering) in the world/model fragment shaders so NPCs and props cast soft, grounded shadows onto floors and walls without stencil volume artifacts.
    - Exclude `RF_DEPTHHACK` first-person viewmodels from casting shadows onto world geometry.
