# KyberSlash 時間側通道漏洞之重現與分析

密碼學導論第四組期末專題。主要研究對象是第 4.1 節的 **KyberSlash1 Decode**，第 4.2 節的四位元 Compress4 是延伸研究對象。兩個算術模型以 `Q = 3329`、`N = 256` 為參數，並用 `0` 至 `3328` 的公開係數做功能驗證。 [KyberSlash 論文](https://doi.org/10.46586/tches.v2025.i2.209-234)

## 專案結構

| 位置 | 用途 |
|---|---|
| `include/`、`src/` | Kyber 算術、驗證介面與 CLI |
| `tests/` | 自動化算術測試 |
| `analysis/` | Decode 驗證圖、既有計時 CSV 的統計與繪圖 |
| `tools/` | 公開整數加法計時檢查、Kyber 解碼計時（`kyber_timing`）、強制執行期除法的對照組（`runtime_div_timing`） |
| `docs/` | 漏洞原理、實驗設計、組員交接 |
| `assembly/`、`results/` | 研究資料保留目錄 |
| `Makefile` | C++17 建置、測試與執行 |

## Windows、WSL Ubuntu 與 VS Code

在 PowerShell 用 `wsl --list --verbose` 檢查 Ubuntu。在 VS Code 以 WSL 開啟儲存庫，從 Ubuntu 終端機執行：

```bash
uname -sm
g++ --version
make --version
make
make test
make run
./build/research/O0/kyberslash --decode 1000
./build/research/O0/kyberslash --decode 2496
./build/research/O0/kyberslash --decode 2497
./build/research/O0/kyberslash --compress4 1000
./build/research/O0/kyberslash --verify
```

Ubuntu 缺工具時，可自行執行 `sudo apt update` 及 `sudo apt install build-essential python3`。預設旗標為 `-std=c++17 -Wall -Wextra -Wpedantic -O0 -fno-lto`。例如 `make OPT=-O2` 會使用獨立的 `build/research/O2/`。 `make clean` 清除 `build/research/` 的建置產物。

`make test` 和 `--verify` 共用算術檢查。Decode 的獨立參考答案在 `833` 至 `2496`（含兩端）為 `1`，其餘合法輸入為 `0`。因此第二個解碼邊界應得到 `2496 → 1`、`2497 → 0`。兩個函式各檢查全部 3,329 種合法係數，合計另外檢查 17 個固定案例。輸出列出各函式及合計的總數、成功數與失敗數。`make test` 另外檢查 CLI 拒絕負數、`3329` 及含非數字字元的輸入，這些 CLI 測試獨立於算術計數。

## 分析既有 CSV

```bash
python3 analysis/plot_timing.py /path/to/timing_raw.csv --output results
```

在 Windows PowerShell 可改用 `python`。原始資料欄位為 `function,input,optimization,batch,iterations,total_ns,ns_per_call`，每個函式、最佳化等級和輸入組合至少需要兩筆資料。工具依輸入產生描述性統計與圖表。缺少 Matplotlib 時，可自行在 WSL 執行 `sudo apt install python3-matplotlib`，或使用已安裝套件的 Python。圖上的批次平均可能包含呼叫、迴圈與累加開銷，解讀時須考慮編譯器與環境。

[漏洞原理](docs/vulnerability.md) · [實驗設計](docs/experiment_design.md) · [組員交接](docs/team_handoff.md)

## 目前成果資料

在 WSL 專案目錄執行：

```bash
make test
make correctness
make timer-check
```

`make correctness` 產生 `results/correctness_results.csv`，欄位依序為 `coefficient,expected,actual,passed`，每個合法係數一列。`make timer-check` 編譯獨立的 `timer_check` 執行檔，用公開整數加法 `n + 17` 檢查 `steady_clock` 到 CSV 的流程。原始計時及實驗環境記錄寫入 `results/clock_check/`。兩個輸出目錄使用固定檔名，再次執行會更新同名資料。

在有 Matplotlib 的環境繪圖。WSL 用 `python3`，PowerShell 可用 `python`。

```bash
python3 analysis/plot_correctness.py
python3 analysis/plot_timing.py results/clock_check/timing_raw.csv
```

功能圖來自實際解碼結果，並標示 `832`、`833`、`2496`、`2497`。加法計時的原始批次及統計獨立存放。 報告用摘要、測試數字與建議圖說見[期末報告與簡報素材](docs/report_results.md)。

## Kyber 核心計時與對照組

`make kyber-timing` 編譯 `tools/kyber_timing.cpp`，並與獨立編譯的 `src/kyber_ops.cpp` 連結（`-fno-lto`，編譯器看不到函式內容），對 `kyber_decode` 測量 `832`、`833`、`2496`、`2497` 四個輸入。流程與 `timer-check` 相同：暖機 1,000 次、每個輸入 30 批、每批 10,000 次呼叫、每輪隨機打亂輸入順序（種子 2025），並在停錶後才核對加總。

```bash
make kyber-timing                  # 預設 -O0
make kyber-timing OPT=-Os
```

支援 `-O0`、`-O1`、`-O2`、`-O3`、`-Os`。每個選項各自寫入 `results/kyber_timing/timing_raw_<選項>.csv` 與 `environment_<選項>.txt`（例如 `timing_raw_Os.csv`），欄位與 `timer-check` 相同。再次執行同一選項會覆蓋同名檔案，要保留請先改名備份。繪圖時請為每個選項指定不同輸出資料夾，否則統計表與圖會互相覆蓋：

```bash
python3 analysis/plot_timing.py results/kyber_timing/timing_raw_O0.csv --output results/kyber_timing/O0
```

### 組合語言檢查

```bash
mkdir -p results/kyber_timing/asm
g++ -std=c++17 -Os -fno-lto -Iinclude -S src/kyber_ops.cpp -o results/kyber_timing/asm/kyber_ops_Os.s
grep -n -E '\b(idiv|div)' results/kyber_timing/asm/kyber_ops_Os.s
```

在 GCC 15.2.0（Ubuntu）觀察到 `-O0` 至 `-O3` 的輸出沒有 `div` 或 `idiv`，只有 `-Os` 有兩行 `idivl`，分別位於 `kyber_decode` 與 `kyber_compress4`。不同 GCC 版本的結果可能不同，請以自己的環境為準。

### 強制執行期除法的對照組

`tools/runtime_div_timing.cpp` 把除數放在 `volatile` 變數，編譯器無法把 `/3329` 改寫，因此每個最佳化選項都會產生真正的 `idiv`。它是為了排除「編譯器改寫除法」這個原因而設計的對照，不是論文中的原始函式。

```bash
make runtime-div-timing OPT=-O2
```

輸出為 `results/kyber_timing/runtime_div_raw_<選項>.csv`。

### 解讀限制

`kyber_decode` 是簡化模型，不是完整的 `poly_tomsg()`。結果只代表這台機器、這個編譯器與這四個輸入，不能據此推論其他處理器或編譯條件下為常數時間。批次平均含迴圈與呼叫開銷，離群批次請保留原始資料，並以中位數與四分位距解讀。`results/` 在 `.gitignore` 內，不會上傳到 GitHub。
