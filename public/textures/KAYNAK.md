# Texture sources

All photo textures here are from [Poly Haven](https://polyhaven.com) and licensed [CC0](https://polyhaven.com/license) (public domain). They are the 1K sets, re-encoded to WebP.

| Files | Poly Haven asset | Author | Used for |
| --- | --- | --- | --- |
| `tas_duvar_diff/nor/arm.webp` | [castle_wall_slates](https://polyhaven.com/a/castle_wall_slates) | Rob Tuytel | Basalt walls and houses (recoloured to grey), limestone |
| `arnavut_kaldirimi_diff/nor/arm.webp` | [cobblestone_floor_08](https://polyhaven.com/a/cobblestone_floor_08) | Rob Tuytel | Street paving, avenues |
| `cakil_diff/nor/arm.webp` | [cobblestone_02](https://polyhaven.com/a/cobblestone_02) | Amal Kumar | Terrain ground |

`diff` is the colour map, `nor` the OpenGL normal map, and `arm` packs ambient occlusion (red), roughness (green) and metalness (blue). Colour variants are made at load time with a CSS filter (`src/world/textures.ts`).
Fabric, ablak stone, wood, kilim and the other textures are generated in code.
