"""Produce a portable, offline Cocos source bundle without build or user data."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
root=Path(__file__).resolve().parents[1]
dest=root/"dist"
dest.mkdir(exist_ok=True)
def include(p):
    parts=p.parts
    if set(parts).intersection({".git",".idea",".DS_Store",".cxx",".gradle","xcuserdata","__pycache__","local.properties"}):return False
    if p.suffix.lower() in {".iml",".keystore",".jks",".mobileprovision",".p12",".p8"}:return False
    if parts[0]=="android" and "build" in parts:return False
    if "external" in parts:
        if set(parts).intersection({"fbx-conv","lua","glfw3","linux-specific","win10-specific","win32-specific"}):return False
        if "prebuilt" in parts:
            rel=parts[parts.index("prebuilt")+1:]
            return rel[:1]==("ios",) or rel[:2]==("android","arm64-v8a")
    return True
folders=["tools","android","ios","Classes","Resources","tests","vendor/cocos2d/cocos",
         "vendor/cocos2d/licenses","vendor/cocos2d/extensions","vendor/cocos2d/cmake","vendor/cocos2d/external"]
with ZipFile(dest/"Dewcraft-Source.zip","w",ZIP_DEFLATED) as archive:
    for s in folders:
        for p in sorted((root/s).rglob("*")):
            if p.is_file() and include(p.relative_to(root)):
                archive.write(p,Path("Dewcraft")/p.relative_to(root))
    for s in ("CMakeLists.txt","README.md",".gitignore",".clang-format","vendor/cocos2d/AUTHORS"):
        if (root/s).exists(): archive.write(root/s,"Dewcraft/"+s)

