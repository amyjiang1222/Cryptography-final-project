# KyberSlash 專案

本專案以公開整數運算比較除法基準與等價替代算式，觀察編譯後的指令與計時分布。目前的執行檔只用於確認建置流程。

## 建置骨架

需要 CMake 3.16 或更新版本及支援 C++17 的編譯器。以下是 Windows 上使用 Visual Studio 產生器的指令。

```powershell
cmake -S . -B build
cmake --build build --config Debug
.\build\Debug\toy_benchmark.exe
```
