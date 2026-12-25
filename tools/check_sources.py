"""Check staged source files and submodule revisions before publishing a HelenHook workspace."""
import argparse
import os
from pathlib import Path
import re
import subprocess


# Only source formats and development metadata belong in these repositories.
SUFFIXES = set(".cpp .h .c .cs .csproj .sln .slnx .vcxproj .props .targets .ts .js .cjs .mk .def .md .txt .py .ps1 .sql .json .jsonc .inc .as .lzo".split())
SPECIAL = {".gitattributes", ".gitmodules", ".gitignore", "Makefile", "COPYING"}
FORBIDDEN = {"bin", "obj", "output", "artifacts", "generated", "extracted", "__pycache__", "node_modules"}
SENSITIVE = re.compile(rb"(?i)(?:-----BEGIN [A-Z ]*PRIVATE KEY-----|gh[pousr]_[a-z0-9]{30,}|github_pat_[a-z0-9_]{40,}|AKIA[A-Z0-9]{16}|https?://[^/\s:@]+:[^/\s@]+@|data:image/[^;]+;base64,|[a-z0-9+/]{800})")
LEGACY_EDITOR = {"b7f920cae23b1e101bdeca1123d190d0c794a4d9","3cb174efa63a7d946173b631a4469161ffed8242"}
MODULES = {"games/HelenBatman" + name for name in ("AA", "City", "Origins", "Knight")}


def git(folder: Path, *args: str) -> bytes:
    """Read Git's staged objects without trusting unstaged working files."""
    return subprocess.check_output(["git", "-C", os.fspath(folder), *args])


def check(folder: Path, recursive: bool) -> None:
    """Reject generated assets, links and unexpected nested repositories, including in staged changes."""
    blobs = {}
    children = {}
    for line in git(folder, "ls-files", "--stage", "-z").split(b"\0"):
        if not line:
            continue
        metadata, path = line.decode("utf8").split("\t", 1)
        mode, oid, stage = metadata.split()
        if stage != "0":
            raise ValueError("Unresolved index entry " + path)
        if mode == "160000" and path in MODULES:
            children[path] = oid
            continue
        p = Path(path)
        if mode not in {"100644", "100755"} or FORBIDDEN.intersection(p.parts):
            raise ValueError("Unexpected index entry " + path)
        if p.suffix.lower() not in SUFFIXES and p.name not in SPECIAL:
            raise ValueError("Disallowed file " + path)
        blobs[oid] = path
    if not blobs:
        raise ValueError("Empty source index")
    with subprocess.Popen(["git","-C",str(folder),"cat-file","--batch"],stdin=subprocess.PIPE,stdout=subprocess.PIPE) as proc:
        try:
            for oid,path in blobs.items():
                proc.stdin.write((oid+"\n").encode())
                proc.stdin.flush()
                result = proc.stdout.readline().split()
                if len(result)!=3 or result[1]!=b"blob" or int(result[2])>2_000_000:
                    raise ValueError("Invalid or oversized blob " + path)
                data = proc.stdout.read(int(result[2]))
                if proc.stdout.read(1)!=b"\n" or SENSITIVE.search(data):
                    raise ValueError("Inspect staged content in " + path)
                if b"\0" in data:
                    # These two legacy editor files were already damaged in the upstream tree.
                    if oid not in LEGACY_EDITOR:
                        raise ValueError("Binary source " + path)
        finally:
            proc.stdin.close()
    if proc.returncode:
        raise ValueError("Cannot read all blobs")
    print(folder.name, len(blobs), "unique source blobs,", len(children), "submodules")
    if recursive:
        if set(children)!=MODULES:
            raise ValueError("Missing Arkham submodules")
        for child,oid in children.items():
            if git(folder/child,"rev-parse","HEAD").decode().strip()!=oid:
                raise ValueError("Submodule commit mismatch " + child)
            check(folder/child, False)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repository",type=Path)
    parser.add_argument("--recursive",action="store_true")
    args=parser.parse_args()
    check(args.repository,args.recursive)
