import argparse
import csv
from pathlib import Path
import sys


FIELDS = ("coefficient", "expected", "actual", "passed")
BOUNDARIES = ((832, 833), (2496, 2497))


def read_results(path):
    rows = {}
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError("找不到正確的功能驗證 CSV 欄位。")
        for row in reader:
            try:
                coefficient, expected, actual = (int(row[field]) for field in FIELDS[:3])
            except (TypeError, ValueError) as error:
                raise ValueError(f"第 {reader.line_num} 行包含無效數值。") from error
            passed = expected == actual
            if (None in row or not 0 <= coefficient <= 3328 or expected not in (0, 1)
                    or not 0 <= actual <= 65535 or row["passed"] != str(passed).lower()
                    or coefficient in rows):
                raise ValueError(f"第 {reader.line_num} 行包含無效、不一致或重複資料。")
            rows[coefficient] = (expected, actual)
    if set(rows) != set(range(3329)):
        raise ValueError("資料須包含完整的 0 至 3328 係數。")
    return rows


def plot_results(rows, output):
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    points = tuple(point for pair in BOUNDARIES for point in pair)
    figure = plt.figure(figsize=(9.5, 6), layout="constrained")
    grid = figure.add_gridspec(2, 2, height_ratios=(1.4, 1))
    overview = figure.add_subplot(grid[0, :])
    zoom = [figure.add_subplot(grid[1, index]) for index in range(2)]

    def draw(axis, coefficients, markers):
        expected, actual = zip(*(rows[value] for value in coefficients))
        axis.step(coefficients, actual, where="post", color="#087c79", linewidth=2,
                  label="Actual decode")
        mismatched = [(value, bit) for value, ref, bit in zip(coefficients, expected, actual)
                      if ref != bit]
        if mismatched:
            axis.scatter(*zip(*mismatched), color="#bb263b", marker="x", zorder=4, label="Mismatch")
        axis.scatter(markers, [rows[value][1] for value in markers], color="#f2a03f",
                     edgecolors="#6c4221", zorder=3, label="Boundary test points")
        axis.set_yticks((0, 1) if max(actual) <= 1 else (0, 1, max(actual)))
        axis.set_ylabel("Decoded bit")
        axis.grid(axis="y", alpha=0.25)

    failures = sum(expected != actual for expected, actual in rows.values())
    figure.suptitle(f"Kyber Decode Correctness | {len(rows):,} Inputs, {failures:,} Mismatches")
    draw(overview, range(3329), points)
    overview.set_xlabel("Normalized input coefficient")
    overview.legend(loc="lower center", ncols=3)
    for axis, (left, right) in zip(zoom, BOUNDARIES):
        draw(axis, range(left - 2, right + 3), (left, right))
        axis.set_title(f"Boundary {left} / {right}")
        axis.set_xticks((left, right), [f"{x} → {rows[x][1]}" for x in (left, right)])
        axis.set_xlabel("Input → actual output")

    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=180)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description="從實際的 Decode 驗證 CSV 繪製全範圍及邊界圖。")
    parser.add_argument("csv", nargs="?", type=Path, default=Path("results/correctness_results.csv"))
    parser.add_argument("--output", type=Path, default=Path("results/decode_correctness.png"))
    args = parser.parse_args()
    try:
        rows = read_results(args.csv)
        plot_results(rows, args.output)
    except (OSError, ImportError, ValueError) as error:
        print(f"無法繪製驗證圖：{error}", file=sys.stderr)
        return 1
    print(f"已繪製 {len(rows)} 筆 Decode 結果：{args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
