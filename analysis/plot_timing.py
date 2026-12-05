import argparse
import csv
import math
from pathlib import Path
import statistics
import sys


RAW_FIELDS = (
    "function", "input", "optimization", "batch", "iterations", "total_ns", "ns_per_call"
)
SUMMARY_FIELDS = (
    "function", "input", "optimization", "mean_ns", "median_ns", "stddev_ns", "min_ns", "max_ns"
)


def read_samples(path):
    samples = {}
    iterations = {}
    batches = set()
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        if tuple(reader.fieldnames or ()) != RAW_FIELDS:
            raise ValueError("CSV 欄位或欄位順序與原始量測格式不符。")
        for row in reader:
            try:
                function = row["function"]
                coefficient = int(row["input"])
                optimization = row["optimization"]
                batch = int(row["batch"])
                count = int(row["iterations"])
                total_ns = float(row["total_ns"])
                ns = float(row["ns_per_call"])
            except (TypeError, ValueError) as error:
                raise ValueError(f"第 {reader.line_num} 行有缺漏或無效數值。") from error
            if (
                None in row or not function or not optimization or not 0 <= coefficient <= 3328
                or batch < 1 or count < 1 or not math.isfinite(total_ns) or total_ns < 0
                or not math.isfinite(ns) or ns < 0
                or not math.isclose(ns, total_ns / count, rel_tol=1e-8)
            ):
                raise ValueError(f"第 {reader.line_num} 行資料有誤。")

            key = (function, optimization, coefficient)
            if (*key, batch) in batches:
                raise ValueError(f"第 {reader.line_num} 行的批次重複。")
            batches.add((*key, batch))
            series = (function, optimization)
            if iterations.setdefault(series, count) != count:
                raise ValueError("同一函式及最佳化選項下的每批次數須一致。")
            samples.setdefault(key, []).append(ns)
    if not samples or any(len(group) < 2 for group in samples.values()):
        raise ValueError("每個函式、最佳化等級與輸入的組合至少需要兩筆量測。")
    return samples, iterations


def write_summary(destination, samples):
    with destination.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(SUMMARY_FIELDS)
        for (function, opt, coefficient), group in sorted(samples.items()):
            writer.writerow((
                function, coefficient, opt, statistics.mean(group), statistics.median(group),
                statistics.stdev(group), min(group), max(group),
            ))


def plot_samples(plt, output, samples, iterations):
    series = {}
    for (function, opt, coefficient), group in sorted(samples.items()):
        series.setdefault((function, opt), []).append((coefficient, group))

    charts = (
        ("timing_means.png", "Mean Timing by Public Input"),
        ("timing_boxplot.png", "Timing Distributions by Public Input"),
        ("timing_errorbar.png", "Mean Timing and Sample Standard Deviation"),
    )
    for filename, title in charts:
        figure, axes = plt.subplots(len(series), 1, figsize=(12, 3.5 * len(series) + 0.8),
                                    squeeze=False, layout="constrained")
        figure.suptitle(title)
        for axis, (key, entries) in zip(axes[:, 0], series.items()):
            inputs, groups = zip(*entries)
            means = [statistics.mean(group) for group in groups]
            positions = range(1, len(inputs) + 1)
            counts = [len(group) for group in groups]
            batch_range = str(counts[0]) if min(counts) == max(counts) else f"{min(counts)}–{max(counts)}"
            axis.set_title(f"{key[0]} | {key[1]} | {iterations[key]:,} calls/batch | {batch_range} batches/input")
            if filename == "timing_boxplot.png":
                axis.boxplot(groups)
            elif filename == "timing_errorbar.png":
                axis.errorbar(positions, means, yerr=[statistics.stdev(group) for group in groups],
                              fmt="o", capsize=3)
            else:
                axis.scatter(positions, means)
            every = math.ceil(len(inputs) / 15)
            axis.set_xticks(positions[::every], [str(value) for value in inputs[::every]])
            axis.set_xlabel("Public Input Coefficient (ordered)")
            axis.set_ylabel("Execution Time (ns/call)")
            axis.grid(axis="y", alpha=0.3)
        figure.savefig(output / filename, dpi=150)
        plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description="讀取真實計時 CSV 並匯出統計與圖表。")
    parser.add_argument("csv", type=Path, help="輸入既有的實測 CSV 路徑")
    parser.add_argument("--output", type=Path, help="預設輸出到輸入 CSV 的資料夾")
    args = parser.parse_args()
    output = args.output or args.csv.parent
    try:
        samples, iterations = read_samples(args.csv)
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt

        output.mkdir(parents=True, exist_ok=True)
        write_summary(output / "timing_summary.csv", samples)
        plot_samples(plt, output, samples, iterations)
    except (OSError, ValueError, ImportError) as error:
        print(f"無法產生分析結果：{error}", file=sys.stderr)
        return 1
    print(f"已輸出 {len(samples)} 組統計及 3 張圖至 {output}。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
