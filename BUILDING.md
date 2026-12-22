# Build and run on Windows x64

Use a complete source tree, Visual Studio 2026 Build Tools with Desktop development with C++, the Windows SDK and CMake supporting the Visual Studio 18 2026 generator. The project declares CMake 3.20 as a minimum and uses C++20. Check generator availability with `cmake --help`.

From the source root, run the PowerShell block below in a developer shell. It chooses an unused sibling directory, configures tests, builds Release and Debug, runs CTest in each and checks completion order. Stop at the first error. For the desktop target alone, run the configuration lines through the configure check, then the standalone command below the block.

Launch with `& "$build/Release/BasicS.exe"` in the same shell. Use a new project for the [smoke exercise](docs/getting-started/README.md). No plug-in deployment is required. Report generator, SDK, configuration, source revision and failing step if the build fails. Clean-machine verification remains open.

## Windows 建置 / Windows build

## GitHub Actions

[Windows CI](.github/workflows/ci.yml) 會在開啟或更新 PR、推送至 `master` 或 `feat/ci_test` 時執行。工作流程進入預設分支後，也可從 **Actions → Windows CI → Run workflow** 手動執行。

Debug 與 Release 各自建置 Windows x64 桌面程式、兩個外掛及測試，並執行完整 CTest（含 Core 與 Standalone 邊界檢查）。Release 另跑 `--completion-order`。失敗時可在對應組態的步驟查看錯誤輸出。CI 不會部署外掛或發布版本。

## 本機建置 / Local build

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
