# Convenience wrapper for the isolated Rust toolchain and cached IDF on this PC.
# Run in a child shell: pwsh -NoProfile -File ./build-local.ps1
$ErrorActionPreference = 'Stop'
$r="$env:LOCALAPPDATA\HuePadRust"
$env:RUSTUP_HOME="$r\rustup"
$env:CARGO_HOME="$r\cargo"
$env:PATH="$env:CARGO_HOME\bin;$env:PATH"
$env:ESP_IDF_VERSION="6.1.1"
$i="$env:LOCALAPPDATA\esphome\Cache\idf"
$env:IDF_PATH="$i\frameworks\6.1.1"
$env:IDF_TOOLS_PATH=$i
$env:IDF_PYTHON_ENV_PATH="$i\penvs\6.1.1"
$env:ESP_ROM_ELF_DIR="$i\tools\esp-rom-elfs\20260528"
$env:PATH="$env:IDF_PYTHON_ENV_PATH\Scripts;$i\tools\cmake\4.0.3\bin;$i\tools\ninja\1.12.1;$i\tools\riscv32-esp-elf\esp-15.2.0_20251204\riscv32-esp-elf\bin;$env:PATH"

Set-Location -LiteralPath $PSScriptRoot
cargo fmt --check
if ($LASTEXITCODE) { throw 'Rust formatting check failed' }
cargo test --locked
if ($LASTEXITCODE) { throw 'Rust tests failed' }
cargo clippy --locked --release --target riscv32imac-unknown-none-elf -- -D warnings
if ($LASTEXITCODE) { throw 'Target lint failed' }
python "$env:IDF_PATH\tools\idf.py" build merge-bin
if ($LASTEXITCODE) { throw 'ESP-IDF build failed' }
Get-FileHash build/merged-binary.bin
