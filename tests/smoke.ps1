# Loads the packaged plugin outside of the game and calls the functions RED4ext needs to accept it.
param([Parameter(Mandatory)][string]$Package, [Parameter(Mandatory)][string]$Mock)

$ErrorActionPreference = 'Stop'
$dir = Join-Path (Resolve-Path $Package) 'red4ext/plugins/ModOrigins'

foreach ($file in 'ModOrigins.dll', 'names.json', 'LICENSE', 'THIRD_PARTY_LICENSES',
                  'Scripts/Api.reds', 'Scripts/Items.reds', 'Scripts/Module.reds', 'Scripts/Report.reds',
                  'Scripts/Settings.reds', 'Scripts/Text.reds', 'Scripts/Vehicles.reds') {
    if (-not (Test-Path (Join-Path $dir $file))) { throw "Missing in package: $file" }
}

# The report and the log show this version
$dllText = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes((Join-Path $dir 'ModOrigins.dll')))
$version = [regex]::Match((Get-Content (Join-Path $PSScriptRoot '../CMakeLists.txt') -Raw), 'project\(ModOrigins VERSION ([\d.]+)').Groups[1].Value
if (-not $dllText.Contains($version)) { throw "The plugin doesn't contain version $version" }

Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class Native {
    [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)]
    public static extern IntPtr LoadLibraryW(string path);
    [DllImport("kernel32", CharSet = CharSet.Ansi)]
    public static extern IntPtr GetProcAddress(IntPtr module, string name);
    public delegate uint SupportsFn();
    public delegate void QueryFn(IntPtr info);
}
"@

$log = Join-Path ([IO.Path]::GetTempPath()) "red4ext-$PID.log"
[Environment]::SetEnvironmentVariable('MOCK_RED4EXT_LOG', $log)
if ([Native]::LoadLibraryW((Resolve-Path $Mock).Path) -eq [IntPtr]::Zero) { throw "The stand-in for RED4ext can't be loaded" }

$dll = Join-Path $dir 'ModOrigins.dll'
$module = [Native]::LoadLibraryW($dll)
if ($module -eq [IntPtr]::Zero) {
    throw "The DLL can't be loaded, error $([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
}

foreach ($name in 'Main', 'Query', 'Supports') {
    if ([Native]::GetProcAddress($module, $name) -eq [IntPtr]::Zero) { throw "Missing export: $name" }
}

$supports = [Runtime.InteropServices.Marshal]::GetDelegateForFunctionPointer(
    [Native]::GetProcAddress($module, 'Supports'), [Type][Native+SupportsFn])
$query = [Runtime.InteropServices.Marshal]::GetDelegateForFunctionPointer(
    [Native]::GetProcAddress($module, 'Query'), [Type][Native+QueryFn])

# PluginInfo: SDK version (16 bytes), name, author, ...
$info = [Runtime.InteropServices.Marshal]::AllocHGlobal(256)
$query.Invoke($info)
$pluginName = [Runtime.InteropServices.Marshal]::PtrToStringUni([Runtime.InteropServices.Marshal]::ReadIntPtr($info, 16))
if ($pluginName -ne 'ModOrigins') { throw "Unexpected plugin name: $pluginName" }

"Loaded $pluginName, API version $($supports.Invoke()), $((Get-Item $dll).Length) bytes, SHA256 $((Get-FileHash $dll).Hash)"
"Addresses requested while loading: $(if (Test-Path $log) { (Get-Content $log) -join ', ' } else { 'none' })"
