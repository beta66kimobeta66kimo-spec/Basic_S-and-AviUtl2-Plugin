# Build Basic_S on Windows x64 · 本機建置

Install Visual Studio 2026 Build Tools with Desktop development with C++, a Windows SDK including C++/WinRT, and CMake with the Visual Studio 18 2026 generator. Use a short local path and a separate output directory. No AviUtl2 installation, login, API key or video encoder is needed for the standalone build.

~~~powershell
cmake -S . -B out -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON
cmake --build out --config Release --parallel 4
ctest --test-dir out -C Release --output-on-failure
.\out\Release\BasicS.exe
~~~

Use Debug in both commands for a debug test run. The three historical government CSVs are deliberately absent. PhaseGPublicDataTests is built but registered only when BASICS_PUBLIC_FIXTURES points to an independently obtained, authorized directory containing the exact reference files. Never substitute patient data. Private benchmark targets are omitted. Plug-in deployment is opt-in.

請使用上述工具鏈和獨立輸出目錄。切換 Debug 時建置與測試要使用相同組態。三份歷史資料未隨附，外部資料測試預設不登錄。啟動後依[入門範例](docs/getting-started/README.md)核對結果。

## Historical plug-ins

The default build retains both discontinued AviUtl2 targets for compatibility. Use -DBASIC_S_BUILD_LEGACY_PLUGINS=OFF for a standalone-only build. The host application is separate. Manual deployment requires an explicit BASIC_S_AVIUTL2_PLUGIN_DIRECTORY and the DeployDataVisualization target. No binaries are published by these steps.

預設保留兩個已停止維護的外掛建置目標，可關閉。既有預發行不變，不會自動安裝或發布。
