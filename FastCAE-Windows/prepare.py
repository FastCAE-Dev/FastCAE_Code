"""Assemble isolated Windows build trees from the expanded source snapshot."""
from pathlib import Path
import argparse
import json
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
COMPONENTS = json.loads((HERE / "components.json").read_text(encoding="utf-8"))
IGNORED = shutil.ignore_patterns(".git", ".env", "generate", "output", "Tools",
                                 ".vs", ".vscode", "Doc", "test_polydata.vtk",
                                 "__pycache__", "*.user", "*.pyc")


def prepare(name, output=HERE, tools=None):
    tools = tools or HERE / "Tools"
    source = ROOT / "FITK_Apps" / name
    target = output / name
    if target.exists():
        raise FileExistsError(f"Keep existing work intact. Build in place or move {target} first.")
    replacements = set(COMPONENTS[name])

    def ignore(directory, names):
        rel = Path(directory).relative_to(source)
        return set(IGNORED(directory, names)) | {
            n for n in names if (rel / n).as_posix() in replacements
        }

    shutil.copytree(source, target, ignore=ignore)
    for rel in sorted(replacements):
        shutil.copytree(ROOT / rel, target / rel, ignore=IGNORED)
    shutil.copytree(HERE / "overrides" / name, target, dirs_exist_ok=True)
    for qrc in target.rglob("FITKAIPy.qrc"):
        # Never embed a developer's credentials in Qt resources.
        (qrc.parent / "FastCAEAssistantPy" / ".env").touch(exist_ok=False)
    glew = tools / "Win64/OpenGL/glew/bin/Release/x64"
    for qrc in target.rglob("OpenGL.qrc"):
        folder = qrc.parent / "OpenGL/glew"
        folder.mkdir(parents=True, exist_ok=True)
        for filename in ("glew32.dll", "glewinfo.exe", "visualinfo.exe"):
            if (glew / filename).is_file():
                shutil.copy2(glew / filename, folder / filename)
            else:
                print("Missing Qt resource:", glew / filename)
    if name == "APPRadioss":
        dest = target / "output/bin"
        dest.mkdir(parents=True, exist_ok=True)
        for folder in ("FITK_Component", "FITK_Interface"):
            for lib in (source / folder).glob("*/lib/*"):
                if lib.suffix.lower() in {".lib", ".dll"}:
                    shutil.copy2(lib, dest / lib.name)
    subprocess.run(["cmd.exe", "/d", "/c", "mklink", "/J",
                    str(target / "Tools"), str(tools)], check=True)
    print("Prepared", target)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("apps", nargs="+", choices=sorted(COMPONENTS))
    for app in parser.parse_args().apps:
        prepare(app)
