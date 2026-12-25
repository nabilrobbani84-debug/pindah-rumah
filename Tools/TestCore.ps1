# Membangun dan menguji PRSimCore tanpa Unreal di Windows. Butuh CMake dan Visual Studio (workload C++).
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$build = Join-Path $root 'out\core'
cmake -S "$root\Tests\Standalone" -B $build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build $build --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
ctest --test-dir $build -C Release --parallel 8 --output-on-failure
exit $LASTEXITCODE
