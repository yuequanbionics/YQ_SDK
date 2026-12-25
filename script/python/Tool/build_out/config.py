"""打包选项。

所有「可调开关」集中在这里，命令行参数最终解析成 ``BuildOutOptions``，
步骤函数只读这个对象，不再自己解析 argv。
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass, field
from pathlib import Path
from typing import Sequence

# 需要清理的 AI 说明文档文件名模式（工程内同时存在 AI_README.md / ai_readme_*.md）
AI_README_NAME_PATTERNS: tuple[str, ...] = ("AI_README.md", "ai_readme_*.md")


@dataclass
class BuildOutOptions:
    """打包行为开关。

    默认值 = 原脚本行为 + 新增「删除全部 AI_README.md」。
    """

    # 是否删除输出目录内所有 AI 说明文档（需求新增项，默认开）
    delete_ai_readme: bool = True

    # 与 delete_ai_readme 互斥的反向开关：True 时保留全部 AI_README.md
    keep_ai_readme: bool = False

    # 单测/调试用：只打印将执行的动作而不真正改文件
    dry_run: bool = False

    # 是否在开始时清空已存在的输出目录（原脚本行为：总是清空重建）
    rebuild: bool = True

    # 是否输出详细（逐文件）日志，原脚本默认就是详细输出
    verbose: bool = True

    # 输出目录名后缀，默认与原工程同名 + `_out`
    out_suffix: str = "_out"

    # 需要跳过的步骤名（供 CI 局部验证）
    skip_steps: tuple[str, ...] = field(default_factory=tuple)

    def is_step_enabled(self, step_name: str) -> bool:
        return step_name not in self.skip_steps


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="build_out/main.py",
        description="把工程打包成对外发布版本（默认：清空并重建 <工程名>_out）",
    )
    parser.add_argument(
        "--keep-ai-readme",
        dest="keep_ai_readme",
        action="store_true",
        help="保留输出目录内的全部 AI_README.md（默认删除）",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="只打印将执行的动作，不修改任何文件",
    )
    parser.add_argument(
        "--quiet",
        action="store_true",
        help="减少逐文件详细日志",
    )
    parser.add_argument(
        "--out-suffix",
        default="_out",
        help="输出目录后缀（默认 _out，即 <工程名>_out）",
    )
    parser.add_argument(
        "--skip",
        action="append",
        default=[],
        metavar="STEP",
        help="跳过指定步骤（可多次指定，例如 --skip remove_ai_readme）",
    )
    return parser


def parse_args(argv: Sequence[str] | None = None) -> BuildOutOptions:
    """把命令行参数解析成 ``BuildOutOptions``。"""
    ns = build_parser().parse_args(list(argv) if argv is not None else None)
    keep_ai_readme = bool(ns.keep_ai_readme)
    return BuildOutOptions(
        delete_ai_readme=not keep_ai_readme,
        keep_ai_readme=keep_ai_readme,
        dry_run=ns.dry_run,
        verbose=not ns.quiet,
        out_suffix=ns.out_suffix,
        skip_steps=tuple(ns.skip),
    )
