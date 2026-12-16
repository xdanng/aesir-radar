$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
uv venv --python 3.13 .venv
uv pip install --python .venv/Scripts/python.exe pyinstaller==6.22.3 edge-tts==7.4.2 miniaudio==1.73
./.venv/Scripts/python.exe -m PyInstaller --onefile --noupx --noconsole --hidden-import=_cffi_backend -y --log-level WARN --name VozAesir gerar.py
if($LASTEXITCODE){throw "Falha no gerador de voz"}
zig rc /fo ui.res ui.rc
if($LASTEXITCODE){throw "Falha ao gerar recursos"}
zig cc -target x86_64-windows-gnu -mcpu=baseline -Os -DCJSON_NESTING_LIMIT=32 -c cJSON.c -o cJSON.o
if($LASTEXITCODE){throw "Falha no leitor JSON"}
zig cc -target x86_64-windows-gnu -mcpu=baseline -Os -c qrcodegen.c -o qr.o
if($LASTEXITCODE){throw "Falha no gerador de QR Code"}
zig cc -target x86_64-windows-gnu -mcpu=baseline ui.res cJSON.o qr.o radar.cpp -std=c++17 -Os -fno-exceptions -fno-rtti -fno-threadsafe-statics -s "-Wl,/subsystem:windows" -luser32 -lgdi32 -lshell32 -ladvapi32 -lwinmm -luuid -lcrypt32 -lbcrypt -o AesirRadar.exe
if($LASTEXITCODE){throw "Falha na compilação"}
