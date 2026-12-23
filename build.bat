@echo off
:: Truth Engine build script (direct gcc, no premake required)
:: Run from anywhere: d:\C\Dev\TruthEngine\build.bat
cd /d %~dp0

echo Building Truth Engine...
echo.

gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_bench.exe src\truth_bench.c src\truth_engine.c -lm
if errorlevel 1 goto error
echo [OK] bin_truth_bench.exe

gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_engine_test.exe src\truth_engine_test.c src\truth_engine.c src\sem_synonymy.c -lm
if errorlevel 1 goto error
echo [OK] bin_truth_engine_test.exe

gcc -O2 -Wall -Wextra -Iinclude -o bin_truth_verify.exe src\truth_verify.c src\truth_engine.c src\sem_synonymy.c -lm
if errorlevel 1 goto error
echo [OK] bin_truth_verify.exe

gcc -O2 -Wall -Wextra -Iinclude -o bin_sem_synonymy_test.exe src\sem_synonymy_test.c src\sem_synonymy.c -lm
if errorlevel 1 goto error
echo [OK] bin_sem_synonymy_test.exe

echo.
echo Build complete.
goto end

:error
echo.
echo BUILD FAILED.
:end