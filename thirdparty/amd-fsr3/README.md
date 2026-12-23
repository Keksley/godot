FidelityFX SDK 2.4.0 headers for the AMD FSR upscaler
==================================================

Source: https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/v2.4.0

Headers: `include/ffx_api.h`, `include/ffx_api_types.h`, `include/vk/ffx_api_vk.h`
(from `Kits/FidelityFX/api/include/`) and `include/ffx_upscale.h` (from
`Kits/FidelityFX/upscalers/include/`, include paths adjusted to the flat layout).
They are under the MIT licence reproduced in `LICENSE.md` (the header files keep
their own copyright and permission notices).

The signed runtime libraries are NOT in this directory: the engine loads
`amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` of the same
SDK release from beside the executable (or from the project folder when run
from the editor). Those binaries are distributed under the AMD FidelityFX
binary redistribution licence in `LICENSE.md` / `THIRD_PARTY_NOTICES.md`; ship
both documents with the game.
