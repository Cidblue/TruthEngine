@echo off
"d:\C\Dev\TruthEngine\bin_truth_engine_test.exe" > "d:\C\Dev\TruthEngine\test_full.txt" 2>&1
echo EXIT:%ERRORLEVEL% >> "d:\C\Dev\TruthEngine\test_full.txt"