$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
# Compilação independente dos recursos visuais e das gravações do servidor.
Get-Content ui.rc -Encoding utf8 | Where-Object {
  $_ -notmatch '^\d+ (BITMAP|ICON) ' -and $_ -notmatch '^\d+ RCDATA ".*\.(wav|exe)"'
} | Set-Content local.rc -Encoding utf8
zig rc /fo local.res local.rc
if ($LASTEXITCODE) { throw "Erro nos recursos" }
zig cc -target x86_64-windows-gnu -mcpu=baseline -Os -DCJSON_NESTING_LIMIT=32 -c cJSON.c -o cJSON.o
if($LASTEXITCODE){throw "Falha no leitor JSON"}
zig cc -target x86_64-windows-gnu -mcpu=baseline -Os -c qrcodegen.c -o qr.o
if($LASTEXITCODE){throw "Falha no gerador de QR Code"}
zig cc -target x86_64-windows-gnu -mcpu=baseline -DRADAR_LOCAL local.res cJSON.o qr.o radar.cpp -std=c++17 -Os -fno-exceptions -fno-rtti -fno-threadsafe-statics -s "-Wl,/subsystem:windows" -luser32 -lgdi32 -lshell32 -ladvapi32 -lwinmm -luuid -lcrypt32 -lbcrypt -o RadarLocal.exe
if($LASTEXITCODE){throw "Falha na compilação"}
