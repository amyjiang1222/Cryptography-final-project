# 實驗工具

- `disassemble.ps1` 預計保存兩個算式的組語及對應的編譯旗標。
- `analyze.py` 預計按版本、最佳化等級和輸入組整理計時資料。

建議 CSV 欄位為 `variant,optimization,input_group,batch,operations,elapsed_ns`。每列記錄一批操作的總耗時，分析時用操作次數換算每次操作的平均耗時。
