"""build_out 打包工具入口。

调用方式（优先使用第一种，与 ``Tool.sh build_out`` 保持一致）::

    python3 ./script/python/Tool/build_out/main.py
    python3 -m build_out.main
    python3 -c "import sys; sys.path.insert(0, '.../Tool'); from build_out.main import main; sys.exit(main())"

三种方式行为一致，因为本文件既是可直接执行的脚本，也是包内模块。
"""

from __future__ import annotations

import sys
from pathlib import Path
from typing import Sequence

# 允许「直接以脚本运行」：把包所在的 Tool/ 目录加入 sys.path，
# 这样 `from build_out.config import ...` 才能找到父包。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from build_out.config import parse_args  # noqa: E402
from build_out.pipeline import run  # noqa: E402
from build_out.project import ProjectPaths  # noqa: E402


def main(argv: Sequence[str] | None = None) -> int:
    """解析命令行参数并执行打包，返回进程退出码。"""
    opts = parse_args(argv)
    paths = ProjectPaths.detect(out_suffix=opts.out_suffix)
    return run(paths, opts)


if __name__ == "__main__":
    sys.exit(main())
