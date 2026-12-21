"""Validate both published payloads, the source mirror, internal links and evidence."""
from pathlib import Path
from zipfile import ZipFile
import csv, hashlib, re
R=Path(__file__).resolve().parents[1]
def check(ok,why):
    if not ok: raise ValueError(why)
def sha(b):return hashlib.sha256(b).hexdigest()
def sums(s):
    for row in s.splitlines():
        digest,name=row.split("  ",1)
        yield digest,name
history=list(csv.DictReader((R/"docs/PACKAGE_HISTORY.csv").read_text().splitlines()))
check(len(history)==40 and len({row['package'] for row in history})==40,"Release count")
archives=dict((name,d) for d,name in sums((R/"packages/SHA256SUMS.txt").read_text()))
check(len(archives)==2,"Missing release")
for name,digest in archives.items():
    f=R/"packages"/name
    check(sha(f.read_bytes())==digest and any(row["sha256"]==digest and row["package"]==name for row in history),name)
    with ZipFile(f) as z:
        root=z.namelist()[0].split('/')[0]+'/'
        expected=dict((filename,h) for h,filename in sums(z.read(root+"SHA256SUMS.txt").decode()))
        check(set(z.namelist())=={root+n for n in expected}|{root+"SHA256SUMS.txt"},"Unexpected payload")
        for filename,h in expected.items():
            b=z.read(root+filename)
            check(sha(b)==h,filename)
            if "Cleanup" in name:
                if filename.endswith('.cs'):check((R/"src/cleanup"/Path(filename).name).read_bytes()==b,filename)
            elif filename.startswith(('Setup/','Source/')):
                check((R/"src/renderer"/filename).read_bytes()==b,filename)
for doc in R.rglob("*.md"):
    for dest in re.findall(r"\]\(([^)]+)\)",doc.read_text()):
        if dest.startswith(("https://","#")):continue
        check((doc.parent/dest.split("#")[0]).exists(),str(doc)+" -> "+dest)
html=(R/"index.html").read_text()
pics=re.findall(r'"([\w-]+\.(?:webp|png))"',html)
check(len(pics)==14 and all((R/"media"/n).is_file() for n in pics),"Gallery images")
forbidden={".exe",".dll",".pssg",".gssp",".ned",".jpk",".bak",".pdb",".env"}
for path in (R/x for x in ("media","packages","src","docs","tools","mod-site","tests","performance")):
    for f in path.rglob("*"):
        check(not f.is_symlink() and f.suffix.lower() not in forbidden,str(f))
print("Verified 2 payloads, mirrored source, 40 archive records, local Markdown links and 7 image pairs.")
