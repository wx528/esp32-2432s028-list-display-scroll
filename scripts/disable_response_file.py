# 绕过 PlatformIO/SCons 在 Windows 上因 response file + VariantDir 工作目录
# 导致相对路径解析失败的 bug：在 variant dir 里建立 junction，
# 让项目根目录下的相对路径从 variant dir 也能正确解析。
import os
from pathlib import Path

Import("env")

project_dir = Path(env.subst("$PROJECT_DIR"))
build_dir = Path(env.subst("$BUILD_DIR"))

# 在 build_dir 下建立指向项目根目录下 .pio 和 src 的 junction
links = [
    (".pio", project_dir / ".pio"),
    ("src", project_dir / "src"),
]

for name, target in links:
    link_path = build_dir / name
    if link_path.exists() or link_path.is_symlink():
        if link_path.is_dir() and not link_path.is_symlink() and not any(link_path.iterdir()):
            link_path.rmdir()
        else:
            continue
    if os.name == "nt":
        import subprocess
        subprocess.run(["cmd", "/c", "mklink", "/J", str(link_path), str(target)], check=True)
