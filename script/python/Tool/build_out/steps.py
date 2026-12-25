"""打包步骤实现。

每个公开函数对应原脚本里的一个独立动作，签名统一为
``xxx(paths, opts) -> 结果``，互不依赖全局状态，便于单独调用与测试。
步骤内部只做文件系统操作，不负责命令行解析与章节标题排版。

步骤清单（顺序即 pipeline 的执行顺序，函数名与 ``pipeline.STEP_NAMES`` 一一对应）：

1.  ``copy_project``              复制工程到输出目录
2.  ``clean_release_artifacts``   清理版本库元数据 / 构建缓存 / 临时配置
3.  ``merge_arch_libs``           合并架构库目录到 lib 根
4.  ``clean_bin_top_level``       删除 bin 顶层可执行文件
5.  ``remove_library_sources``    按 LIB_NAME 删除插件源码目录
6.  ``comment_config_depends``    注释 .config 中的 DEPENDS 行
7.  ``patch_root_cmakelists``     回填根 CMakeLists 的 import_shared_library
8.  ``prune_to_out_tree``         按 out 目录裁剪非发布目录树
9.  ``strip_in_use_blocks``       裁剪头文件 IN_USE 标记区间
10. ``remove_ai_readme``          可选：删除输出目录内全部 AI 说明文档
"""

from __future__ import annotations

import re
import shutil
from pathlib import Path

from . import console
from .config import AI_README_NAME_PATTERNS, BuildOutOptions
from .project import ProjectPaths

# ---------------------------------------------------------------------------
# 通用文件系统小工具（带 dry_run 保护）
# ---------------------------------------------------------------------------


def _remove_dir(path: Path, opts: BuildOutOptions) -> bool:
    """删除目录；不存在则静默返回 False。删除失败会抛出异常。"""
    if not path.exists():
        return False
    if opts.dry_run:
        console.info(f"[dry-run] 删除目录 {path}")
        return True
    shutil.rmtree(path, ignore_errors=False)
    return True


def _remove_dir_quiet(path: Path, opts: BuildOutOptions) -> bool:
    """删除目录，忽略一切异常（原脚本用 try/except 兜底的几处）。"""
    if not path.exists():
        return False
    if opts.dry_run:
        console.info(f"[dry-run] 删除目录 {path}")
        return True
    shutil.rmtree(path, ignore_errors=True)
    return True


def _remove_file(path: Path, opts: BuildOutOptions) -> bool:
    """删除单个文件；不存在则静默返回 False（原脚本裸 os.remove 会抛异常）。"""
    if not path.is_file():
        return False
    if opts.dry_run:
        console.info(f"[dry-run] 删除文件 {path}")
        return True
    path.unlink()
    return True


# ---------------------------------------------------------------------------
# Step 1: 复制工程到输出目录
# ---------------------------------------------------------------------------


def copy_project(paths: ProjectPaths, opts: BuildOutOptions) -> bool:
    """把工程目录整体复制成 ``<工程名>_out``。

    与原脚本一致：目标已存在时先递归删除再复制。
    """
    console.section("Step 1/9  复制工程到输出目录")
    src, dst = paths.root, paths.out
    if not src.is_dir():
        console.error(f"源目录不存在或不是目录：{src}")
        return False

    if dst.exists() and opts.rebuild:
        if opts.dry_run:
            console.info(f"[dry-run] 删除已存在的输出目录 {dst}")
        else:
            console.info(f"目标目录已存在，先删除：{dst}")
            shutil.rmtree(dst)

    if opts.dry_run:
        console.info(f"[dry-run] 复制 {src} -> {dst}")
        return True

    console.info(f"复制 {src} -> {dst} ...")
    shutil.copytree(src, dst, symlinks=True)
    console.ok(f"复制完成：{dst}")
    return True


# ---------------------------------------------------------------------------
# Step 2: 清理发布版不该带的文件/目录
# ---------------------------------------------------------------------------


def clean_release_artifacts(paths: ProjectPaths, opts: BuildOutOptions) -> None:
    """删除版本库元数据、构建缓存、临时配置、文档等发布版不需要的内容。"""
    console.section("Step 2/9  清理发布版冗余内容")

    # 必须删（原脚本中文件不存在会抛异常 → 这里统一走安全删除）
    for target in (paths.out_git, paths.out_src_tool, paths.out_make_config):
        if _remove_dir(target, opts):
            console.ok(f"已删除目录：{target}")

    # 可选删（原脚本 try/except 兜底的几处）
    for target in (paths.out_bin_logs, paths.out_build, paths.out_ota_mcu_bl_hex):
        if _remove_dir_quiet(target, opts):
            console.ok(f"已删除目录：{target}")

    for target in (paths.out_doc_wps, paths.out_config_txt):
        if _remove_file(target, opts):
            console.ok(f"已删除文件：{target}")


# ---------------------------------------------------------------------------
# Step 3: 合并架构库目录（ubuntu20.04 的产物提升为通用 lib）
# ---------------------------------------------------------------------------


def merge_arch_libs(paths: ProjectPaths, opts: BuildOutOptions) -> None:
    """把 ``lib/ubuntu20.04`` 的内容复制到 ``lib/`` 根，供发布版直接使用。"""
    console.section("Step 3/9  合并架构库目录")
    src = paths.out_lib_ubuntu2004
    if not src.is_dir():
        console.warn(f"未找到 {src}，跳过架构库合并")
        return
    if opts.dry_run:
        console.info(f"[dry-run] 复制 {src} -> {paths.out_lib}")
        return
    shutil.copytree(src, paths.out_lib, dirs_exist_ok=True)
    console.ok(f"已合并：{src} -> {paths.out_lib}")


# ---------------------------------------------------------------------------
# Step 4: 删除 bin 目录下的顶层可执行文件
# ---------------------------------------------------------------------------


def clean_bin_top_level(paths: ProjectPaths, opts: BuildOutOptions) -> None:
    """仅删除 ``bin/`` 下的顶层文件（保留子目录，如 Tool/）。"""
    console.section("Step 4/9  清理 bin 顶层可执行文件")
    bin_dir = paths.out_bin
    if not bin_dir.is_dir():
        console.warn(f"目录不存在或不是目录：{bin_dir}")
        return

    console.info(f"处理目录：{bin_dir}（仅删除顶层文件，不递归子目录）")
    deleted = 0
    for entry in sorted(bin_dir.iterdir()):
        if not entry.is_file():
            if opts.verbose:
                console.info(f"跳过子目录：{entry.name}")
            continue
        if opts.dry_run:
            console.info(f"[dry-run] 删除文件 {entry.name}")
            deleted += 1
            continue
        try:
            entry.unlink()
            console.ok(f"已删除文件：{entry.name}")
            deleted += 1
        except PermissionError:
            console.warn(f"权限不足，无法删除：{entry.name}")
        except OSError as exc:
            console.warn(f"删除失败：{entry.name} - {exc}")

    console.ok(f"共删除 {deleted} 个顶层文件")


# ---------------------------------------------------------------------------
# Step 5: 按 LIB_NAME 删除对应源码目录（发布版不再提供源码）
# ---------------------------------------------------------------------------

_LIB_NAME_PATTERN = re.compile(
    r"\s*set\s*\(\s*LIB_NAME\s+([a-zA-Z0-9_-]+)\s*\)\s*",
    re.IGNORECASE,
)


def extract_lib_name(cmake_file: Path, found: dict[str, str], verbose: bool = True) -> None:
    """从单个 CMakeLists.txt 里提取 ``set(LIB_NAME xxx)``，记录到 found。"""
    try:
        content = cmake_file.read_text(encoding="utf-8", errors="ignore")
    except OSError as exc:
        console.warn(f"读取 {cmake_file} 出错：{exc}")
        return
    cmake_dir = str(cmake_file.parent.resolve())
    for lib_name in _LIB_NAME_PATTERN.findall(content):
        if lib_name in found:
            console.warn(
                f"LIB_NAME {lib_name} 已存在（已存目录：{found[lib_name]}），跳过：{cmake_file}"
            )
            continue
        found[lib_name] = cmake_dir
        if verbose:
            console.info(f"找到 LIB_NAME：{lib_name}（{cmake_file}）")


def remove_library_sources(paths: ProjectPaths, opts: BuildOutOptions) -> list[str]:
    """扫描 ``src/`` 下所有 CMakeLists.txt，按 LIB_NAME 反查并删除对应源码目录。

    与原脚本一致：先收集全部 LIB_NAME（重复的只取第一个），再逐个 rmtree，
    删除失败静默忽略（目录可能已被上层删除）。
    返回被处理的源码目录列表。
    """
    console.section("Step 5/9  按 LIB_NAME 删除插件源码目录")
    src_dir = paths.out_src
    if not src_dir.is_dir():
        console.warn(f"目录不存在：{src_dir}")
        return []

    found: dict[str, str] = {}
    for cmake_file in sorted(src_dir.rglob("CMakeLists.txt")):
        extract_lib_name(cmake_file, found, verbose=opts.verbose)

    console.info(f"共提取到 {len(found)} 个唯一 LIB_NAME：")
    removed: list[str] = []
    for idx, (lib_name, cmake_dir) in enumerate(sorted(found.items()), 1):
        console.detail(f"{idx:2d}. LIB_NAME：{lib_name:<20} 目录：{cmake_dir}")
        if opts.dry_run:
            console.info(f"[dry-run] 删除目录 {cmake_dir}")
            removed.append(cmake_dir)
            continue
        try:
            shutil.rmtree(cmake_dir)
            console.ok(f"已删除源码目录：{cmake_dir}")
            removed.append(cmake_dir)
        except OSError as exc:
            # 原脚本此处是 try/except: pass（目录可能已被上次循环连带删除）
            if opts.verbose:
                console.detail(f"跳过 {cmake_dir}：{exc}")
    return removed


# ---------------------------------------------------------------------------
# Step 6: 注释掉 .config 中的 DEPENDS 行（发布版不再需要模块依赖树）
# ---------------------------------------------------------------------------

_DEPENDS_PREFIXES = ("DEPENDS=", "DEPENDS_=")


def comment_depends_in_config(config_file: Path, opts: BuildOutOptions) -> int:
    """把 .config 中 DEPENDS= / DEPENDS_= 行注释掉，返回替换行数。"""
    try:
        lines = config_file.read_text(encoding="utf-8").splitlines(keepends=True)
    except OSError as exc:
        console.warn(f"读取 {config_file} 出错：{exc}")
        return 0

    changed = 0
    new_lines: list[str] = []
    for line in lines:
        stripped = line.lstrip()
        if stripped.startswith(_DEPENDS_PREFIXES):
            indent = line[: len(line) - len(stripped)]
            new_line = f"{indent}# {stripped}"
            if not new_line.endswith("\n"):
                new_line += "\n"
            new_lines.append(new_line)
            changed += 1
            if opts.verbose:
                console.detail(f"{config_file}: {line.strip()} -> {new_line.strip()}")
        else:
            new_lines.append(line)

    if changed == 0:
        if opts.verbose:
            console.info(f"{config_file} 无 DEPENDS 行")
        return 0

    if not opts.dry_run:
        config_file.write_text("".join(new_lines), encoding="utf-8")
    console.ok(f"{config_file} 已注释 {changed} 行 DEPENDS")
    return changed


def comment_config_depends(paths: ProjectPaths, opts: BuildOutOptions) -> int:
    """递归处理 ``src/`` 下所有 .config 文件。"""
    console.section("Step 6/9  注释 .config 中的 DEPENDS 行")
    src_dir = paths.out_src
    if not src_dir.is_dir():
        console.warn(f"目录不存在：{src_dir}")
        return 0

    config_files = sorted(src_dir.rglob(".config"))
    if not config_files:
        console.info(f"未在 {src_dir} 找到 .config 文件")
        return 0

    console.info(f"共找到 {len(config_files)} 个 .config 文件")
    total = 0
    for config_file in config_files:
        total += comment_depends_in_config(config_file, opts)
    console.ok(f"全部处理完成，共注释 {total} 行")
    return total


# ---------------------------------------------------------------------------
# Step 7: 按「输出库目录里的 .so」回填根 CMakeLists.txt 的 import_shared_library
# ---------------------------------------------------------------------------

_LIB_START_MARK = "# script auto start -> lib_add"
_LIB_END_MARK = "# script auto end -> lib_add"


def extract_so_lib_names(lib_dir: Path, opts: BuildOutOptions) -> list[str]:
    """递归扫描 ``lib_dir`` 下所有 ``*.so*``，提取「去掉 lib 前缀与 .so 后缀」的库名。

    保持原脚本的发现顺序（rglob 遍历顺序）并去重。
    """
    if not lib_dir.is_dir():
        console.warn(f"库目录不存在或不是目录：{lib_dir}")
        return []

    lib_names: list[str] = []
    for so_file in sorted(lib_dir.rglob("*.so*")):
        if not so_file.is_file():
            continue
        name = so_file.name
        if name.startswith("lib"):
            name = name[3:]
        if ".so" in name:
            name = name.split(".so")[0]
        if name and name not in lib_names:
            lib_names.append(name)
            if opts.verbose:
                console.detail(f"找到 {so_file.name}（{so_file}）-> {name}")
    return lib_names


def patch_root_cmakelists(paths: ProjectPaths, opts: BuildOutOptions) -> bool:
    """把 ``lib/ubuntu20.04/x86_64`` 下所有 .so 的库名写入根 CMakeLists 标记块之间。

    标记行原样保留，只替换两者之间的内容（与原脚本行为一致）。
    """
    console.section("Step 7/9  回填根 CMakeLists.txt 的 import_shared_library")
    root_cmake = paths.out_cmakelists
    if not root_cmake.is_file():
        console.warn(f"未找到根 CMakeLists.txt：{root_cmake}")
        return False

    lib_names = extract_so_lib_names(paths.out_lib_ubuntu2004_x86, opts)
    console.info(f"共提取到 {len(lib_names)} 个唯一库名称")
    if not lib_names:
        console.warn("库目录内未发现 .so 文件，跳过回填")
        return False

    try:
        lines = root_cmake.read_text(encoding="utf-8").splitlines(keepends=True)
    except OSError as exc:
        console.warn(f"读取 {root_cmake} 出错：{exc}")
        return False

    start_idx = end_idx = None
    for idx, line in enumerate(lines):
        stripped = line.rstrip("\r\n")
        if stripped == _LIB_START_MARK:
            start_idx = idx
        elif stripped == _LIB_END_MARK:
            end_idx = idx

    if start_idx is None or end_idx is None:
        console.warn(
            f"根 CMakeLists.txt 缺少完整标记（{_LIB_START_MARK} / {_LIB_END_MARK}），跳过回填"
        )
        return False
    if start_idx >= end_idx:
        console.warn(
            f"标记顺序错误：{_LIB_START_MARK} 必须在 {_LIB_END_MARK} 之前，跳过回填"
        )
        return False

    insert_lines = [f"    import_shared_library({name})\n" for name in lib_names]
    new_lines = lines[: start_idx + 1] + insert_lines + lines[end_idx:]

    if opts.dry_run:
        console.info(f"[dry-run] 将写入 {len(insert_lines)} 条 import_shared_library")
        return True

    try:
        root_cmake.write_text("".join(new_lines), encoding="utf-8")
    except OSError as exc:
        console.warn(f"写入 {root_cmake} 出错：{exc}")
        return False

    console.ok(f"已回填 {len(insert_lines)} 条 import_shared_library")
    for line in insert_lines:
        console.detail(line.strip())
    return True


# ---------------------------------------------------------------------------

# ---------------------------------------------------------------------------
# Step 8: 按 out 目录裁剪非发布目录（对齐原脚本 process_directory_level 语义）
# ---------------------------------------------------------------------------


def _process_directory_level(current_dir: Path, opts: BuildOutOptions) -> int:
    """递归裁剪单层目录，返回删除的目录数量。

    规则（与原脚本一致）：
    1. 当前层的子目录里若存在名为 ``out`` 的目录，则删除本层其它子目录；
    2. 若 ``out`` 目录内的条目数 <= 2，则把整个 ``current_dir`` 删除并返回；
    3. 递归处理所有子目录（含 out 目录本身）。
    """
    removed = 0
    try:
        subdirs = [e for e in current_dir.iterdir() if e.is_dir()]
    except PermissionError:
        console.warn(f"权限不足，无法访问目录：{current_dir}")
        return 0
    except OSError as exc:
        console.warn(f"处理目录 {current_dir} 时出错：{exc}")
        return 0

    if not subdirs:
        return 0

    has_out_dir = any(sub.name == "out" for sub in subdirs)
    if has_out_dir:
        for sub in subdirs:
            if sub.name != "out":
                if opts.dry_run:
                    console.info(f"[dry-run] 删除目录：{sub}")
                    removed += 1
                    continue
                try:
                    shutil.rmtree(sub)
                    console.detail(f"已删除目录：{sub}")
                    removed += 1
                except OSError as exc:
                    console.warn(f"删除目录 {sub} 失败：{exc}")
            else:
                try:
                    out_items = list(sub.iterdir())
                except OSError:
                    continue
                if len(out_items) <= 2:
                    if opts.dry_run:
                        console.info(f"[dry-run] out 目录过空，删除当前目录：{current_dir}")
                        removed += 1
                        return removed
                    try:
                        shutil.rmtree(current_dir)
                        console.detail(f"out 目录过空，已删除目录：{current_dir}")
                        removed += 1
                        return removed
                    except OSError:
                        pass

    for sub in subdirs:
        if sub.name == "out" or not has_out_dir:
            removed += _process_directory_level(sub, opts)
    return removed


def prune_to_out_tree(paths: ProjectPaths, opts: BuildOutOptions) -> int:
    """对 ``src/`` 与 ``config/`` 两个目录树做「只保留 out 分支」的裁剪。"""
    console.section("Step 8/9  按 out 目录裁剪非发布目录")
    total = 0
    for target in (paths.out_src, paths.out_config):
        if not target.is_dir():
            console.warn(f"目录不存在：{target}")
            continue
        console.info(f"开始裁剪：{target}")
        total += _process_directory_level(target, opts)
    console.ok(f"共裁剪 {total} 个非发布目录")
    return total


# ---------------------------------------------------------------------------
# Step 9: 裁剪头文件中被 IN_USE 标记包住的代码区间
# ---------------------------------------------------------------------------

_IN_USE_START = "// script auto start -> IN_USE"
_IN_USE_END = "// script auto end -> IN_USE"


def strip_in_use_blocks_in_header(header_file: Path, opts: BuildOutOptions) -> int:
    """删除头文件中 IN_USE 标记之间的内容（保留两行标记本身）。"""
    try:
        lines = header_file.read_text(encoding="utf-8", errors="ignore").splitlines(
            keepends=True
        )
    except OSError as exc:
        console.warn(f"读取 {header_file} 出错：{exc}")
        return 0

    new_lines: list[str] = []
    in_range = False
    removed = 0
    matched = False
    for line in lines:
        stripped = line.strip()
        if stripped == _IN_USE_START:
            new_lines.append(line)
            in_range = True
            matched = True
        elif stripped == _IN_USE_END:
            in_range = False
            new_lines.append(line)
            matched = True
        elif in_range:
            removed += 1
        else:
            new_lines.append(line)

    if not matched or removed == 0:
        return 0
    if not opts.dry_run:
        try:
            header_file.write_text("".join(new_lines), encoding="utf-8", errors="ignore")
        except OSError as exc:
            console.warn(f"写入 {header_file} 出错：{exc}")
            return 0
    if opts.verbose:
        console.detail(f"{header_file}：删除 {removed} 行")
    return removed


def strip_in_use_blocks(paths: ProjectPaths, opts: BuildOutOptions) -> int:
    """递归处理 ``inc/`` 下所有 .h/.hpp 头文件。"""
    console.section("Step 9/9  裁剪头文件中的 IN_USE 标记区间")
    inc_dir = paths.out_inc
    if not inc_dir.is_dir():
        console.warn(f"目录不存在：{inc_dir}")
        return 0

    headers = sorted(
        p for p in inc_dir.rglob("*") if p.is_file() and p.suffix in (".h", ".hpp")
    )
    if not headers:
        console.info(f"未在 {inc_dir} 找到头文件")
        return 0

    console.info(f"共找到 {len(headers)} 个头文件")
    total = 0
    for header in headers:
        total += strip_in_use_blocks_in_header(header, opts)
    console.ok(f"全部处理完成，共删除 {total} 行 IN_USE 区间内容")
    return total


# ---------------------------------------------------------------------------
# 可选步骤：删除输出目录内全部 AI_README.md
# ---------------------------------------------------------------------------

_AI_README_PATTERNS = ("AI_README.md", "ai_readme.md", "ai_readme*.md", "AI_README*.md")


def remove_ai_readme(paths: ProjectPaths, opts: BuildOutOptions) -> list[Path]:
    """在输出目录内递归删除所有 AI 说明文档（AI_README.md / ai_readme_*.md）。

    受 ``opts.keep_ai_readme``（即命令行 ``--keep-ai-readme``）控制：
    为 True 时完全不删除。
    """
    console.section("清理 AI_README 文档")
    if opts.keep_ai_readme or not opts.delete_ai_readme:
        console.info("已跳过 AI_README 清理（保留全部 AI 说明文档）")
        return []

    root = paths.out_root
    if not root.is_dir():
        console.warn(f"输出目录不存在：{root}")
        return []

    targets: list[Path] = []
    seen: set[Path] = set()
    for pattern in _AI_README_PATTERNS:
        for match in root.rglob(pattern):
            if match.is_file() and match not in seen:
                seen.add(match)
                targets.append(match)

    if not targets:
        console.info("未发现 AI_README 文档")
        return []

    console.info(f"发现 {len(targets)} 个 AI_README 文档：")
    removed: list[Path] = []
    for target in sorted(targets):
        console.detail(f"  {target.relative_to(root)}")
        if opts.dry_run:
            removed.append(target)
            continue
        try:
            target.unlink()
            removed.append(target)
        except OSError as exc:
            console.warn(f"删除失败：{target} - {exc}")

    console.ok(f"共删除 {len(removed)} 个 AI_README 文档")
    return removed
