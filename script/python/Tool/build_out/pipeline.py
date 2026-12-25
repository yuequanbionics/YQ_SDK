"""打包流程编排。

把 ``steps`` 里的独立动作按固定顺序串起来，并负责：
- 前置检查（工程根可识别、输出目录可用）
- 步骤开关（``--skip``）
- 汇总报告
"""

from __future__ import annotations

from . import console
from .config import BuildOutOptions
from .project import ProjectPaths
from . import steps

# 步骤名 -> 展示名（同时用作 --skip 的取值）
STEP_NAMES = (
    "copy_project",
    "clean_release_artifacts",
    "merge_arch_libs",
    "clean_bin_top_level",
    "remove_library_sources",
    "comment_config_depends",
    "patch_root_cmakelists",
    "prune_to_out_tree",
    "strip_in_use_blocks",
    "remove_ai_readme",
)


def _run_step(name: str, paths: ProjectPaths, opts: BuildOutOptions) -> None:
    if not opts.is_step_enabled(name):
        console.warn(f"已跳过步骤：{name}")
        return
    func = getattr(steps, name)
    func(paths, opts)


def run(paths: ProjectPaths, opts: BuildOutOptions) -> int:
    """执行完整打包流程，成功返回 0。"""
    console.title("对外发布版打包 build_out")

    console.info(f"工程根目录：{paths.root}")
    console.info(f"输出目录：{paths.out}")
    console.info(
        "AI_README 处理策略：" + ("保留" if opts.keep_ai_readme else "删除")
    )
    if opts.dry_run:
        console.warn("dry-run 模式：不会修改任何文件")

    # 校验 --skip 取值，避免拼错的步骤名被静默忽略
    unknown = [name for name in opts.skip_steps if name not in STEP_NAMES]
    if unknown:
        console.error("--skip 存在未知步骤名：" + ", ".join(unknown))
        console.error("可选步骤：" + ", ".join(STEP_NAMES))
        return 2

    if not paths.root.is_dir():
        console.error(f"未能定位工程根目录：{paths.root}")
        return 1

    # 输出目录被删除重建后，前几步（copy_project）才能正确工作
    if opts.rebuild and paths.out.exists() and not opts.dry_run:
        console.info(f"输出目录已存在，将重新创建：{paths.out}")

    try:
        _run_step("copy_project", paths, opts)
        _run_step("clean_release_artifacts", paths, opts)
        _run_step("merge_arch_libs", paths, opts)
        _run_step("clean_bin_top_level", paths, opts)
        _run_step("remove_library_sources", paths, opts)
        _run_step("comment_config_depends", paths, opts)
        _run_step("patch_root_cmakelists", paths, opts)
        _run_step("prune_to_out_tree", paths, opts)
        _run_step("strip_in_use_blocks", paths, opts)
        _run_step("remove_ai_readme", paths, opts)
    except KeyboardInterrupt:
        console.error("用户中断打包")
        return 130
    except Exception as exc:  # noqa: BLE001 - CLI 顶层兜底，避免堆栈淹没日志
        console.error(f"打包过程出错：{exc}")
        if opts.verbose:
            import traceback

            traceback.print_exc()
        return 1

    console.title("打包完成")
    console.ok(f"发布版已生成：{paths.out}")
    return 0
