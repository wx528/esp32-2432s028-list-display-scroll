# 调试脚本：记录 SCons 调用编译器时的参数
import os
import subprocess

Import("env")

_project_dir = env.subst("$PROJECT_DIR")

def _logged_spawn(sh, escape, cmd, args, env):
    with open(os.path.join(_project_dir, "spawn_debug.log"), "a", encoding="utf-8") as f:
        f.write(f"SH: {repr(sh)}\n")
        f.write(f"CMD: {repr(cmd)}\n")
        f.write(f"ARGS: {repr(args)}\n")
        f.write("-" * 60 + "\n")
    return env['_ORIGINAL_SPAWN'](sh, escape, cmd, args, env)

env['_ORIGINAL_SPAWN'] = env['SPAWN']
env['SPAWN'] = _logged_spawn
