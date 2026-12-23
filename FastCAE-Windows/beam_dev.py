"""本机横梁菜单开发入口。只从源码目录同步到 APPGeomOCC 编译副本。"""
from pathlib import Path
import argparse
import hashlib
import json
import msvcrt
import os
import re
import shutil
import subprocess as sp
import sys
import tempfile
import time
import traceback
import xml.etree.ElementTree as ET

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
NAME = "APPGeomOCC"
SOURCE = ROOT / "FITK_Apps" / NAME
APP = HERE / NAME
BUILD = HERE / "build" / NAME
STATE = HERE / "build/beam-dev"
LOG = STATE / "latest.log"
OUT = APP / "output/bin"
RUN = HERE / "Run" / NAME / "bin"
EXE = "CADOCCApp.exe"
MAIN = Path("GUIFrame/MainWindow.ui")
OBJ = "GUIFrame/CMakeFiles/GUIFrame.dir/MainWindow.cpp.obj"
EXT = set(".ui .cpp .cxx .cc .c .h .hpp .hxx .inl .qrc .ico .png .svg .jpg .bmp .qss .qml .qm .ts .cmake .txt .py .rc .json .xml .gif .ttf .jpeg .css .html".split())


# 沿用 build.cmd 的工具链路径，避免维护两套 Qt / VS 设置。
def toolchain():
    script = (HERE / "build.cmd").read_text("utf-8-sig")
    vc = re.search(r'(?im)^call\s+"([^"]*vcvars64\.bat)"', script)
    qt = re.search(r'(?im)^set\s+"QT=([^"]+)"', script)
    if not vc or not qt:
        raise RuntimeError("无法从 build.cmd 读取 VS 和 Qt 路径。")
    return Path(vc[1]), Path(qt[1]) / "bin/uic.exe"


def report(message):
    print(message, flush=True)
    with LOG.open("a", encoding="utf-8") as f:
        print(message, file=f)


def decoded(data):
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return data.decode("gbk", "replace")


def preflight(deploy_enabled):
    vc, uic = toolchain()
    required = [vc, uic, SOURCE / MAIN, HERE / "components.json", HERE / "Tools/Win64"]
    if deploy_enabled:
        required.extend([HERE / "deploy.py", HERE / "启动/01 几何建模.cmd", HERE / "MSMPI/Extracted/msmpi64.dll"])
    missing = [str(p) for p in required if not p.exists()]
    missing += [name for name in ("git", "cmake") if not shutil.which(name)]
    if missing:
        raise RuntimeError("找不到以下工具或文件，请核对安装目录和 build.cmd。\n" + "\n".join(missing))
    unresolved = sp.check_output(["git", "ls-files", "--unmerged", "-z"], cwd=ROOT)
    if unresolved:
        raise RuntimeError("存在未解决的 Git 合并冲突，请先处理冲突再编译。")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def update(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, prefix=".beam-", delete=False) as f:
        temp = Path(f.name)
        f.write(data)
    try:
        temp.replace(path)
    finally:
        temp.unlink(missing_ok=True)


def adapted(rel, raw):
    # 保留现有 Windows 适配，同时使用原始文件中其他位置的最新编辑。
    if rel == "CMakeLists.txt":
        text = raw.decode("utf-8-sig").replace("\r\n", "\n")
        text = text.replace("set(CMAKE_CXX_STANDARD 11)", "set(CMAKE_CXX_STANDARD 17)")
        # /FI 兼容头：新版 MSVC 移除了 stdext::make_checked_array_iterator，
        # 而 Qt 5.14 的 qvector.h 仍依赖它，需强制包含本地补丁头。
        flags = ('add_compile_options(/bigobj /wd4819 /wd4996\n'
                 '    "/FI${CMAKE_CURRENT_SOURCE_DIR}/../compat/msvc_array_iterator.h")')
        if flags not in text:
            text = text.replace("add_subdirectory(FITK_Kernel)", flags + "\nadd_subdirectory(FITK_Kernel)", 1)
        if "CMAKE_CL_SHOWINCLUDES_PREFIX" not in text:
            text = text.rstrip() + '\n\nset(CMAKE_CL_SHOWINCLUDES_PREFIX "注意: 包含文件: ")\n'
        return text.replace("\n", "\r\n").encode()
    if rel == "GUIFrame/MainWindow.cpp":
        text = raw.decode("utf-8-sig").replace("\r\n", "\n")
        text = text.replace("setSketchMode(false);\n        this->showAIAssistantDock();",
                            "setSketchMode(false);\n        // Open the optional AI dock only on explicit request.", 1)
        return (text.rstrip("\n") + "\n\n").replace("\n", "\r\n").encode()
    if rel == "FITK_Component/FITKGeoCompOCC/FITKOCCComandCommon.h":
        return re.sub(rb"class Wire_Compare : public std::binary_function<const TopoDS_Wire&,\s*const TopoDS_Wire&, bool>",
                      b"class Wire_Compare", raw)
    if rel == "FITK_Component/FITKAIAssistant/FITKAIPy.qrc":
        # Qt 资源使用空占位文件，保留开发者在磁盘上的配置。
        raw = raw.replace(b"<file>FastCAEAssistantPy/.env</file>",
                          b'<file alias="FastCAEAssistantPy/.env">beam-blank.env</file>')
        if b">FastCAEAssistantPy/.env<" in raw:
            raise RuntimeError("请先检查 FITKAIPy.qrc 的本机配置引用。")
    return raw


def sources():
    parts = json.loads((HERE / "components.json").read_text("utf-8-sig"))[NAME]
    prefixes = tuple(p + "/" for p in parts)
    for folder in [SOURCE, *(ROOT / p for p in parts)]:
        if not folder.is_dir() or not folder.resolve().is_relative_to(ROOT):
            raise FileNotFoundError(folder)
    paths = sp.check_output(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard",
                             "--", "FITK_Apps/" + NAME, *parts], cwd=ROOT)
    files = {}
    for name in paths.decode("utf-8").split("\0"):
        if not name:
            continue
        src = ROOT / name
        if src.suffix.lower() not in EXT or not src.is_file():
            continue
        rel = name.removeprefix("FITK_Apps/" + NAME + "/")
        if name != rel and rel.startswith(prefixes):
            continue
        if {".git", "Tools", "output", "generate", "build", ".vscode", ".vs", "__pycache__"} & set(Path(rel).parts):
            continue
        if src.resolve() != src or src.name.startswith(".env"):
            continue
        files[rel] = adapted(rel, src.read_bytes())
    if MAIN.as_posix() not in files or "CMakeLists.txt" not in files:
        raise RuntimeError("找不到横梁菜单源文件或 CMakeLists.txt，已停止同步。")
    files["FITK_Component/FITKAIAssistant/beam-blank.env"] = b""
    return files


def validate_ui(files, old):
    # 先检查 XML 和 Qt 格式。错误时不改变编译副本，也不部署上一次的程序。
    _, uic = toolchain()
    for rel, raw in files.items():
        if not rel.endswith(".ui") or (rel != MAIN.as_posix() and old.get(rel) == digest(raw)):
            continue
        try:
            ET.fromstring(raw)
        except ET.ParseError as exc:
            line, col = exc.position
            raise RuntimeError(f"界面文件 {rel} 第 {line} 行第 {col + 1} 列有 XML 错误。\n{exc}") from None
        result = sp.run([uic], input=raw, stdout=sp.DEVNULL, stderr=sp.PIPE)
        if result.returncode:
            raise RuntimeError(f"Qt 无法读取 {rel}。\n{decoded(result.stderr)}")
        if result.stderr:
            report(f"Qt 提示 {rel}\n{decoded(result.stderr).strip()}")


def ensure_current(snapshot):
    current = sources()
    stale = sorted(p for p in current.keys() | snapshot.keys() if current.get(p) != snapshot.get(p))
    if stale:
        raise RuntimeError("编译开始后源码又有变化，请保存后重新运行。\n" + "\n".join(stale[:8]))


def sync(files):
    if not APP.exists():
        sp.run([sys.executable, "prepare.py", NAME], cwd=HERE, check=True)
    if APP.resolve() != APP or not (APP / "Tools/Win64").is_dir():
        raise RuntimeError("请检查 APPGeomOCC 编译副本和 Tools/Win64 依赖。")
    state = STATE / "synced.json"
    old = json.loads(state.read_text()) if state.exists() else {}
    validate_ui(files, old)
    changed = []
    for rel in sorted(files.keys() | old.keys()):
        dest = APP / rel
        if not dest.resolve().is_relative_to(APP) or dest.resolve() != dest:
            raise RuntimeError(f"同步路径超出编译目录或经过链接，已停止 {dest}")
        current = dest.read_bytes() if dest.is_file() else None
        if current == files.get(rel):
            continue
        if current is not None and rel in old and digest(current) != old[rel]:
            raise RuntimeError(f"编译副本也被手工修改过，已保留两份文件。请先核对 {dest}")
        changed.append(rel)
    saved = STATE / "previous" / str(time.time_ns())
    for rel in changed:
        dest = APP / rel
        if dest.is_file():
            backup = saved / rel
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(dest, backup)
        if rel in files:
            update(dest, files[rel])
        else:
            dest.unlink()
        if rel.endswith(".ui") and dest.with_suffix(".cpp").is_file():
            cpp = dest.with_suffix(".cpp")
            if cpp.resolve() == cpp and cpp.stat().st_nlink == 1:
                cpp.touch()
    update(state, json.dumps({p: digest(data) for p, data in files.items()}).encode())
    report(f"已核对 {len(files)} 个文件，同步 {len(changed)} 个。")
    for rel in changed[:12]:
        report("   " + rel)


def build_command(command, config=False):
    # 隔离控制台代码页，保证 Ninja 可以解析 MSVC 的中文 /showIncludes。
    startup = sp.STARTUPINFO()
    startup.dwFlags |= sp.STARTF_USESHOWWINDOW
    startup.wShowWindow = sp.SW_HIDE
    started = time.monotonic()
    lines = []
    last_progress = started
    with LOG.open("a", encoding="utf-8", buffering=1) as log:
        with sp.Popen('cmd.exe /d /c "chcp 936 >nul && ' + command + '"', cwd=HERE,
                      stdout=sp.PIPE, stderr=sp.STDOUT, creationflags=sp.CREATE_NEW_CONSOLE,
                      startupinfo=startup) as proc:
            for raw in proc.stdout:
                line = decoded(raw).rstrip()
                if not line:
                    continue
                lines.append(line)
                print(line, file=log)
                progress = re.match(r"^\[(\d+/\d+)\]\s+(.*)", line)
                if progress and time.monotonic() - last_progress >= 5:
                    print(f"   进度 {progress[1]}   {progress[2][-85:]}", flush=True)
                    last_progress = time.monotonic()
        config_log = HERE / (NAME + ".config.log")
        if config and config_log.exists():
            extra = decoded(config_log.read_bytes()).splitlines()
            lines.extend(extra)
            print("\n".join(extra), file=log)
    if proc.returncode:
        error = re.compile(r"CMake Error|fatal error|error [A-Z]+\d+|:\s*error|错误|cannot open|not found", re.I)
        start = next((i for i, line in enumerate(lines) if error.search(line)), max(0, len(lines) - 12))
        print("\n".join(lines[start:start + 12]))
        phase = "CMake 配置" if config else "编译"
        raise RuntimeError(f"{phase}失败，退出码 {proc.returncode}。请先修复上方显示的错误。")
    report(f"   完成，用时 {time.monotonic() - started:.1f} 秒。")


def build():
    vc, uic = toolchain()
    report("   配置 CMake")
    build_command("call build.cmd APPGeomOCC config", config=True)
    cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
    ninja = re.search(r"(?m)^CMAKE_MAKE_PROGRAM:FILEPATH=(.+)$", cache)[1]
    cmd = f'call "{vc}" >nul && cmake --build build\\{NAME} --parallel 8'
    report("   生成 Qt 主窗口")
    build_command(cmd + " --target GUIFrame_autogen")
    generated = APP / "generate/GUIFrame/autogen/include/ui_MainWindow.h"
    expected = STATE / generated.name
    sp.run([uic, "-o", expected, APP / MAIN], check=True)
    if not generated.is_file() or expected.read_bytes() != generated.read_bytes():
        update(generated, expected.read_bytes())

    def deps_valid():
        deps = sp.check_output([ninja, "-t", "deps", OBJ], cwd=BUILD)
        return b"ui_MainWindow.h" in deps and b"(VALID)" in deps

    obj = BUILD / OBJ
    if not obj.exists() or not deps_valid() or generated.stat().st_mtime_ns > obj.stat().st_mtime_ns:
        cpp = (APP / MAIN).with_suffix(".cpp")
        if cpp.resolve() != cpp or cpp.stat().st_nlink != 1:
            raise RuntimeError(f"主窗口编译副本路径异常 {cpp}")
        cpp.touch()
    report("   编译并链接程序")
    build_command(cmd)
    dll = OUT / "GUIFrame.dll"
    if not deps_valid() or not (generated.stat().st_mtime_ns <= obj.stat().st_mtime_ns <= dll.stat().st_mtime_ns):
        raise RuntimeError("主窗口头文件、编译结果或 DLL 未更新，已停止部署。")
    if expected.read_bytes() != generated.read_bytes():
        raise RuntimeError("Qt 生成的主窗口与已保存的 UI 不一致。")
    if b"menuBeamDesign" in expected.read_bytes() and b"menuBeamDesign" not in dll.read_bytes():
        raise RuntimeError("GUIFrame.dll 中没有找到横梁设计菜单，已停止部署。")
    report("   已核对主窗口 UI、编译依赖和 GUIFrame.dll。")
    with LOG.open("a", encoding="utf-8") as log:
        print("GUIFrame.dll SHA256", digest(dll.read_bytes()), file=log)


def running(require_window=False):
    ready = " -and $_.MainWindowHandle -ne 0 -and $_.MainWindowTitle -and $_.Responding" if require_window else ""
    query = ("Get-Process -Name CADOCCApp -ErrorAction SilentlyContinue | "
             "Where-Object { $_.Path -eq $env:BEAM_EXE" + ready + " } | ForEach-Object { $_.Id }; exit 0")
    out = sp.check_output(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", query],
                          env=dict(os.environ, BEAM_EXE=str(RUN / EXE)))
    return bool(out.strip())


def deploy(snapshot):
    products = [OUT / EXE, *OUT.glob("*.dll")]
    expected = {p.name: digest(p.read_bytes()) for p in products}

    def differences():
        return [RUN / name for name, value in expected.items()
                if not (RUN / name).is_file() or digest((RUN / name).read_bytes()) != value]

    if running():
        if not differences() and running(require_window=True):
            report("已打开的 FastCAE 与本次编译结果相同，不重复启动。")
            return False
        report("请保存工程并正常关闭原来的 FastCAE 几何建模窗口。关闭后自动继续，按 Ctrl+C 可取消。")
        while running():
            time.sleep(1)
        ensure_current(snapshot)

    # 保留运行目录现有的程序文件，部署失败时恢复。运行配置和工程不参与回滚。
    backup = {p: p.read_bytes() for p in differences() if p.is_file()}
    try:
        proc = sp.run([sys.executable, "-X", "utf8", "deploy.py", NAME], cwd=HERE,
                      stdout=sp.PIPE, stderr=sp.STDOUT)
        if proc.returncode:
            raise RuntimeError("部署失败，请检查文件占用和本机依赖。\n" + decoded(proc.stdout))
        for dest in differences():
            # 兼容 deploy.py 按时间戳跳过的同名 DLL。
            update(dest, (OUT / dest.name).read_bytes())
        bad = differences()
        if bad:
            raise RuntimeError(f"运行目录文件校验失败 {bad[0]}")
    except (Exception, KeyboardInterrupt):
        for dest, raw in backup.items():
            if not dest.is_file() or dest.read_bytes() != raw:
                update(dest, raw)
        raise
    report(f"已核对运行目录中的 {len(products)} 个程序文件。")
    return True


def launch():
    launcher = HERE / "启动/01 几何建模.cmd"
    sp.run(["cmd.exe", "/d", "/c", "call", str(launcher)], cwd=HERE, check=True)
    for _ in range(30):
        time.sleep(1)
        if running(require_window=True):
            report("FastCAE 几何建模已启动，主窗口响应正常。")
            return
    raise RuntimeError("未检测到有响应的 FastCAE 窗口，请检查运行目录及依赖。")


def run(args):
    started = time.monotonic()
    stages = 2 if args.build_only else (3 if args.no_launch else 4)
    report(f"[1/{stages}] 检查环境并同步源码")
    preflight(not args.build_only)
    snapshot = sources()
    sync(snapshot)
    report(f"[2/{stages}] 编译 FastCAE 几何建模")
    build()
    ensure_current(snapshot)
    if not args.build_only:
        report(f"[3/{stages}] 部署并检查运行目录")
        installed = deploy(snapshot)
        if installed and not args.no_launch:
            report("[4/4] 启动 FastCAE 几何建模")
            launch()
    report(f"完成，共用时 {time.monotonic() - started:.1f} 秒。")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--build-only", action="store_true", help="只同步和编译")
    mode.add_argument("--no-launch", action="store_true", help="部署后不打开窗口")
    args = parser.parse_args()
    STATE.mkdir(parents=True, exist_ok=True)
    with (STATE / "build.lock").open("a+b") as lock:
        try:
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError:
            print("已经有一个编译任务，请等待它完成。")
            return 1
        if LOG.exists():
            LOG.replace(STATE / "previous.log")
        print("日志文件", LOG)
        try:
            run(args)
        except KeyboardInterrupt:
            report("已取消，不会启动程序。")
            return 1
        except Exception as exc:
            report(f"操作失败。{exc}\n详细日志见 {LOG}")
            with LOG.open("a", encoding="utf-8") as f:
                traceback.print_exc(file=f)
            return 1
        return 0


if __name__ == "__main__":
    sys.exit(main())
