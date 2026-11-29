$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
& python (Join-Path $PSScriptRoot 'preparar.py')
if ($LASTEXITCODE -ne 0) { throw 'No se pudieron preparar las pruebas.' }
$testPath = Join-Path $projectRoot 'build/bomba-tests'
# Compila el driver real con dobles de GPIO; no expone dispositivos físicos al contenedor.
$testScript = @'
set -eu
apk add --no-cache g++ >/dev/null
for flags in "0 0 0 0" "1 0 0 0" "0 1 0 0" "0 0 1 0" "1 1 1 0" "1 1 1 1"; do
  set -- $flags
  g++ -std=c++17 -Wall -Wextra -Werror -I/tests -DTEST_ENABLED=$1 -DMANUAL_ENABLED=$2 -DAUTOMATIC_ENABLED=$3 -DACTIVE_LEVEL=$4 /tests/bomba.spec.cpp -o /tmp/bomba-test
  /tmp/bomba-test
done
echo "Seis escenarios de bomba verificados"
'@
& docker run --rm --mount "type=bind,source=$testPath,target=/tests,readonly" alpine:3.22 sh -c $testScript
if ($LASTEXITCODE -ne 0) { throw 'Falló una prueba nativa de bomba.' }
