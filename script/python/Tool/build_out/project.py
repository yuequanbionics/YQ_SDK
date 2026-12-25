"""工程路径推导。

打包脚本只依赖「自身所在位置」来定位工程根，因此这里统一封装路径常量，
所有步骤都从 ``ProjectPaths`` 取路径，避免原脚本里一堆全局字符串变量。
"""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path


def _find_project_root(start: Path) -> Path:
    """向上回溯找到工程根。

    判定依据：存在 ``Tool.sh`` 与 ``CMakeLists.txt`` 的目录即工程根。
    这样无论脚本被放在 ``script/python/Tool/`` 的哪一层都能正确定位。
    """
    for candidate in (start, *start.parents):
        if (candidate / "Tool.sh").is_file() and (candidate / "CMakeLists.txt").is_file():
            return candidate
    # 兜底：沿用旧脚本约定（截断到 script/python/Tool 之前）
    return start.parents[3]


@dataclass(frozen=True)
class ProjectPaths:
    """工程根 + 输出目录的路径集合。

    ``out_suffix`` 可自定义输出目录后缀（默认 ``_out``），
    因此 ``out`` 及其派生属性都基于该后缀计算。
    """

    root: Path
    out_suffix: str = "_out"

    # ---- 输出目录（对外发布版）----
    @property
    def out(self) -> Path:
        return self.root.with_name(f"{self.root.name}{self.out_suffix}")

    @property
    def out_root(self) -> Path:
        """输出目录根（``out`` 的语义别名，供步骤代码统一使用）。"""
        return self.out

    # 输出目录下的关键路径（旧脚本用字符串拼接，这里改为属性便于复用）
    @property
    def out_git(self) -> Path:
        return self.out / ".git"

    @property
    def out_src(self) -> Path:
        return self.out / "src"

    @property
    def out_inc(self) -> Path:
        return self.out / "inc"

    @property
    def out_config(self) -> Path:
        return self.out / "config"

    @property
    def out_bin(self) -> Path:
        return self.out / "bin"

    @property
    def out_lib(self) -> Path:
        return self.out / "lib"

    @property
    def out_cmake(self) -> Path:
        return self.out / "CMakeLists.txt"

    @property
    def out_cmakelists(self) -> Path:
        """``out_cmake`` 的语义别名（步骤代码里统一用这个名字）。"""
        return self.out_cmake

    @property
    def out_ota_bag(self) -> Path:
        return self.out / "config" / "OTA_BAG"

    # ---- 需要在打包时清理的固定目标 ----
    @property
    def out_src_tool(self) -> Path:
        return self.out / "src" / "Tool"

    @property
    def out_make_config(self) -> Path:
        return self.out / "config" / "make_config"

    @property
    def out_doc_wps(self) -> Path:
        return self.out / "DOC" / "XHand-SDK-使用说明.wps"

    @property
    def out_bin_logs(self) -> Path:
        return self.out / "bin" / "logs"

    @property
    def out_build(self) -> Path:
        return self.out / "build"

    @property
    def out_config_txt(self) -> Path:
        return self.out / "config.txt"

    @property
    def out_ota_mcu_bl_hex(self) -> Path:
        return self.out_ota_bag / "mcu_bl_HEX"

    # ---- 架构库目录 ----
    @property
    def out_lib_ubuntu2004(self) -> Path:
        return self.out / "lib" / "ubuntu20.04"

    @property
    def out_lib_ubuntu2004_x86(self) -> Path:
        return self.out / "lib" / "ubuntu20.04" / "x86_64"

    @classmethod
    def detect(cls, out_suffix: str = "_out") -> "ProjectPaths":
        here = Path(__file__).resolve()
        return cls(root=_find_project_root(here), out_suffix=out_suffix)
