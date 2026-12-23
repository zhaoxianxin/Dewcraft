"""Package a previously built .app without credentials or signing profiles."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
sdk=sys.argv[1]
assert sdk in ("iphoneos","iphonesimulator")
device=sdk=="iphoneos"
app=root/"build"/sdk/("Release-"+sdk)/"Dewcraft.app"
assert (app/"Dewcraft").is_file()
if not device:
    # SpringBoard validates the launch storyboard against the bundle signature.
    subprocess.run(["codesign", "--force", "--sign", "-", "--timestamp=none", str(app)], check=True)
    subprocess.run(["codesign", "--verify", "--strict", str(app)], check=True)
name="Dewcraft-iPhone-unsigned.ipa" if device else "Dewcraft-Simulator-arm64.zip"
(root/"dist").mkdir(exist_ok=True)
with ZipFile(root/"dist"/name,"w",ZIP_DEFLATED) as archive:
    for p in sorted(app.rglob("*")):
        if p.is_file() and "embedded.mobileprovision" not in p.parts and (not device or "_CodeSignature" not in p.parts):
            archive.write(p,("Payload/" if device else "")+str(p.relative_to(app.parent)))

