param(
    [string]$Preset = "clang-debug"
)

cmake --preset $Preset
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

cmake --build --preset $Preset
exit $LASTEXITCODE
