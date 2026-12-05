# KyberSlash 專案

基礎程式用公開整數做兩批除法，觀察同一算式在不同輸入下的執行時間。`baseline(x)` 回傳 `x / 97` 的整數商，例如輸入 `96`、`97`、`98` 分別得到 `0`、`1`、`1`。

## 執行基礎計時

需要 CMake 3.16 或更新版本及支援 C++17 的編譯器。以下是 Windows 上使用 Visual Studio 產生器的指令。

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\toy_benchmark.exe
.\build\Release\toy_benchmark.exe | Set-Content -Encoding ascii .\results\baseline.csv
```

若使用 GCC 與 Ninja，可改用以下指令。

```powershell
cmake -S . -B build/gcc -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build/gcc
.\build\gcc\toy_benchmark.exe | Set-Content -Encoding ascii .\results\baseline.csv
```

也可在 **x64 Native Tools Command Prompt for VS 2022** 中直接編譯。

```bat
mkdir build\direct
cd build\direct
cl /nologo /std:c++17 /O2 /W4 /EHsc ..\..\src\benchmark.cpp ..\..\src\baseline.cpp /Fe:toy_benchmark.exe
toy_benchmark.exe > ..\..\results\baseline.csv
cd ..\..
```

每輪各測一批小整數與大整數，共 20 輪，並交替測量順序。CSV 的 `total_ns` 是整批迴圈的耗時。用 `total_ns / count` 算出每筆的平均耗時，再比較兩組跨輪的中位數。`checksum` 是各批商數的總和，可用來確認各輪計算一致。

編譯器可能把固定除數轉成其他指令。計時結果反映這次編譯與執行環境，包含迴圈開銷及系統雜訊。
