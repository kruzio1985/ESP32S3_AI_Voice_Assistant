Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$env:IDF_PYTHON_ENV_PATH = 'C:\Espressif\python_env\idf5.3_py3.11_env'
$env:IDF_PATH = 'C:\Espressif\frameworks\esp-idf-v5.3.1'
$env:PATH = 'C:\Espressif\tools\cmake\3.24.0\bin;C:\Espressif\tools\ninja\1.11.1;C:\Espressif\tools\idf-exe\1.0.3;C:\Espressif\tools\xtensa-esp-elf\esp-13.2.0_20240530\xtensa-esp-elf\bin;' + $env:PATH

Set-Location 'C:\ESP32Projects\esp_ai_speaker'
Write-Output "Using python: $env:IDF_PYTHON_ENV_PATH\Scripts\python.exe"
& "$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe" "$env:IDF_PATH\tools\idf.py" fullclean
& "$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe" "$env:IDF_PATH\tools\idf.py" build
