# Builds and gathers the DLLs that the DLSS and XeSS 3D scaling modes load at run time (Windows x86_64).
#
#   traidot_ngx.dll  - our bridge to NVIDIA NGX (drivers/ngx/ngx_bridge.cpp), built here with MSVC against
#                      NVIDIA's DLSS SDK, whose static library is MSVC-only and whose licence keeps it out of
#                      this repository.
#   nvngx_dlss.dll   - NVIDIA's DLSS runtime, copied from the same SDK (lib/Windows_x86_64/rel).
#   libxess.dll      - Intel's XeSS runtime, copied from the XeSS SDK (bin); same version as thirdparty/xess.
#   amd_fidelityfx_loader_vk.dll, amd_fidelityfx_upscaler_vk.dll - AMD's signed Vulkan FidelityFX API loader and
#                      upscaler runtime (FSR 4.1.2 / 3.1.6 / 2), copied from FidelityFX SDK 2.4.0
#                      (Kits/FidelityFX/signedbin).
#
# The engine looks for them beside its executable (editor, exported game) and in the project's folder.
#
#   powershell -ExecutionPolicy Bypass -File misc/scripts/build_upscaler_dlls.ps1 `
#       -DlssSdk C:/sdk/DLSS -XessSdk C:/sdk/XeSS_SDK -FsrSdk C:/sdk/fidelityfx-2.4.0 -OutDir bin
#
# Either SDK may be left out; that mode then stays unavailable (it falls back to FSR 2).

param(
	[string]$DlssSdk = "",
	[string]$XessSdk = "",
	[string]$FsrSdk = "",
	[string]$OutDir = (Join-Path $PSScriptRoot "..\..\bin")
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
New-Item -ItemType Directory -Force $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path

if ($DlssSdk -ne "") {
	$DlssSdk = (Resolve-Path $DlssSdk).Path
	$ngxLib = Join-Path $DlssSdk "lib\Windows_x86_64\x64\nvsdk_ngx_s.lib"
	$runtime = Join-Path $DlssSdk "lib\Windows_x86_64\rel\nvngx_dlss.dll"
	foreach ($f in @((Join-Path $DlssSdk "include\nvsdk_ngx.h"), $ngxLib, $runtime)) {
		if (-not (Test-Path $f)) { throw "DLSS SDK: $f not found." }
	}

	$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
	if (-not (Test-Path $vswhere)) { throw "vswhere.exe not found: install Visual Studio (or its Build Tools) with the C++ workload." }
	$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
	if (-not $vs) { throw "No Visual Studio with the x64 C++ tools found." }
	$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"

	$obj = Join-Path $env:TEMP "traidot_ngx_build"
	New-Item -ItemType Directory -Force $obj | Out-Null
	$src = Join-Path $root "drivers\ngx\ngx_bridge.cpp"
	$inc = Join-Path $DlssSdk "include"
	$vk = Join-Path $root "thirdparty\vulkan\include"
	$dll = Join-Path $OutDir "traidot_ngx.dll"
	# /MT: nvsdk_ngx_s.lib is built against the static CRT. NGX reads the registry (advapi32) and its log names the
	# window's process (user32); D3D12 and Vulkan are reached through the engine's device and vkGetInstanceProcAddr.
	$cl = "cl /nologo /O2 /MT /EHsc /LD /utf-8 /DNGX_BRIDGE_BUILD_DLL /I`"$inc`" /I`"$vk`" /Fo`"$obj\\`" `"$src`" " +
		"/link /NOLOGO `"$ngxLib`" advapi32.lib user32.lib /OUT:`"$dll`" /IMPLIB:`"$obj\traidot_ngx.lib`" /PDB:`"$obj\traidot_ngx.pdb`""
	cmd /c "`"$vcvars`" >nul && $cl"
	if ($LASTEXITCODE -ne 0) { throw "Building traidot_ngx.dll failed." }
	Copy-Item $runtime $OutDir -Force
	Write-Host "DLSS: $dll and nvngx_dlss.dll in $OutDir"
}

if ($XessSdk -ne "") {
	$XessSdk = (Resolve-Path $XessSdk).Path
	$xess = Join-Path $XessSdk "bin\libxess.dll"
	if (-not (Test-Path $xess)) { throw "XeSS SDK: $xess not found." }
	Copy-Item $xess $OutDir -Force
	Write-Host "XeSS: libxess.dll in $OutDir"
}

if ($FsrSdk -ne "") {
	$FsrSdk = (Resolve-Path $FsrSdk).Path
	foreach ($name in @("amd_fidelityfx_loader_vk.dll", "amd_fidelityfx_upscaler_vk.dll")) {
		$src = Join-Path $FsrSdk "Kits\FidelityFX\signedbin\$name"
		if (-not (Test-Path $src)) { throw "FidelityFX SDK: $src not found." }
		Copy-Item $src $OutDir -Force
		Write-Host "FSR: $name in $OutDir"
	}
	$license = Join-Path $FsrSdk "Kits\FidelityFX\docs\license.md"
	if (Test-Path $license) { Copy-Item $license (Join-Path $OutDir "amd-fidelityfx-LICENSE.md") -Force }
}
