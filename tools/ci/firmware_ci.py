#!/usr/bin/env python3
"""Firmware CI hygiene checks for Home Power Monitor (U1301, PIC32MZ2048EFM100).

Checks:
  1. MPLAB project sync: every .c/.h under the firmware directory is listed in
     .vscode/home_power_monitor.mplab.json and vice versa (excluding tests/).
  2. No tracked build artifacts (_build/, out/, *.elf, *.hex, *.o, *.map,
     *.backup, *.mplab-local.json).
  3. TODO(#<issue>) enforcement (per AGENTS.md): flags bare TODO/FIXME/HACK
     comments missing a GitHub issue number tag.
  4. ISR / exception safety: flags LOG_*/printf() calls inside exception
     handlers or __ISR(...) function bodies.
  5. Basic source hygiene: conflict markers, trailing whitespace, and missing
     final newlines in tracked firmware sources.
  6. GPIO table sanity: verifies gpio_init_table entries in gpio_control.c are
     subsets of bonded pin masks and that every ANSEL=1 pin also has TRIS=1.
"""

from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
FW_DIR = REPO_ROOT / "sfw" / "U1301_firmware" / "home_power_monitor"
MPLAB_JSON = FW_DIR / ".vscode" / "home_power_monitor.mplab.json"
GPIO_CTRL = FW_DIR / "gpio" / "gpio_control.c"

EXCLUDED_DIRS = {"_build", "out", "cmake", ".vscode", "tests"}
FORBIDDEN_SUFFIXES = (".elf", ".hex", ".o", ".d", ".map", ".lss", ".backup")
FORBIDDEN_PARTS = {"_build", "out"}
TODO_RE = re.compile(r"\b(TODO|FIXME|HACK)\b")
TODO_TAGGED_RE = re.compile(r"\b(TODO|FIXME|HACK)\(#\d+\):")
CONFLICT_RE = re.compile(r"^(<{7}|={7}|>{7})(\s|$)")
UNSAFE_LOG_RE = re.compile(r"\b(LOG_INFO|LOG_WARN|LOG_ERROR|LOG_VERBOSE|LOG_REG|printf)\s*\(")
EXCEPTION_FUNCS = (
    "_general_exception_handler",
    "_simple_tlb_refill_exception_handler",
    "_cache_err_exception_handler",
    "_bootstrap_exception_handler",
    "exceptionLatchAndDump",
)


def git_tracked_files(prefix: str) -> list[Path]:
    res = subprocess.run(
        ["git", "-C", str(REPO_ROOT), "ls-files", "--", prefix],
        check=True,
        capture_output=True,
        text=True,
    )
    return [REPO_ROOT / line for line in res.stdout.splitlines() if line.strip()]


def check_mplab_sync() -> list[str]:
    errors: list[str] = []
    if not MPLAB_JSON.is_file():
        return [f"Missing MPLAB project file: {MPLAB_JSON.relative_to(REPO_ROOT)}"]

    data = json.loads(MPLAB_JSON.read_text(encoding="utf-8"))
    registered: set[str] = set()
    for fs in data.get("fileSets", []):
        for rel in fs.get("files", []):
            registered.add(rel.replace("\\", "/"))

    on_disk: set[str] = set()
    for p in FW_DIR.rglob("*"):
        if not p.is_file() or p.suffix not in {".c", ".h"}:
            continue
        rel_parts = p.relative_to(FW_DIR).parts
        if any(part in EXCLUDED_DIRS for part in rel_parts):
            continue
        on_disk.add(p.relative_to(FW_DIR).as_posix())

    missing_in_json = sorted(on_disk - registered)
    stale_in_json = sorted(registered - on_disk)
    for f in missing_in_json:
        errors.append(f"MPLAB sync: `{f}` exists on disk but is missing from `.vscode/home_power_monitor.mplab.json`")
    for f in stale_in_json:
        errors.append(f"MPLAB sync: `{f}` is listed in `.vscode/home_power_monitor.mplab.json` but missing on disk")
    return errors


def check_tracked_artifacts() -> list[str]:
    errors: list[str] = []
    for p in git_tracked_files("sfw/U1301_firmware"):
        rel = p.relative_to(REPO_ROOT).as_posix()
        parts = set(p.relative_to(FW_DIR).parts) if p.is_relative_to(FW_DIR) else set()
        if parts & FORBIDDEN_PARTS:
            errors.append(f"Tracked build directory artifact: `{rel}`")
        elif p.name.endswith(FORBIDDEN_SUFFIXES) or p.name.endswith(".mplab-local.json"):
            errors.append(f"Tracked forbidden artifact: `{rel}`")
    return errors


def extract_function_body(text: str, start_idx: int) -> str:
    brace = text.find("{", start_idx)
    if brace == -1:
        return ""
    depth = 0
    for i in range(brace, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[brace : i + 1]
    return ""


def check_sources() -> list[str]:
    errors: list[str] = []
    for p in git_tracked_files("sfw/U1301_firmware"):
        if p.suffix not in {".c", ".h"}:
            continue
        rel = p.relative_to(REPO_ROOT).as_posix()
        raw = p.read_bytes()
        try:
            text = raw.decode("utf-8")
        except UnicodeDecodeError:
            errors.append(f"Non-UTF-8 source file: `{rel}`")
            continue

        if text and not text.endswith("\n"):
            errors.append(f"Missing trailing newline: `{rel}`")

        lines = text.splitlines()
        for lineno, line in enumerate(lines, 1):
            if CONFLICT_RE.match(line):
                errors.append(f"Git conflict marker: `{rel}:{lineno}`")
            if line.endswith((" ", "\t")):
                errors.append(f"Trailing whitespace: `{rel}:{lineno}`")
            if TODO_RE.search(line) and not TODO_TAGGED_RE.search(line):
                errors.append(
                    f"Untagged TODO/FIXME/HACK (use `TODO(#<issue>): ...`): `{rel}:{lineno}`"
                )

        # Skip mock/test files for ISR/exception log safety checks
        if "tests" in p.parts:
            continue

        # Check named exception handlers
        for fn in EXCEPTION_FUNCS:
            m = re.search(rf"\b{fn}\s*\([^;]*?\{{", text, re.S)
            if m:
                body = extract_function_body(text, m.start())
                for log_m in UNSAFE_LOG_RE.finditer(body):
                    errors.append(
                        f"Unsafe `{log_m.group(1)}()` inside `{fn}()` in `{rel}`"
                    )

        # Check __ISR(...) bodies
        for m in re.finditer(r"\b__ISR\s*\([^)]*\)[^{;]*\{", text, re.S):
            body = extract_function_body(text, m.start())
            for log_m in UNSAFE_LOG_RE.finditer(body):
                errors.append(
                    f"Unsafe `{log_m.group(1)}()` inside `__ISR` body in `{rel}`"
                )

    return errors


def check_gpio_tables() -> list[str]:
    errors: list[str] = []
    if not GPIO_CTRL.is_file():
        return errors

    text = GPIO_CTRL.read_text(encoding="utf-8")
    bonded: dict[str, int] = {}
    for m in re.finditer(r"\[GPIO_PORT_([A-G])\]\s*=\s*GPIO_PORT_ENTRY\(\1,\s*(0x[0-9A-Fa-f]+)u", text):
        bonded[m.group(1)] = int(m.group(2), 16)

    if len(bonded) != 7:
        errors.append(f"GPIO sanity: expected 7 bonded port entries (A-G), found {len(bonded)}")
        return errors

    init_found: set[str] = set()
    for m in re.finditer(
        r"\[GPIO_PORT_([A-G])\]\s*=\s*\{\s*(0x[0-9A-Fa-f]+)u,\s*(0x[0-9A-Fa-f]+)u,\s*(0x[0-9A-Fa-f]+)u,\s*(0x[0-9A-Fa-f]+)u,\s*(0x[0-9A-Fa-f]+)u,\s*(0x[0-9A-Fa-f]+)u\s*\}",
        text,
    ):
        port = m.group(1)
        init_found.add(port)
        ansel, tris, lat, odc, cnpu, cnpd = (int(m.group(i), 16) for i in range(2, 8))
        mask = bonded[port]

        for name, val in (
            ("ANSEL", ansel),
            ("TRIS", tris),
            ("LAT", lat),
            ("ODC", odc),
            ("CNPU", cnpu),
            ("CNPD", cnpd),
        ):
            extra = val & ~mask
            if extra:
                errors.append(
                    f"GPIO sanity: PORT{port} {name}=0x{val:04X} sets unbonded bit(s) 0x{extra:04X} (bonded=0x{mask:04X})"
                )

        bad_analog = ansel & ~tris
        if bad_analog:
            errors.append(
                f"GPIO sanity: PORT{port} has ANSEL=1 with TRIS=0 (output) on mask 0x{bad_analog:04X}"
            )

        pu_pd_conflict = cnpu & cnpd
        if pu_pd_conflict:
            errors.append(
                f"GPIO sanity: PORT{port} enables both CNPU and CNPD on mask 0x{pu_pd_conflict:04X}"
            )

    missing_ports = set("ABCDEFG") - init_found
    if missing_ports:
        errors.append(f"GPIO sanity: missing gpio_init_table entries for port(s) {sorted(missing_ports)}")

    return errors


def main() -> int:
    checks = [
        ("MPLAB project sync", check_mplab_sync),
        ("Tracked build artifacts", check_tracked_artifacts),
        ("Source hygiene / TODO / ISR safety", check_sources),
        ("GPIO table sanity", check_gpio_tables),
    ]

    all_errors: list[str] = []
    summary_lines = ["## Firmware Hygiene Summary", ""]
    for title, fn in checks:
        errs = fn()
        status = "PASS" if not errs else f"FAIL ({len(errs)})"
        summary_lines.append(f"- **{title}**: {status}")
        all_errors.extend(errs)

    if all_errors:
        summary_lines.append("")
        summary_lines.append("### Issues")
        for e in all_errors:
            summary_lines.append(f"- {e}")

    report = "\n".join(summary_lines) + "\n"
    print(report)

    summary_path = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary_path:
        with open(summary_path, "a", encoding="utf-8") as f:
            f.write(report)

    return 1 if all_errors else 0


if __name__ == "__main__":
    sys.exit(main())
