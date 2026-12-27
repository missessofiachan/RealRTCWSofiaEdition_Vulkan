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
