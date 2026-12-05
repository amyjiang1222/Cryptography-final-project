# 第四組基礎程式交接

## B11330029 的交付

完成主要研究對象 Decode、延伸對象 Compress4、全範圍功能驗證、邊界測試、CLI 輸入檢查及繁體中文原理說明。

- `kyber_ops.hpp` 定義合法輸入範圍與兩個算術函式。
- `verification.hpp` 提供 `verify_kyber_ops()`，供 CLI 與自動測試共用。
- `make test` 驗證兩個函式各 3,329 種合法輸入，並檢查 CLI 拒絕非法輸入。
- `make correctness` 匯出 Decode 的逐係數預期值、實際值及通過狀態。`analysis/plot_correctness.py` 把 CSV 畫成全範圍與邊界圖。
- `make timer-check` 用獨立公開加法確認計時與 CSV 流程，環境資訊和原始資料見 `results/clock_check/`。
- `analysis/plot_timing.py` 可讀入既有的實測 CSV。欄位依序為 `function,input,optimization,batch,iterations,total_ns,ns_per_call`。

## 其餘分工

| 組員 | 接續工作 | 可使用的資料 |
|---|---|---|
| B11315066 | 核對正式測試條件、原始資料完整性與分布判讀，記錄未確認的項目。 | `correctness_results.csv` 可核對輸出與邊界。計時原始 CSV 格式及統計工具已在公開加法上驗證。 |
| B11332012 | 接續編譯器最佳化與效能分析，保存每個版本的編譯參數及平台資訊。 | `Makefile` 的 `OPT` 與獨立建置目錄，另有本次 WSL、CPU、G++ 和旗標紀錄。 |
| B11332018 | 接續修補方法與比較，先驗證輸出等價，再整理效能與安全判讀。 | `make test`、全範圍參考值與四個解碼邊界。 |

可直接引用的成果與限制見[期末報告與簡報素材](report_results.md)。Kyber 核心計時、正式最佳化比較及修補效能實驗尚待完成。
