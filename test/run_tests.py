"""Mini 语言词法分析器回归测试。

遍历 test/cases/*/input.mini，用临时输出目录运行 mini_lexer.exe，
逐文件比对 tokens/identifiers/constants/errors 与退出码。
"""

import difflib
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "mini_lexer.exe"
CASES_DIR = ROOT / "test" / "cases"

COMPARED_FILES = ["tokens.txt", "identifiers.txt", "constants.txt", "errors.txt"]


def normalize(path):
    """按行比较：统一换行符，去掉末尾空行。"""
    text = path.read_text(encoding="utf-8", errors="replace")
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    lines = text.split("\n")
    while lines and lines[-1] == "":
        lines.pop()
    return lines


def diff_text(expected, actual):
    return "\n".join(
        difflib.unified_diff(expected, actual, fromfile="expected", tofile="actual", lineterm="")
    )


def run_case(case_dir, work_root):
    name = case_dir.name
    expected_dir = case_dir / "expected"
    out_dir = work_root / name
    problems = []

    completed = subprocess.run(
        [str(EXE), str(case_dir / "input.mini"), "-o", str(out_dir)],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )

    expected_code = int((expected_dir / "exit_code.txt").read_text(encoding="utf-8").strip())
    if completed.returncode != expected_code:
        problems.append(f"exit code: expected {expected_code}, got {completed.returncode}")

    for file_name in COMPARED_FILES:
        expected_path = expected_dir / file_name
        actual_path = out_dir / file_name
        if not actual_path.exists():
            problems.append(f"{file_name}: missing output file")
            continue
        expected_lines = normalize(expected_path)
        actual_lines = normalize(actual_path)
        if expected_lines != actual_lines:
            problems.append(f"{file_name}: content mismatch\n{diff_text(expected_lines, actual_lines)}")

    if problems and completed.stderr.strip():
        problems.append(f"stderr was:\n{completed.stderr.rstrip()}")
    return problems


def main():
    if not EXE.exists():
        print(f"error: {EXE.name} not found, run build.bat first", file=sys.stderr)
        return 2

    case_dirs = sorted(p for p in CASES_DIR.iterdir() if p.is_dir())
    if not case_dirs:
        print(f"error: no test cases under {CASES_DIR}", file=sys.stderr)
        return 2

    failures = 0
    with tempfile.TemporaryDirectory(prefix="mini_lexer_test_") as work_root:
        for case_dir in case_dirs:
            problems = run_case(case_dir, Path(work_root))
            if problems:
                failures += 1
                print(f"FAIL {case_dir.name}")
                for problem in problems:
                    print(f"  {problem}")
                print()
            else:
                print(f"ok   {case_dir.name}")

    total = len(case_dirs)
    print(f"{total} cases, {total - failures} passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
