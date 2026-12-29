#!/usr/bin/env python3
"""Install the Creatures 1 Community Update Pack into a Creatures 1 installation directory.
Resolves destination subdirectories and filenames case-insensitively on Linux/POSIX filesystems.
"""
import argparse
import glob
import os
import shutil
import sys


def resolve_ci_path(base_dir: str, rel_path: str) -> str:
    """Resolve rel_path under base_dir matching existing entries case-insensitively."""
    cur = base_dir
    parts = [p for p in rel_path.replace("\\", "/").split("/") if p and p != "."]
    for part in parts:
        if os.path.isdir(cur):
            match = None
            pl = part.lower()
            for entry in os.listdir(cur):
                if entry.lower() == pl:
                    match = entry
                    break
            cur = os.path.join(cur, match if match is not None else part)
        else:
            cur = os.path.join(cur, part)
    return cur


def copy_tree_ci(src_root: str, dst_root: str) -> int:
    copied = 0
    for dirpath, _, filenames in sorted(os.walk(src_root)):
        rel_dir = os.path.relpath(dirpath, src_root)
        target_dir = dst_root if rel_dir == "." else resolve_ci_path(dst_root, rel_dir)
        os.makedirs(target_dir, exist_ok=True)
        for fname in sorted(filenames):
            src = os.path.join(dirpath, fname)
            dst = resolve_ci_path(target_dir, fname)
            if fname.lower() == "eden.sfc" and rel_dir == "." and os.path.isfile(dst):
                bak_dir = resolve_ci_path(dst_root, "Backup")
                os.makedirs(bak_dir, exist_ok=True)
                bak = os.path.join(bak_dir, "Eden.sfc.bak")
                if not os.path.exists(bak):
                    shutil.copy2(dst, bak)
            shutil.copy2(src, dst)
            copied += 1
    return copied


def install_executables(exe_dir: str, target: str) -> int:
    exes = sorted(glob.glob(os.path.join(exe_dir, "*.exe")))
    if not exes:
        raise FileNotFoundError(f"No .exe files found in {exe_dir}")
    backup_dir = os.path.join(target, "Backup", "original_exes")
    installed = 0
    for src in exes:
        name = os.path.basename(src)
        dst = resolve_ci_path(target, name)
        if os.path.isfile(dst):
            os.makedirs(backup_dir, exist_ok=True)
            bak = os.path.join(backup_dir, os.path.basename(dst))
            if not os.path.exists(bak):
                shutil.copy2(dst, bak)
        shutil.copy2(src, dst)
        installed += 1
    return installed


def main() -> int:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    addons_dir = os.path.join(repo_root, "addons")

    parser = argparse.ArgumentParser(
        description="Install the Creatures 1 Community Update Pack into a Creatures 1 installation directory."
    )
    parser.add_argument("target_dir", help="Path to your Creatures 1 installation directory")
    parser.add_argument("--exe-dir", help="Directory containing the 11 rebuilt .exe files (e.g. build/bin)")
    parser.add_argument("--all", action="store_true", help="Install all add-on packs (default)")
    parser.add_argument("--no-official", action="store_true", help="Skip official updates (Eden.sfc, allchemicals.str, etc.)")
    parser.add_argument("--no-lk1", action="store_true", help="Skip Life Kit #1 Deluxe")
    parser.add_argument("--no-objpacks", action="store_true", help="Skip Official Object Packs 1 & 2")
    parser.add_argument("--no-xmas", action="store_true", help="Skip Christmas Packs '96 & '97 + Santa Norns")
    parser.add_argument("--no-breeds", action="store_true", help="Skip Purple Mountain Norns & Six Pack Norns")
    args = parser.parse_args()

    target = os.path.abspath(args.target_dir)
    os.makedirs(target, exist_ok=True)

    total = 0
    if args.exe_dir:
        n = install_executables(os.path.abspath(args.exe_dir), target)
        print(f"Installed rebuilt executables ({n} files) -> {target}")
        total += n

    packs = [
        (not args.no_official, "official_updates", "Official Updates"),
        (not args.no_lk1, "life_kit_1", "Life Kit #1 Deluxe"),
        (not args.no_objpacks, "object_packs", "Official Object Packs 1 & 2"),
        (not args.no_xmas, "christmas_packs", "Christmas Packs '96 & '97 + Santa Norns"),
        (not args.no_breeds, "official_breeds", "Official Breeds (PMN + Six Pack)"),
    ]
    for enabled, sub, label in packs:
        if enabled:
            n = copy_tree_ci(os.path.join(addons_dir, sub), target)
            print(f"Installed {label} ({n} files) -> {target}")
            total += n

    print(f"Total files installed: {total}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
