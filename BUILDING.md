# Windows 建置 / Windows build

使用 Windows x64、Visual Studio 2026 Build Tools 的 C++ 桌面工作負載、Windows SDK 及 CMake。CMakeLists 宣告最低 3.20，實際版本還需支援所選 Visual Studio generator。下列命令從完整來源目錄執行，選用不存在的新輸出目錄。不要部署至 AviUtl2。英文環境命令相同。

```powershell
$build = Join-Path (Split-Path -Parent $PWD.Path) ('basic-verify-' + (Get-Date -Format yyyyMMddHHmmss))
if (Test-Path $build) { throw 'Choose a new path' }
cmake -G "Visual Studio 18 2026" -A x64 -S . -B $build -DBUILD_TESTING=ON
if ($LASTEXITCODE) { throw 'configure' }
foreach ($cfg in 'Release','Debug') {
  cmake --build $build --config $cfg --parallel 4
  if ($LASTEXITCODE) { throw 'build' }
  ctest --test-dir $build -C $cfg --output-on-failure
  if ($LASTEXITCODE) { throw 'regression' }
}
& "$build/Release/StatisticalEngineTests.exe" --completion-order
if ($LASTEXITCODE) { throw 'completion order' }
```

The executable is `Release/BasicS.exe` under the new directory. Build only the desktop target with `cmake --build $build --config Release --target BasicSStandalone`. Do not run DeployDataVisualization. For the optional documentation audit run `python tools/check_docs.py` in a full evidence checkout.

來源快照至少需 CMakeLists.txt、include、src、tests 與 docs/research/benchmarks/{phase_g,public_data} 中的建置來源及測試資料。可用 [獨立驗證工具](tools/verify_clean.py) 複製白名單檔案至全新外部路徑。原工作樹有未追蹤程式，只有 Git 歷史不代表本次輸入。使用者電腦既有工具鏈的隔離目錄測試仍需另機驗證 SDK、字型、執行階段與權限。
