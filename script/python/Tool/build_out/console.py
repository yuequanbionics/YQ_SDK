"""统一日志输出。

原脚本到处是裸 ``print``，输出无分级、难以过滤。这里用同一套前缀区分
信息 / 成功 / 警告 / 错误，并保护非 UTF-8 终端（避免 emoji 触发编码异常）。
"""

from __future__ import annotations

import os
import sys


def _supports_unicode() -> bool:
    encoding = (sys.stdout.encoding or "").lower()
    return "utf" in encoding


def _safe_text(text: str) -> str:
    """在 ASCII-only 终端上做降级替换，保证日志永远打得出去。"""
    if _supports_unicode():
        return text
    replacements = {
        "✅": "[OK]",
        "❌": "[ERR]",
        "⚠": "[WARN]",
        "ℹ": "[INFO]",
        "→": "->",
        "：": ": ",
    }
    for src, dst in replacements.items():
        text = text.replace(src, dst)
    return text.encode("ascii", errors="replace").decode("ascii")


def _emit(text: str) -> None:
    print(_safe_text(text), flush=True)


def title(text: str, *, width: int = 72) -> None:
    """章节大标题。"""
    _emit("")
    _emit("=" * width)
    _emit(text)
    _emit("=" * width)


def section(text: str) -> None:
    """步骤小标题。"""
    _emit("")
    _emit("-" * 72)
    _emit(text)
    _emit("-" * 72)


def info(text: str) -> None:
    _emit(f"ℹ  {text}")


def ok(text: str) -> None:
    _emit(f"✅ {text}")


def warn(text: str) -> None:
    _emit(f"⚠️  {text}")


def error(text: str) -> None:
    _emit(f"❌ {text}")


def detail(text: str) -> None:
    """缩进明细，用于列表项。"""
    _emit(f"    {text}")


def raw(text: str = "") -> None:
    _emit(text)


def env_flag(name: str) -> bool:
    """读取布尔型环境变量（供测试/CI 使用）。"""
    return os.environ.get(name, "").strip().lower() in {"1", "true", "on", "yes"}
