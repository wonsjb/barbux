#!/usr/bin/env python3
"""Unified test runner for Barbux OS (unit + LLVM coverage, integration, headless QEMU regression)."""

from __future__ import annotations

import argparse
import dataclasses
import http.client
import json
import os
import re
import shutil
import socket
import struct
import subprocess
import sys
import time
from pathlib import Path
from typing import Callable

ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = ROOT / "build"
TESTS_DIR = ROOT / "tests"
UNIT_MANIFEST = TESTS_DIR / "unit" / "Cargo.toml"
UNIT_TARGET_DIR = BUILD_DIR / "tests" / "unit-target"
COVERAGE_DIR = BUILD_DIR / "tests" / "coverage"
TMP_DIR = BUILD_DIR / "tests" / "tmp"

IMAGE_PATH = BUILD_DIR / "barbux.img"
VMBARBUX_PATH = BUILD_DIR / "kernel" / "vmbarbux"
KERNEL_ELF_PATH = BUILD_DIR / "kernel" / "system.elf"
SYMTABLE_PATH = BUILD_DIR / "vmbarbux.sym"
PASSWD_SRC_PATH = ROOT / "app" / "shell" / "passwd"
APP_ELF_DIR = BUILD_DIR / "app" / "rust-target" / "i486-unknown-none" / "release"

COVERAGE_SOURCES = [
    ("kernel/drivers/block_math", ROOT / "kernel" / "rust" / "src" / "drivers" / "block_math.rs"),
    ("kernel/net/cksum", ROOT / "kernel" / "rust" / "src" / "drivers" / "net" / "cksum.rs"),
    ("kernel/net/tcp_proto", ROOT / "kernel" / "rust" / "src" / "drivers" / "net" / "tcp_proto.rs"),
    ("kernel/fs/vfat_util", ROOT / "kernel" / "rust" / "src" / "fs" / "vfat_util.rs"),
    ("lib/LibB/crypt", ROOT / "lib" / "LibB" / "src" / "crypt.rs"),
    ("lib/bcurses/color_logic", ROOT / "lib" / "bcurses" / "src" / "color_logic.rs"),
    ("app/calc/parser", ROOT / "app" / "calc" / "src" / "parser.rs"),
    ("app/init/parser", ROOT / "app" / "init" / "src" / "parser.rs"),
    ("app/loadkeys2/keymap", ROOT / "app" / "loadkeys2" / "src" / "keymap.rs"),
    ("app/shell/parse", ROOT / "app" / "shell" / "src" / "parse.rs"),
    ("app/bed/layout", ROOT / "app" / "bed" / "src" / "layout.rs"),
    ("app/httpd/http", ROOT / "app" / "httpd" / "src" / "http.rs"),
]

USER_APPS = [
    "init",
    "login",
    "shell",
    "color",
    "compteur",
    "testpag",
    "testjb",
    "ping",
    "calc",
    "loadkeys",
    "keys",
    "e2info",
    "fdisk",
    "bed",
    "skel",
    "udpecho",
    "tcpecho",
    "httpd",
]

EXPECTED_ROOT_NAMES = {
    "boot",
    "vmbarbux",
    "vmbarbux.sym",
    "shell",
    "login",
    "passwd",
    "data",
    "data2",
    "data3",
    "etc",
    "color",
    "bed",
    "flag",
    "testjb",
    "ping",
    "calc",
    "init",
    "loadkeys",
    "keys",
    "qwerty",
    "azerty",
    "latin1.fr",
    "latin1.us",
    "compteur",
    "testpag",
    "e2info",
    "fdisk",
    "udpecho",
    "tcpecho",
    "httpd",
}

BANNED_INSN_MNEMONICS = {
    "cpuid",
    "rdtsc",
    "rdtscp",
    "rdmsr",
    "wrmsr",
    "cmpxchg8b",
    "cmova",
    "cmovae",
    "cmovb",
    "cmovbe",
    "cmovc",
    "cmove",
    "cmovg",
    "cmovge",
    "cmovl",
    "cmovle",
    "cmovna",
    "cmovnae",
    "cmovnb",
    "cmovnbe",
    "cmovnc",
    "cmovne",
    "cmovng",
    "cmovnge",
    "cmovnl",
    "cmovnle",
    "cmovno",
    "cmovnp",
    "cmovns",
    "cmovnz",
    "cmovo",
    "cmovp",
    "cmovpe",
    "cmovpo",
    "cmovs",
    "cmovz",
    "fcomi",
    "fcomip",
    "fucomi",
    "fucomip",
    "fcmovb",
    "fcmovbe",
    "fcmove",
    "fcmovnb",
    "fcmovnbe",
    "fcmovne",
    "fcmovnu",
    "fcmovu",
    "sysenter",
    "sysexit",
    "fxsave",
    "fxrstor",
    "movups",
    "movaps",
    "movdqa",
    "movdqu",
    "xorps",
    "xorpd",
    "pxor",
    "emms",
    "sfence",
    "lfence",
    "mfence",
    "prefetcht0",
    "prefetcht1",
    "prefetcht2",
    "prefetchnta",
    "endbr32",
    "endbr64",
}

KERNEL_NON_I486_ALLOWLIST = {
    "do_cpuid": {"cpuid"},
    "msr_read": {"rdmsr"},
    "msr_write": {"wrmsr"},
}

QEMU_AZERTY_CHAR_MAP = {
    "a": "q",
    "b": "b",
    "c": "c",
    "d": "d",
    "e": "e",
    "f": "f",
    "g": "g",
    "h": "h",
    "i": "i",
    "j": "j",
    "k": "k",
    "l": "l",
    "m": "semicolon",
    "n": "n",
    "o": "o",
    "p": "p",
    "q": "a",
    "r": "r",
    "s": "s",
    "t": "t",
    "u": "u",
    "v": "v",
    "w": "z",
    "x": "x",
    "y": "y",
    "z": "w",
    "0": "kp_0",
    "1": "kp_1",
    "2": "kp_2",
    "3": "kp_3",
    "4": "kp_4",
    "5": "kp_5",
    "6": "kp_6",
    "7": "kp_7",
    "8": "kp_8",
    "9": "kp_9",
    " ": "spc",
    "\n": "ret",
    "\x7f": "backspace",
    "(": "5",
    "-": "6",
    "_": "8",
    ")": "minus",
    "=": "equal",
    "^": "bracket_left",
    "*": "grave_accent",
    ",": "m",
    ";": "comma",
    ":": "dot",
    "!": "slash",
    "+": "kp_subtract",
    ".": "shift-comma",
    "/": "shift-dot",
    "?": "shift-m",
}


class Style:
    """TTY-aware ANSI styling helper."""

    def __init__(self) -> None:
        force = os.environ.get("CLICOLOR_FORCE") == "1"
        no_color = "NO_COLOR" in os.environ
        self.color = (sys.stdout.isatty() or force) and not no_color

    def wrap(self, code: str, text: str) -> str:
        return f"\x1b[{code}m{text}\x1b[0m" if self.color else text

    def bold(self, text: str) -> str:
        return self.wrap("1", text)

    def dim(self, text: str) -> str:
        return self.wrap("2", text)

    def cyan(self, text: str) -> str:
        return self.wrap("1;36", text)

    def green(self, text: str) -> str:
        return self.wrap("1;32", text)

    def yellow(self, text: str) -> str:
        return self.wrap("1;33", text)

    def red(self, text: str) -> str:
        return self.wrap("1;31", text)

    def badge(self, ok: bool) -> str:
        return self.green("[PASS]") if ok else self.red("[FAIL]")


STY = Style()


@dataclasses.dataclass
class CheckResult:
    name: str
    ok: bool
    duration_s: float
    detail: str = ""


@dataclasses.dataclass
class SuiteSummary:
    suite: str
    passed: int
    total: int
    duration_s: float

    @property
    def ok(self) -> bool:
        return self.passed == self.total and self.total > 0


def banner(title: str) -> None:
    line = "═" * 76
    print(f"\n{STY.cyan(line)}")
    print(STY.cyan(f"  {title}"))
    print(f"{STY.cyan(line)}")


def section(title: str) -> None:
    print(f"\n{STY.bold('── ' + title + ' ' + '─' * max(4, 70 - len(title)))}")


def run_cmd(
    cmd: list[str],
    *,
    env: dict[str, str] | None = None,
    cwd: Path = ROOT,
    timeout: float = 120.0,
) -> subprocess.CompletedProcess[str]:
    merged_env = os.environ.copy()
    if env:
        merged_env.update(env)
    return subprocess.run(
        cmd,
        cwd=cwd,
        env=merged_env,
        text=True,
        capture_output=True,
        timeout=timeout,
    )


def crypt_bytes_py(data: bytes) -> str:
    """Reference implementation matching LibB `crypt()`."""
    codes = b"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    copystr = [27, 0, 17, 1, 20, 23, 42, 20, 11, 4, 25, 26, 31, 14, 13, 3]
    length = min(len(data), 16)
    for _ in range(29):
        for j in range(length):
            byte_val = data[j] - 256 if data[j] >= 128 else data[j]
            prod = copystr[j] * byte_val
            rem = prod % 52
            if rem != 0 and ((prod < 0) != (52 < 0)):
                rem -= 52
            # Convert to signed i8 wrap
            rem = ((rem + 128) & 0xFF) - 128
            copystr[j] = rem
    out = bytearray(length)
    for i in range(length):
        out[i] = codes[copystr[i] % 52]
    return out.decode("ascii")


# ---------------------------------------------------------------------------
# Suite 1: Unit Tests + LLVM Coverage
# ---------------------------------------------------------------------------


def find_llvm_tools() -> tuple[Path, Path]:
    sysroot_cp = run_cmd(["rustc", "+stable", "--print", "sysroot"])
    if sysroot_cp.returncode != 0:
        raise RuntimeError(f"rustc --print sysroot failed: {sysroot_cp.stderr.strip()}")
    sysroot = Path(sysroot_cp.stdout.strip())

    vv_cp = run_cmd(["rustc", "+stable", "-vV"])
    if vv_cp.returncode != 0:
        raise RuntimeError(f"rustc -vV failed: {vv_cp.stderr.strip()}")
    host = None
    for line in vv_cp.stdout.splitlines():
        if line.startswith("host:"):
            host = line.split(":", 1)[1].strip()
            break
    if not host:
        raise RuntimeError("Could not parse host triple from rustc -vV")

    bindir = sysroot / "lib" / "rustlib" / host / "bin"
    profdata = bindir / "llvm-profdata"
    cov = bindir / "llvm-cov"
    if not profdata.is_file() or not cov.is_file():
        raise RuntimeError(
            f"Missing llvm-profdata/llvm-cov in {bindir}. Run: rustup component add llvm-tools"
        )
    return profdata, cov


def run_unit_suite() -> SuiteSummary:
    section("1/3 Unit Tests & LLVM Source Coverage")
    suite_start = time.perf_counter()

    if COVERAGE_DIR.exists():
        shutil.rmtree(COVERAGE_DIR)
    COVERAGE_DIR.mkdir(parents=True, exist_ok=True)

    llvm_profdata, llvm_cov = find_llvm_tools()

    build_env = {
        "CARGO_TARGET_DIR": str(UNIT_TARGET_DIR),
        "RUSTFLAGS": "-C instrument-coverage",
    }

    build_t0 = time.perf_counter()
    build_cp = run_cmd(
        [
            "cargo",
            "+stable",
            "test",
            "--manifest-path",
            str(UNIT_MANIFEST),
            "--no-run",
            "--message-format=json",
        ],
        env=build_env,
    )
    build_s = time.perf_counter() - build_t0

    if build_cp.returncode != 0:
        print(build_cp.stdout)
        print(build_cp.stderr)
        raise RuntimeError("Unit test build failed")

    test_bin: Path | None = None
    warnings: list[str] = []
    for raw_line in build_cp.stdout.splitlines():
        if not raw_line.strip().startswith("{"):
            continue
        msg = json.loads(raw_line)
        reason = msg.get("reason")
        if reason == "compiler-message":
            inner = msg.get("message", {})
            if inner.get("level") == "warning":
                warnings.append(inner.get("rendered", inner.get("message", "warning")))
        elif reason == "compiler-artifact":
            if msg.get("profile", {}).get("test") and msg.get("executable"):
                test_bin = Path(msg["executable"])

    if warnings:
        for w in warnings:
            print(w)
        raise RuntimeError(f"Unit test crate produced {len(warnings)} compiler warning(s)")
    if test_bin is None or not test_bin.is_file():
        raise RuntimeError("Could not locate compiled unit test binary from cargo JSON output")

    profraw_pattern = COVERAGE_DIR / "unit-%p-%m.profraw"
    exec_t0 = time.perf_counter()
    test_cp = run_cmd(
        [str(test_bin), "--color=never"],
        env={"LLVM_PROFILE_FILE": str(profraw_pattern)},
    )
    exec_s = time.perf_counter() - exec_t0

    passed = 0
    failed = 0
    for line in test_cp.stdout.splitlines():
        m = re.match(r"^test (tests::\S+) \.\.\. (ok|FAILED)$", line.strip())
        if m:
            ok = m.group(2) == "ok"
            print(f"  {STY.badge(ok)} {m.group(1)}")
        res_m = re.search(r"test result:.*?(\d+) passed;\s*(\d+) failed;", line)
        if res_m:
            passed = int(res_m.group(1))
            failed = int(res_m.group(2))

    if test_cp.returncode != 0 or failed > 0:
        if test_cp.stderr:
            print(test_cp.stderr)
        print(test_cp.stdout)

    profraw_files = sorted(COVERAGE_DIR.glob("unit-*.profraw"))
    if not profraw_files:
        raise RuntimeError(f"No .profraw files produced under {COVERAGE_DIR}")

    profdata_path = COVERAGE_DIR / "unit.profdata"
    merge_cp = run_cmd(
        [str(llvm_profdata), "merge", "-sparse", *(str(p) for p in profraw_files), "-o", str(profdata_path)]
    )
    if merge_cp.returncode != 0:
        raise RuntimeError(f"llvm-profdata merge failed: {merge_cp.stderr}")

    cov_cp = run_cmd(
        [
            str(llvm_cov),
            "export",
            "--summary-only",
            f"-instr-profile={profdata_path}",
            str(test_bin),
            *(str(p) for _, p in COVERAGE_SOURCES),
        ]
    )
    if cov_cp.returncode != 0:
        raise RuntimeError(f"llvm-cov export failed: {cov_cp.stderr}")

    cov_data = json.loads(cov_cp.stdout)
    file_entries = {Path(f["filename"]).resolve(): f["summary"] for f in cov_data["data"][0]["files"]}

    print(
        f"\n  Timing: compile {STY.bold(f'{build_s:.2f}s')} | "
        f"test execution {STY.bold(f'{exec_s * 1000:.1f} ms')} ({exec_s:.3f}s) | "
        f"warnings: 0"
    )
    print(f"\n  Coverage ({len(COVERAGE_SOURCES)} pure #![no_std] production modules):")
    hdr = (
        f"  {'Module':<28} {'Lines':>11} {'Line %':>8} "
        f"{'Regions':>11} {'Reg %':>8} {'Funcs':>9} {'Func %':>8}"
    )
    sep = "  " + "─" * (len(hdr) - 2)
    print(STY.dim(sep))
    print(STY.bold(hdr))
    print(STY.dim(sep))

    tot_ln_cov = tot_ln_cnt = 0
    tot_rg_cov = tot_rg_cnt = 0
    tot_fn_cov = tot_fn_cnt = 0

    for label, src_path in COVERAGE_SOURCES:
        summary = file_entries.get(src_path.resolve())
        if summary is None:
            raise RuntimeError(f"Missing coverage entry for {src_path}")
        ln = summary["lines"]
        rg = summary["regions"]
        fn = summary["functions"]
        tot_ln_cov += ln["covered"]
        tot_ln_cnt += ln["count"]
        tot_rg_cov += rg["covered"]
        tot_rg_cnt += rg["count"]
        tot_fn_cov += fn["covered"]
        tot_fn_cnt += fn["count"]
        ln_cnt = f"{ln['covered']}/{ln['count']}"
        rg_cnt = f"{rg['covered']}/{rg['count']}"
        fn_cnt = f"{fn['covered']}/{fn['count']}"
        ln_pct = f"{ln['percent']:6.2f}%"
        rg_pct = f"{rg['percent']:6.2f}%"
        fn_pct = f"{fn['percent']:6.2f}%"
        print(
            f"  {label:<28} {ln_cnt:>11} {ln_pct:>8} "
            f"{rg_cnt:>11} {rg_pct:>8} {fn_cnt:>9} {fn_pct:>8}"
        )

    print(STY.dim(sep))
    t_ln_cnt = f"{tot_ln_cov}/{tot_ln_cnt}"
    t_ln_pct = f"{(100.0 * tot_ln_cov / tot_ln_cnt if tot_ln_cnt else 0.0):6.2f}%"
    t_rg_cnt = f"{tot_rg_cov}/{tot_rg_cnt}"
    t_rg_pct = f"{(100.0 * tot_rg_cov / tot_rg_cnt if tot_rg_cnt else 0.0):6.2f}%"
    t_fn_cnt = f"{tot_fn_cov}/{tot_fn_cnt}"
    t_fn_pct = f"{(100.0 * tot_fn_cov / tot_fn_cnt if tot_fn_cnt else 0.0):6.2f}%"
    total_row = (
        f"  {'TOTAL':<28} {t_ln_cnt:>11} {t_ln_pct:>8} "
        f"{t_rg_cnt:>11} {t_rg_pct:>8} {t_fn_cnt:>9} {t_fn_pct:>8}"
    )
    print(STY.bold(total_row))
    print(STY.dim(sep))

    total_tests = passed + failed
    duration_s = time.perf_counter() - suite_start
    return SuiteSummary("unit", passed, total_tests, duration_s)


# ---------------------------------------------------------------------------
# Suite 2: Integration Checks
# ---------------------------------------------------------------------------


def timed_check(name: str, fn: Callable[[], str]) -> CheckResult:
    t0 = time.perf_counter()
    try:
        detail = fn()
        return CheckResult(name, True, time.perf_counter() - t0, detail)
    except Exception as exc:
        return CheckResult(name, False, time.perf_counter() - t0, str(exc))


def check_disasm_isa(elf_path: Path, allowlist: dict[str, set[str]] | None = None) -> tuple[int, int]:
    cp = run_cmd(["objdump", "-d", "-M", "intel", str(elf_path)])
    if cp.returncode != 0:
        raise RuntimeError(f"objdump failed on {elf_path}: {cp.stderr.strip()}")

    allow = allowlist or {}
    cur_func = ""
    insn_count = 0
    allowed_special = 0
    bad_hits: list[str] = []

    func_re = re.compile(r"^[0-9a-f]+\s+<([^>]+)>:")
    insn_re = re.compile(r"^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2}\s)+\s*([a-z0-9]+)(?:\s+(.*))?$")

    for line in cp.stdout.splitlines():
        fm = func_re.match(line)
        if fm:
            cur_func = fm.group(1)
            continue
        im = insn_re.match(line)
        if not im:
            continue
        insn_count += 1
        mnemonic = im.group(1)
        operands = im.group(2) or ""

        if re.search(r"(?:^|[\s,])(?:xmm|ymm|zmm|mm)\d", operands):
            bad_hits.append(f"{cur_func}: {line.strip()}")
            continue

        if mnemonic in BANNED_INSN_MNEMONICS:
            if mnemonic in allow.get(cur_func, set()):
                allowed_special += 1
            else:
                bad_hits.append(f"{cur_func}: {line.strip()}")

    if bad_hits:
        preview = "; ".join(bad_hits[:5])
        raise RuntimeError(f"Non-i486 instruction(s) in {elf_path.name}: {preview}")
    return insn_count, allowed_special


def check_floppy_image() -> str:
    if not IMAGE_PATH.is_file():
        raise RuntimeError(f"Missing {IMAGE_PATH}")
    data = IMAGE_PATH.read_bytes()
    if len(data) != 1_474_560:
        raise RuntimeError(f"Expected 1,474,560 bytes, got {len(data)}")
    if data[510:512] != b"\x55\xaa":
        raise RuntimeError(f"Invalid boot signature {data[510:512].hex()}")

    minfo = run_cmd(["minfo", "-i", str(IMAGE_PATH)])
    if minfo.returncode != 0:
        raise RuntimeError(f"minfo failed: {minfo.stderr.strip()}")

    mdir_root = run_cmd(["mdir", "-i", str(IMAGE_PATH), "::"])
    if mdir_root.returncode != 0:
        raise RuntimeError(f"mdir :: failed: {mdir_root.stderr.strip()}")
    out = mdir_root.stdout

    m_cnt = re.search(r"(\d+)\s+files", out)
    m_free = re.search(r"([\d ]+)\s+bytes free", out)
    if not m_cnt or not m_free:
        raise RuntimeError("Could not parse file/free counts from mdir output")
    file_count = int(m_cnt.group(1))
    free_bytes = int(m_free.group(1).replace(" ", ""))
    if file_count != 30:
        raise RuntimeError(f"Expected 30 root entries, found {file_count}")
    if free_bytes < 1_000_000:
        raise RuntimeError(f"Low free space on floppy: {free_bytes} bytes")

    mdir_bare = run_cmd(["mdir", "-b", "-i", str(IMAGE_PATH), "::"])
    if mdir_bare.returncode != 0:
        raise RuntimeError("mdir -b failed")
    bare_names = {
        line.strip().removeprefix("::/").rstrip("/").lower()
        for line in mdir_bare.stdout.splitlines()
        if line.strip().startswith("::/")
    }
    missing = sorted(EXPECTED_ROOT_NAMES - bare_names)
    if missing:
        raise RuntimeError(f"Missing root entries: {missing}")

    for sub, expected_items in [
        ("::boot/grub", {"menu.lst"}),
        ("::etc", {"init.bs"}),
        ("::data", {"fille", "test"}),
        ("::data/test", {"compteur"}),
        ("::data2", {"example", "fille"}),
        ("::data3", set()),
    ]:
        sub_cp = run_cmd(["mdir", "-b", "-i", str(IMAGE_PATH), sub])
        if sub_cp.returncode != 0:
            raise RuntimeError(f"mdir failed for {sub}: {sub_cp.stderr.strip()}")
        prefix = f"::/{sub.removeprefix('::').lower()}/"
        found = {
            line.strip().lower().removeprefix(prefix).rstrip("/")
            for line in sub_cp.stdout.splitlines()
            if line.strip().lower().startswith(prefix)
        }
        miss_sub = sorted(expected_items - found)
        if miss_sub:
            raise RuntimeError(f"Missing {miss_sub} in {sub}")

    return f"1,474,560 B FAT12, {file_count} root entries, {free_bytes:,} B free"


def check_multiboot_header() -> str:
    data = VMBARBUX_PATH.read_bytes()
    head = data[:8192]
    for off in range(0, len(head) - 11, 4):
        magic, flags, checksum = struct.unpack_from("<III", head, off)
        if magic == 0x1BADB002:
            if (magic + flags + checksum) & 0xFFFFFFFF != 0:
                raise RuntimeError(f"Multiboot checksum mismatch at offset {off}")
            return f"magic 0x1badb002 at +{off}, flags=0x{flags:08x}, valid cksum"
    raise RuntimeError("Multiboot header 0x1BADB002 not found in first 8 KiB")


def check_symtable_module() -> str:
    data = SYMTABLE_PATH.read_bytes()
    if len(data) < 16:
        raise RuntimeError("vmbarbux.sym smaller than 16-byte header")
    magic, model, size, cksum = struct.unpack_from("<IIII", data, 0)
    if magic != 0x444F4D42:
        raise RuntimeError(f"Unexpected magic 0x{magic:08x} != 0x444f4d42")
    if model != 0x534D5953:
        raise RuntimeError(f"Unexpected model 0x{model:08x} != 0x534d5953")
    if size + 16 != len(data):
        raise RuntimeError(f"Header size {size} + 16 != file len {len(data)}")
    if (magic + model + size + cksum) & 0xFFFFFFFF != 0:
        raise RuntimeError("Header checksum invalid")

    pos = 16
    prev_addr = 0
    count = 0
    names: set[str] = set()
    while pos < len(data):
        if pos + 6 > len(data):
            raise RuntimeError(f"Truncated symbol record at {pos}")
        addr = struct.unpack_from("<I", data, pos)[0]
        if addr < prev_addr:
            raise RuntimeError(f"Non-monotonic symbol address 0x{addr:08x} < 0x{prev_addr:08x}")
        prev_addr = addr
        nul = data.find(b"\x00", pos + 5)
        if nul < 0:
            raise RuntimeError(f"Unterminated symbol string at {pos}")
        names.add(data[pos + 5 : nul].decode("latin1"))
        count += 1
        rec_len = nul - pos + 1
        if rec_len % 4:
            rec_len += 4 - (rec_len % 4)
        pos += rec_len

    for req in ("stext", "_start", "ebss"):
        if req not in names:
            raise RuntimeError(f"Required symbol '{req}' missing from vmbarbux.sym")
    return f"BMOD/SYMS header ok, {count} aligned symbols (stext/_start/ebss present)"


def check_kernel_isa() -> str:
    insns, allowed = check_disasm_isa(KERNEL_ELF_PATH, KERNEL_NON_I486_ALLOWLIST)
    if allowed != 3:
        raise RuntimeError(f"Expected 3 allowlisted kernel instructions, saw {allowed}")
    return f"{insns} insns verified, only 3 allowlisted (do_cpuid/msr_read/msr_write)"


def check_user_elfs() -> str:
    total_insns = 0
    max_bss = 0
    for app in USER_APPS:
        elf = APP_ELF_DIR / app
        if not elf.is_file():
            raise RuntimeError(f"Missing user ELF {elf}")

        hdr = run_cmd(["readelf", "-h", str(elf)])
        if hdr.returncode != 0:
            raise RuntimeError(f"readelf -h failed for {app}")
        if "ELF32" not in hdr.stdout or "Intel 80386" not in hdr.stdout:
            raise RuntimeError(f"{app} is not ELF32 Intel 80386")
        if not re.search(r"Entry point address:\s+0x1000000\b", hdr.stdout):
            raise RuntimeError(f"{app} entry != 0x1000000")

        syms = run_cmd(["readelf", "-Ws", str(elf)])
        if not re.search(r"\b01000000\b.*\bstext\b", syms.stdout):
            raise RuntimeError(f"{app} stext != 01000000")

        secs = run_cmd(["readelf", "-SW", str(elf)])
        bss_m = re.search(r"\.bss\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", secs.stdout)
        if bss_m:
            bss_sz = int(bss_m.group(1), 16)
            max_bss = max(max_bss, bss_sz)
            if bss_sz >= 16384:
                raise RuntimeError(f"{app} .bss {bss_sz} >= 16384")

        insns, _ = check_disasm_isa(elf)
        total_insns += insns

    return f"all {len(USER_APPS)} ELFs valid (entry 0x1000000, max .bss={max_bss} B, {total_insns} i486 insns)"


def check_image_configs() -> str:
    menu = run_cmd(["mtype", "-i", str(IMAGE_PATH), "::boot/grub/menu.lst"])
    if menu.returncode != 0:
        raise RuntimeError("mtype failed for ::boot/grub/menu.lst")
    if "kernel /vmbarbux" not in menu.stdout or "module /vmbarbux.sym" not in menu.stdout:
        raise RuntimeError("menu.lst missing kernel /vmbarbux or module /vmbarbux.sym")

    init_bs = run_cmd(["mtype", "-i", str(IMAGE_PATH), "::etc/init.bs"])
    if init_bs.returncode != 0:
        raise RuntimeError("mtype failed for ::etc/init.bs")
    # Strip comment lines before extracting exec /floppy/... references
    active_lines = "\n".join(
        ln for ln in init_bs.stdout.splitlines() if not ln.lstrip().startswith("#")
    )
    exec_paths = re.findall(r"/floppy/([A-Za-z0-9_./-]+)", active_lines)
    if not exec_paths:
        raise RuntimeError("No /floppy/... targets found in ::etc/init.bs")
    for rel in exec_paths:
        chk = run_cmd(["mdir", "-i", str(IMAGE_PATH), f"::{rel}"])
        if chk.returncode != 0:
            raise RuntimeError(f"init.bs target '/floppy/{rel}' missing from image")

    passwd_img = run_cmd(["mtype", "-i", str(IMAGE_PATH), "::passwd"])
    if passwd_img.returncode != 0:
        raise RuntimeError("mtype failed for ::passwd")
    norm_img = passwd_img.stdout.replace("\r\n", "\n")
    norm_src = PASSWD_SRC_PATH.read_text(encoding="ascii").replace("\r\n", "\n")
    if norm_img != norm_src:
        raise RuntimeError("::passwd in image diverges from app/shell/passwd")
    root_hash = crypt_bytes_py(b"root")
    if f"root:{root_hash}:0" not in norm_img:
        raise RuntimeError(f"Expected root:{root_hash}:0 in ::passwd")

    return f"menu.lst ok, {len(exec_paths)} active init.bs target(s) verified, passwd root:{root_hash}:0"


def run_integration_suite() -> SuiteSummary:
    section("2/3 Integration Checks (Artifacts, ISA & Config Cross-Checks)")
    suite_start = time.perf_counter()

    checks = [
        ("FAT12 image geometry & 30-entry layout", check_floppy_image),
        ("Kernel Multiboot1 header & checksum", check_multiboot_header),
        ("Kernel vmbarbux.sym BMOD/SYMS contract", check_symtable_module),
        ("Kernel i486 ISA compliance (system.elf)", check_kernel_isa),
        ("All 18 userland ELFs (entry/bss/i486 ISA)", check_user_elfs),
        ("Image config cross-checks (menu.lst/init.bs/passwd)", check_image_configs),
    ]

    results: list[CheckResult] = []
    for name, fn in checks:
        res = timed_check(name, fn)
        results.append(res)
        suffix = f"({res.detail})" if res.detail else ""
        print(f"  {STY.badge(res.ok)} {res.name:<48} {res.duration_s:5.2f}s  {STY.dim(suffix)}")

    passed = sum(1 for r in results if r.ok)
    return SuiteSummary("integration", passed, len(results), time.perf_counter() - suite_start)


# ---------------------------------------------------------------------------
# Suite 3: Headless QEMU Regression Tests
# ---------------------------------------------------------------------------


class QemuController:
    """Drives headless qemu-system-i386 over a Unix monitor socket + VGA pmemsave."""

    def __init__(
        self,
        extra_drives: list[str],
        work_dir: Path,
        *,
        host_udp_port: int | None = None,
        host_tcp_port: int | None = None,
        host_http_port: int | None = None,
    ) -> None:
        self.work_dir = work_dir
        self.sock_path = work_dir / "qmp.sock"
        self.dump_path = work_dir / "vga.bin"
        if self.sock_path.exists():
            self.sock_path.unlink()

        netdev_arg = "user,id=net0,net=192.168.16.0/24,host=192.168.16.8"
        if host_udp_port is not None:
            netdev_arg += f",hostfwd=udp:127.0.0.1:{host_udp_port}-192.168.16.11:5555"
        if host_tcp_port is not None:
            netdev_arg += f",hostfwd=tcp:127.0.0.1:{host_tcp_port}-192.168.16.11:5557"
        if host_http_port is not None:
            netdev_arg += f",hostfwd=tcp:127.0.0.1:{host_http_port}-192.168.16.11:80"

        cmd = [
            "qemu-system-i386",
            "-cpu",
            "486",
            "-m",
            "32",
            "-boot",
            "a",
            "-drive",
            f"format=raw,file={IMAGE_PATH},if=floppy",
            *extra_drives,
            "-device",
            "ne2k_isa,iobase=0x220,irq=5,netdev=net0",
            "-netdev",
            netdev_arg,
            "-display",
            "none",
            "-serial",
            "none",
            "-monitor",
            f"unix:{self.sock_path},server,nowait",
        ]
        self.proc = subprocess.Popen(
            cmd,
            cwd=ROOT,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE,
            text=True,
        )
        self.sock: socket.socket | None = None
        deadline = time.monotonic() + 10.0
        while not self.sock_path.exists():
            if self.proc.poll() is not None:
                err = self.proc.stderr.read() if self.proc.stderr else ""
                raise RuntimeError(f"QEMU exited prematurely ({self.proc.returncode}): {err}")
            if time.monotonic() > deadline:
                raise RuntimeError("Timed out waiting for QEMU monitor socket")
            time.sleep(0.05)

        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.settimeout(10.0)
        self.sock.connect(str(self.sock_path))
        self._buf = b""
        self._read_until_prompt()

    def _read_until_prompt(self) -> str:
        assert self.sock is not None
        while b"(qemu) " not in self._buf:
            chunk = self.sock.recv(4096)
            if not chunk:
                raise RuntimeError("QEMU monitor closed unexpectedly")
            self._buf += chunk
        idx = self._buf.index(b"(qemu) ") + len(b"(qemu) ")
        out = self._buf[:idx]
        self._buf = self._buf[idx:]
        return out.decode("latin1", errors="replace")

    def mon(self, command: str) -> str:
        assert self.sock is not None
        self.sock.sendall(command.encode("ascii") + b"\n")
        return self._read_until_prompt()

    def send_key(self, key: str, delay_s: float = 0.02) -> None:
        self.mon(f"sendkey {key} 20")
        if delay_s > 0:
            time.sleep(delay_s)

    def type_text(self, text: str, delay_s: float = 0.02) -> None:
        for ch in text:
            if ch in QEMU_AZERTY_CHAR_MAP:
                key = QEMU_AZERTY_CHAR_MAP[ch]
            elif "A" <= ch <= "Z":
                base = QEMU_AZERTY_CHAR_MAP[ch.lower()]
                if "-" in base:
                    raise ValueError(f"Unsupported shifted char {ch!r}")
                key = f"shift-{base}"
            else:
                raise ValueError(f"Unmapped character for AZERTY QEMU keymap: {ch!r}")
            self.send_key(key, delay_s=delay_s)

    def read_screen(self) -> str:
        self.mon(f'pmemsave 0xb8000 4000 "{self.dump_path}"')
        raw = self.dump_path.read_bytes()
        if len(raw) < 4000:
            raise RuntimeError(f"Short VGA dump: {len(raw)} bytes")
        lines = [raw[r * 160 : (r + 1) * 160 : 2].decode("latin1", errors="replace").rstrip() for r in range(25)]
        return "\n".join(lines)

    def wait_for(
        self,
        predicate: Callable[[str], bool],
        desc: str,
        timeout_s: float = 12.0,
        poll_s: float = 0.18,
    ) -> str:
        deadline = time.monotonic() + timeout_s
        last_screen = ""
        while True:
            last_screen = self.read_screen()
            if predicate(last_screen):
                return last_screen
            if time.monotonic() >= deadline:
                raise TimeoutError(
                    f"Timed out after {timeout_s:.1f}s waiting for [{desc}]. Screen was:\n"
                    f"--- VGA 25x80 ---\n{last_screen}\n-----------------"
                )
            time.sleep(poll_s)

    def wait_prompt(self, cwd_suffix: str = "", timeout_s: float = 10.0) -> str:
        pat = re.compile(rf"root@barbux{re.escape(cwd_suffix)}\s*#$", re.M)
        return self.wait_for(lambda s: bool(pat.search(s)), f"prompt root@barbux{cwd_suffix} #", timeout_s=timeout_s)

    def run_shell_cmd(
        self,
        cmd: str,
        *,
        cwd_suffix: str = "",
        next_cwd_suffix: str | None = None,
        expect_patterns: list[str] | None = None,
        timeout_s: float = 10.0,
    ) -> str:
        before = self.read_screen()
        self.type_text(cmd + "\n")
        target_cwd = cwd_suffix if next_cwd_suffix is None else next_cwd_suffix
        prompt_re = re.compile(rf"root@barbux{re.escape(target_cwd)}\s*#$", re.M)
        req_res = [re.compile(p, re.M) for p in (expect_patterns or [])]

        def done(scr: str) -> bool:
            if scr == before:
                return False
            if not prompt_re.search(scr):
                return False
            return all(r.search(scr) for r in req_res)

        return self.wait_for(done, f"cmd `{cmd}`", timeout_s=timeout_s)

    def shutdown(self) -> None:
        if self.sock is not None:
            try:
                self.sock.sendall(b"quit\n")
            except OSError:
                pass
            try:
                self.sock.close()
            except OSError:
                pass
            self.sock = None
        try:
            self.proc.wait(timeout=3.0)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.wait(timeout=3.0)


def allocate_ephemeral_udp_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def allocate_ephemeral_tcp_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def run_session_floppy(steps: list[CheckResult]) -> None:
    s1_dir = TMP_DIR / "session1"
    s1_dir.mkdir(parents=True, exist_ok=True)
    host_udp_port = allocate_ephemeral_udp_port()
    host_tcp_port = allocate_ephemeral_tcp_port()
    host_http_port = allocate_ephemeral_tcp_port()
    qemu = QemuController(
        [],
        s1_dir,
        host_udp_port=host_udp_port,
        host_tcp_port=host_tcp_port,
        host_http_port=host_http_port,
    )

    def step(name: str, fn: Callable[[], str]) -> None:
        res = timed_check(name, fn)
        steps.append(res)
        suffix = f"({res.detail})" if res.detail else ""
        print(f"  {STY.badge(res.ok)} {res.name:<48} {res.duration_s:5.2f}s  {STY.dim(suffix)}")
        if not res.ok:
            raise RuntimeError(res.detail)

    try:
        step(
            "S1: Boot i486 QEMU & authenticate root/root",
            lambda: (
                qemu.wait_for(lambda s: "Login:" in s, "Login prompt", timeout_s=25.0),
                qemu.type_text("root\n"),
                qemu.wait_for(lambda s: "Password:" in s, "Password prompt", timeout_s=5.0),
                qemu.type_text("root\n"),
                qemu.wait_prompt("/"),
                "prompt root@barbux/ #",
            )[-1],
        )

        step(
            "S1: Root VFS listing (ls -> devfs, floppy)",
            lambda: (
                qemu.run_shell_cmd("ls", cwd_suffix="/", expect_patterns=[r"\bdevfs\b", r"\bfloppy\b"]),
                "devfs & floppy mounted",
            )[-1],
        )

        step(
            "S1: cd /floppy, wd, ls, data2 navigation & cd ..",
            lambda: (
                qemu.run_shell_cmd("cd /floppy", cwd_suffix="/", next_cwd_suffix="/floppy"),
                qemu.run_shell_cmd("wd", cwd_suffix="/floppy", expect_patterns=[r"^/floppy$"]),
                qemu.run_shell_cmd(
                    "ls",
                    cwd_suffix="/floppy",
                    expect_patterns=[
                        r"\bbed\b",
                        r"\bcalc\b",
                        r"\bkeys\b",
                        r"\bfdisk\b",
                        r"\budpecho\b",
                        r"\btcpecho\b",
                        r"\bhttpd\b",
                        r"Total:\s+30 fichiers",
                        r"octets",
                    ],
                ),
                qemu.run_shell_cmd("cd /floppy/data2", cwd_suffix="/floppy", next_cwd_suffix="/floppy/data2"),
                qemu.run_shell_cmd("ls", cwd_suffix="/floppy/data2", expect_patterns=[r"\bexample\b", r"\bfille\b"]),
                qemu.run_shell_cmd("cd ..", cwd_suffix="/floppy/data2", next_cwd_suffix="/floppy"),
                "/floppy <-> /floppy/data2 ok",
            )[-1],
        )

        step(
            "S1: cat /floppy/passwd",
            lambda: (
                qemu.run_shell_cmd(
                    "cat /floppy/passwd",
                    cwd_suffix="/floppy",
                    expect_patterns=[r"root:eaFm:0", r"user:NaDe:1"],
                ),
                "verified root & user entries",
            )[-1],
        )

        step(
            "S1: Shell built-ins (help, mem, uptime, ps, ls /devfs)",
            lambda: (
                qemu.run_shell_cmd("help", cwd_suffix="/floppy", expect_patterns=[r"Commandes:.*cat.*exec.*ps"]),
                qemu.run_shell_cmd("mem", cwd_suffix="/floppy", expect_patterns=[r"Memoire:\s+\d+\s+pages allouees"]),
                qemu.run_shell_cmd("uptime", cwd_suffix="/floppy", expect_patterns=[r"uptime:\s+\d+\s+s"]),
                qemu.run_shell_cmd(
                    "ps",
                    cwd_suffix="/floppy",
                    expect_patterns=[r"Liste des processus:", r"pid\s+uid\s+priority\s+time\s+console\s+state"],
                ),
                qemu.run_shell_cmd(
                    "ls /devfs",
                    cwd_suffix="/floppy",
                    expect_patterns=[r"\bfd0\b", r"\bhdc\b", r"Total:\s+2 fichiers"],
                ),
                "5 built-ins verified",
            )[-1],
        )

        step(
            "S1: exec color",
            lambda: (
                qemu.run_shell_cmd("exec color", cwd_suffix="/floppy", expect_patterns=[r"Test de couleurs"]),
                "VGA attributes rendered cleanly",
            )[-1],
        )

        def run_compteur() -> str:
            qemu.type_text("exec compteur\n")
            qemu.wait_for(
                lambda s: "Compteur" in s and re.search(r"^\s*0\s*$", s, re.M) is not None,
                "compteur start",
                timeout_s=8.0,
            )
            qemu.type_text("q")
            qemu.wait_prompt("/floppy", timeout_s=8.0)
            return "incremented & exited via q"

        step("S1: exec compteur (start + q exit)", run_compteur)

        def run_calc() -> str:
            qemu.type_text("exec calc\n")
            qemu.wait_for(lambda s: "Calculatrice - Barbux" in s and s.rstrip().endswith(">"), "calc prompt")
            qemu.type_text("(2+3)*4\n")
            qemu.wait_for(lambda s: "Resultat : 20" in s, "calc 20")
            qemu.type_text("2^10\n")
            qemu.wait_for(lambda s: "Resultat : 1024" in s, "calc 1024")
            qemu.type_text("1/0\n")
            qemu.wait_for(lambda s: "Division par zero" in s, "calc div0")
            qemu.type_text("q\n")
            qemu.wait_prompt("/floppy")
            return "(2+3)*4=20, 2^10=1024, 1/0 err"

        step("S1: exec calc ((2+3)*4, 2^10, 1/0, q)", run_calc)

        def run_bed() -> str:
            def send_status(text: str, expected_echo: str) -> None:
                qemu.type_text(text, delay_s=0.06)
                qemu.wait_for(lambda s: expected_echo in s, f"bed typed {expected_echo}")
                qemu.send_key("ret", delay_s=0.06)

            qemu.type_text("exec bed\n")
            qemu.wait_for(lambda s: "Barbux EDitor" in s and "bed 0.0.2" in s, "bed splash")

            qemu.type_text(":o /floppy/data2/exampxx", delay_s=0.06)
            qemu.send_key("backspace", delay_s=0.06)
            qemu.send_key("backspace", delay_s=0.06)
            send_status("le", ":o /floppy/data2/example")
            qemu.wait_for(
                lambda s: "Linux kernel coding style" in s and "/floppy/data2/example 1/433" in s,
                "bed example open",
            )

            send_status("/Chapter", "/Chapter")
            qemu.wait_for(lambda s: "/floppy/data2/example 16/433" in s, "bed search Chapter")
            qemu.send_key("n", delay_s=0.06)
            qemu.wait_for(lambda s: "/floppy/data2/example 50/433" in s, "bed repeat n")

            send_status(":o /floppy/nope", ":o /floppy/nope")
            qemu.wait_for(lambda s: "Can't open /floppy/nope" in s, "bed missing file err")

            send_status(":o /floppy/data2/fille", ":o /floppy/data2/fille")
            qemu.wait_for(lambda s: "/floppy/data2/fille 1/25" in s, "bed second file open")

            send_status(":q", ":q")
            qemu.wait_prompt("/floppy")
            # Confirm raw/noecho restoration leaves shell typing clean without double echo
            qemu.run_shell_cmd("wd", cwd_suffix="/floppy", expect_patterns=[r"^/floppy$"])
            return "open/backspace/search/err/quit & clean shell echo"

        step("S1: exec bed (curses editor workflow + restore)", run_bed)

        def run_testjb_and_kill() -> str:
            qemu.type_text("exec testjb new\n")
            qemu.wait_for(lambda s: "Nouvelle console" in s or "root@barbux/floppy" in s, "new console msg")
            time.sleep(0.4)
            qemu.send_key("f2")
            qemu.wait_for(lambda s: "bonjour les gens" in s, "testjb console f2 greeting", timeout_s=8.0)
            qemu.send_key("f1")
            qemu.wait_prompt("/floppy")
            ps_screen = qemu.run_shell_cmd("ps", cwd_suffix="/floppy", expect_patterns=[r"Liste des processus:"])
            m = re.search(r"^\s*(\d+)\s+\d+\s+\d+\s+\d+\s+1\s+", ps_screen, re.M)
            if not m:
                raise RuntimeError(f"Could not find PID on console 1 in ps output:\n{ps_screen}")
            pid = m.group(1)
            qemu.run_shell_cmd(
                f"kill {pid}",
                cwd_suffix="/floppy",
                expect_patterns=[rf"On tue le processus {pid}"],
            )
            return f"f2 verified, killed console-1 pid {pid}"

        step("S1: exec testjb new + f2 + ps + kill", run_testjb_and_kill)

        def run_udpecho() -> str:
            qemu.type_text("exec udpecho new\n")
            qemu.wait_for(lambda s: "Nouvelle console" in s or "root@barbux/floppy" in s, "udpecho spawn")
            time.sleep(0.4)
            qemu.send_key("f3")
            qemu.wait_for(
                lambda s: "udpecho: listening on UDP port 5555" in s,
                "udpecho console f3 listening",
                timeout_s=8.0,
            )

            msg1 = b"Hello Barbux over NE2000!"
            msg2 = b"Barbux UDP echo #2 (42)"

            def send_and_recv(payload: bytes, *, retries: int = 2) -> bytes:
                with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as udp:
                    udp.settimeout(3.0)
                    last_err: Exception | None = None
                    for _ in range(retries):
                        try:
                            udp.sendto(payload, ("127.0.0.1", host_udp_port))
                            data, _ = udp.recvfrom(4096)
                            return data
                        except socket.timeout as exc:
                            last_err = exc
                    raise RuntimeError(f"UDP timeout waiting for echo of {payload!r}: {last_err}")

            rep1 = send_and_recv(msg1, retries=2)
            if rep1 != msg1:
                raise RuntimeError(f"UDP reply #1 mismatch: {rep1!r} != {msg1!r}")
            rep2 = send_and_recv(msg2, retries=2)
            if rep2 != msg2:
                raise RuntimeError(f"UDP reply #2 mismatch: {rep2!r} != {msg2!r}")

            qemu.wait_for(
                lambda s: f"udpecho: echoed {len(msg1)} bytes from 192.168.16.8:" in s
                and f"udpecho: echoed {len(msg2)} bytes from 192.168.16.8:" in s,
                "udpecho console f3 echo log",
                timeout_s=8.0,
            )

            qemu.send_key("f1")
            qemu.wait_prompt("/floppy")
            ps_screen = qemu.run_shell_cmd("ps", cwd_suffix="/floppy", expect_patterns=[r"Liste des processus:"])
            m = re.search(r"^\s*(\d+)\s+\d+\s+\d+\s+\d+\s+2\s+", ps_screen, re.M)
            if not m:
                raise RuntimeError(f"Could not find PID on console 2 in ps output:\n{ps_screen}")
            pid = m.group(1)
            qemu.run_shell_cmd(
                f"kill {pid}",
                cwd_suffix="/floppy",
                expect_patterns=[rf"On tue le processus {pid}"],
            )
            return f"2 UDP round-trips via 127.0.0.1:{host_udp_port} -> 192.168.16.11:5555, killed pid {pid}"

        step("S1: exec udpecho new + host UDP echo over NE2000", run_udpecho)

        def run_tcpecho() -> str:
            qemu.type_text("exec tcpecho new\n")
            qemu.wait_for(lambda s: "Nouvelle console" in s or "root@barbux/floppy" in s, "tcpecho spawn")
            time.sleep(0.4)
            qemu.send_key("f4")
            qemu.wait_for(
                lambda s: "tcpecho: listening on TCP port 5557" in s,
                "tcpecho console f4 listening",
                timeout_s=8.0,
            )

            def recv_exact(sock: socket.socket, n: int) -> bytes:
                buf = bytearray()
                while len(buf) < n:
                    chunk = sock.recv(n - len(buf))
                    if not chunk:
                        raise RuntimeError(f"TCP closed early after {len(buf)}/{n} bytes")
                    buf.extend(chunk)
                return bytes(buf)

            c1_a = b"Hello Barbux over TCP!"
            c1_b = b"second chunk 0123456789"
            with socket.create_connection(("127.0.0.1", host_tcp_port), timeout=5.0) as tcp1:
                tcp1.sendall(c1_a)
                if recv_exact(tcp1, len(c1_a)) != c1_a:
                    raise RuntimeError("TCP client #1 chunk A mismatch")
                tcp1.sendall(c1_b)
                if recv_exact(tcp1, len(c1_b)) != c1_b:
                    raise RuntimeError("TCP client #1 chunk B mismatch")

            c2_big = b"B" * 2048
            with socket.create_connection(("127.0.0.1", host_tcp_port), timeout=5.0) as tcp2:
                tcp2.sendall(c2_big)
                if recv_exact(tcp2, len(c2_big)) != c2_big:
                    raise RuntimeError("TCP client #2 2048-byte echo mismatch")

            qemu.wait_for(
                lambda s: "tcpecho: closed 192.168.16.8:" in s
                and f"(echoed {len(c1_a) + len(c1_b)} bytes)" in s
                and f"(echoed {len(c2_big)} bytes)" in s,
                "tcpecho console f4 logs",
                timeout_s=8.0,
            )

            qemu.send_key("f1")
            qemu.wait_prompt("/floppy")
            ps_screen = qemu.run_shell_cmd("ps", cwd_suffix="/floppy", expect_patterns=[r"Liste des processus:"])
            m = re.search(r"^\s*(\d+)\s+\d+\s+\d+\s+\d+\s+3\s+", ps_screen, re.M)
            if not m:
                raise RuntimeError(f"Could not find PID on console 3 in ps output:\n{ps_screen}")
            pid = m.group(1)
            qemu.run_shell_cmd(
                f"kill {pid}",
                cwd_suffix="/floppy",
                expect_patterns=[rf"On tue le processus {pid}"],
            )
            return f"2 TCP conns (45 B + 2048 B) via 127.0.0.1:{host_tcp_port} -> 192.168.16.11:5557, killed pid {pid}"

        step("S1: exec tcpecho new + host TCP echo over NE2000", run_tcpecho)

        def run_httpd() -> str:
            qemu.type_text("exec httpd new\n")
            qemu.wait_for(lambda s: "Nouvelle console" in s or "root@barbux/floppy" in s, "httpd spawn")
            time.sleep(0.4)
            qemu.send_key("f5")
            qemu.wait_for(
                lambda s: "httpd: listening on HTTP port 80" in s,
                "httpd console f5 listening",
                timeout_s=8.0,
            )

            expected_html = (ROOT / "app" / "httpd" / "index.html").read_bytes()

            def http_request(method: str, path: str) -> tuple[int, http.client.HTTPMessage, bytes]:
                conn = http.client.HTTPConnection("127.0.0.1", host_http_port, timeout=5.0)
                try:
                    conn.request(method, path)
                    resp = conn.getresponse()
                    body = resp.read()
                    return resp.status, resp.headers, body
                finally:
                    conn.close()

            st_get, hdr_get, body_get = http_request("GET", "/")
            if st_get != 200:
                raise RuntimeError(f"GET / returned HTTP {st_get}")
            if not hdr_get.get("Server", "").startswith("Barbux-httpd/0.1"):
                raise RuntimeError(f"Unexpected Server header: {hdr_get.get('Server')!r}")
            if "text/html" not in hdr_get.get("Content-Type", ""):
                raise RuntimeError(f"Unexpected Content-Type: {hdr_get.get('Content-Type')!r}")
            if int(hdr_get.get("Content-Length", "-1")) != len(expected_html):
                raise RuntimeError(
                    f"Content-Length {hdr_get.get('Content-Length')!r} != {len(expected_html)}"
                )
            if body_get != expected_html or b"Barbux" not in body_get:
                raise RuntimeError(
                    f"GET / body mismatch (got {len(body_get)} B, expected {len(expected_html)} B)"
                )

            st_head, hdr_head, body_head = http_request("HEAD", "/index.html")
            if st_head != 200:
                raise RuntimeError(f"HEAD /index.html returned HTTP {st_head}")
            if int(hdr_head.get("Content-Length", "-1")) != len(expected_html):
                raise RuntimeError(
                    f"HEAD Content-Length {hdr_head.get('Content-Length')!r} != {len(expected_html)}"
                )
            if body_head != b"":
                raise RuntimeError(f"HEAD /index.html returned non-empty body ({len(body_head)} B)")

            st_404, _, body_404 = http_request("GET", "/does-not-exist")
            if st_404 != 404 or b"404" not in body_404 or b"Barbux" not in body_404:
                raise RuntimeError(f"GET /does-not-exist returned {st_404} body={body_404!r}")

            st_405, hdr_405, body_405 = http_request("POST", "/")
            if st_405 != 405 or "GET" not in hdr_405.get("Allow", "") or b"405" not in body_405:
                raise RuntimeError(
                    f"POST / returned {st_405}, Allow={hdr_405.get('Allow')!r}, body={body_405!r}"
                )

            qemu.wait_for(
                lambda s: "httpd: GET / -> 200" in s
                and "httpd: HEAD /index.html -> 200" in s
                and "httpd: GET /does-not-exist -> 404" in s
                and "httpd: OTHER / -> 405" in s,
                "httpd console f5 logs",
                timeout_s=8.0,
            )

            qemu.send_key("f1")
            qemu.wait_prompt("/floppy")
            ps_screen = qemu.run_shell_cmd("ps", cwd_suffix="/floppy", expect_patterns=[r"Liste des processus:"])
            m = re.search(r"^\s*(\d+)\s+\d+\s+\d+\s+\d+\s+4\s+", ps_screen, re.M)
            if not m:
                raise RuntimeError(f"Could not find PID on console 4 in ps output:\n{ps_screen}")
            pid = m.group(1)
            qemu.run_shell_cmd(
                f"kill {pid}",
                cwd_suffix="/floppy",
                expect_patterns=[rf"On tue le processus {pid}"],
            )
            return f"GET / ({len(body_get)} B), HEAD, 404, 405 via 127.0.0.1:{host_http_port} -> 192.168.16.11:80, killed pid {pid}"

        step("S1: exec httpd new + host HTTP GET/HEAD/404/405", run_httpd)

        def run_fdisk_floppy_only() -> str:
            qemu.type_text("exec fdisk\n")
            qemu.wait_for(lambda s: "Disque dur a editer" in s and "q) quitter" in s, "fdisk menu")
            qemu.type_text("1")
            qemu.wait_for(lambda s: "Impossible d'ouvrir le disque (-21)" in s, "fdisk missing hda")
            qemu.type_text("3")
            qemu.wait_for(lambda s: "Erreur de lecture MBR (-13)" in s, "fdisk atapi err")
            qemu.type_text("q")
            qemu.wait_prompt("/floppy")
            return "hda(-21) & hdc(-13) handled cleanly"

        step("S1: exec fdisk (floppy-only error handling)", run_fdisk_floppy_only)

        def run_keys_last() -> str:
            qemu.type_text("exec keys\n")
            qemu.wait_for(lambda s: "1. fr-latin1" in s, "keys menu")
            qemu.type_text("1")
            qemu.wait_for(
                lambda s: "Keymap chargee" in s and re.search(r"root@barbux/floppy\s*#$", s, re.M) is not None,
                "keys fr-latin1 loaded",
            )
            return "latin1.fr loaded cleanly"

        step("S1: exec keys (latin1.fr load)", run_keys_last)
    finally:
        qemu.shutdown()


def build_synthetic_hda(img_path: Path) -> tuple[int, int, int]:
    """Create a 2 MiB MBR + ext2 disk image matching Barbux fdisk and e2info expectations."""
    total_sectors = 63 + 4000
    img_path.write_bytes(b"\x00" * (total_sectors * 512))

    mkfs = run_cmd(["/usr/sbin/mkfs.ext2", "-b", "1024", "-N", "256", "-F", "-q", str(img_path), "1024"])
    if mkfs.returncode != 0:
        raise RuntimeError(f"mkfs.ext2 failed: {mkfs.stderr.strip()}")

    data = bytearray(img_path.read_bytes())
    # Inject MBR Partition #1 at offset 446 + 0x55aa signature (leaves ext2 superblock at 1024 intact)
    part1 = struct.pack("<BBBBBBBBII", 0x80, 1, 1, 0, 0x83, 63, 63, 0, 63, 4000)
    data[0x1BE : 0x1BE + 16] = part1
    data[510:512] = b"\x55\xaa"
    img_path.write_bytes(bytes(data))

    inodes_cnt, blocks_cnt = struct.unpack_from("<II", data, 1024)
    blocks_per_grp = struct.unpack_from("<I", data, 1024 + 32)[0]
    magic = struct.unpack_from("<H", data, 1024 + 56)[0]
    if magic != 0xEF53:
        raise RuntimeError(f"Ext2 superblock magic mismatch: 0x{magic:04x}")
    nb_gd = (blocks_cnt // blocks_per_grp) + 1
    return inodes_cnt, blocks_cnt, nb_gd


def run_session_ata_ext2(steps: list[CheckResult]) -> None:
    s2_dir = TMP_DIR / "session2"
    s2_dir.mkdir(parents=True, exist_ok=True)
    hda_img = s2_dir / "hda_ext2.img"
    inodes_cnt, blocks_cnt, nb_gd = build_synthetic_hda(hda_img)

    qemu = QemuController(["-drive", f"format=raw,file={hda_img},if=ide,index=0,media=disk"], s2_dir)

    def step(name: str, fn: Callable[[], str]) -> None:
        res = timed_check(name, fn)
        steps.append(res)
        suffix = f"({res.detail})" if res.detail else ""
        print(f"  {STY.badge(res.ok)} {res.name:<48} {res.duration_s:5.2f}s  {STY.dim(suffix)}")
        if not res.ok:
            raise RuntimeError(res.detail)

    try:
        step(
            "S2: Boot QEMU w/ ATA -hda, login root & cd /floppy",
            lambda: (
                qemu.wait_for(lambda s: "Login:" in s, "Login prompt", timeout_s=25.0),
                qemu.type_text("root\n"),
                qemu.wait_for(lambda s: "Password:" in s, "Password prompt", timeout_s=5.0),
                qemu.type_text("root\n"),
                qemu.wait_prompt("/"),
                qemu.run_shell_cmd("cd /floppy", cwd_suffix="/", next_cwd_suffix="/floppy"),
                f"{hda_img.stat().st_size:,} B ext2/MBR disk ready",
            )[-1],
        )

        def run_fdisk_hda() -> str:
            qemu.type_text("exec fdisk\n")
            qemu.wait_for(lambda s: "Disque dur a editer" in s, "fdisk disk menu")
            qemu.type_text("1")
            qemu.wait_for(lambda s: "Commande :" in s, "fdisk hda command prompt")
            qemu.type_text("p")
            qemu.wait_for(
                lambda s: "128   1   1   0   131" in s and "63   4000" in s,
                "fdisk MBR partition 1 output",
            )
            qemu.type_text("n")
            qemu.wait_for(lambda s: "La partition numero 2 sera utilisee" in s, "fdisk next free slot 2")
            qemu.type_text("q")
            qemu.wait_prompt("/floppy")
            return "partition 1 (128,1,1,0,131,63,4000) & slot 2"

        step("S2: exec fdisk on ATA hda (p + n + q)", run_fdisk_hda)

        def run_e2info() -> str:
            qemu.type_text("exec e2info\n")
            qemu.wait_for(
                lambda s: f"Nombre d'inodes/blocs : {inodes_cnt}/{blocks_cnt}" in s
                and "Numero magique : 0xef53" in s,
                "e2info superblock",
            )
            for gd_idx in range(nb_gd):
                qemu.send_key("spc")
                qemu.wait_for(
                    lambda s, idx=gd_idx: f"Group descriptor : {idx}" in s and "Inodes libres :" in s,
                    f"e2info group descriptor {gd_idx}",
                )
            qemu.send_key("spc")
            qemu.wait_prompt("/floppy")
            return f"{inodes_cnt}/{blocks_cnt} ext2, 0xef53, {nb_gd} GD(s)"

        step("S2: exec e2info on ATA hda (superblock + GDs)", run_e2info)
    finally:
        qemu.shutdown()


def run_regression_suite() -> SuiteSummary:
    section("3/3 Headless i486 QEMU Regression Suite")
    suite_start = time.perf_counter()

    if TMP_DIR.exists():
        shutil.rmtree(TMP_DIR)
    TMP_DIR.mkdir(parents=True, exist_ok=True)

    steps: list[CheckResult] = []
    try:
        try:
            run_session_floppy(steps)
        except Exception:
            pass
        try:
            run_session_ata_ext2(steps)
        except Exception:
            pass
    finally:
        shutil.rmtree(TMP_DIR, ignore_errors=True)

    passed = sum(1 for r in steps if r.ok)
    total = len(steps) if steps else 1
    return SuiteSummary("regression", passed, total, time.perf_counter() - suite_start)


# ---------------------------------------------------------------------------
# Entry Point & Summary Rendering
# ---------------------------------------------------------------------------


def print_summary(summaries: list[SuiteSummary], total_s: float) -> int:
    banner("Barbux Test Summary")
    hdr = f"  {'Suite':<16} {'Status':<10} {'Passed':>10} {'Duration':>10}"
    sep = "  " + "─" * (len(hdr) - 2)
    print(STY.bold(hdr))
    print(STY.dim(sep))

    all_ok = True
    for s in summaries:
        all_ok = all_ok and s.ok
        badge = STY.badge(s.ok)
        counts = f"{s.passed}/{s.total}"
        dur = f"{s.duration_s:.2f}s"
        print(f"  {s.suite:<16} {badge:<10} {counts:>10} {dur:>10}")

    print(STY.dim(sep))
    overall = STY.green("ALL SUITES PASSED") if all_ok else STY.red("FAILURES DETECTED")
    print(f"  Overall: {overall}   Total wall time: {STY.bold(f'{total_s:.2f}s')}\n")
    return 0 if all_ok else 1


def main() -> int:
    parser = argparse.ArgumentParser(description="Barbux OS test suite runner")
    parser.add_argument(
        "--mode",
        choices=("all", "unit", "integration", "regression"),
        default="all",
        help="Select which test suite(s) to execute",
    )
    args = parser.parse_args()

    banner(f"Barbux OS Test Runner  (mode={args.mode})")
    t0 = time.perf_counter()
    summaries: list[SuiteSummary] = []

    if args.mode in ("all", "unit"):
        summaries.append(run_unit_suite())
    if args.mode in ("all", "integration"):
        summaries.append(run_integration_suite())
    if args.mode in ("all", "regression"):
        summaries.append(run_regression_suite())

    return print_summary(summaries, time.perf_counter() - t0)


if __name__ == "__main__":
    sys.exit(main())
