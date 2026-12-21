"""Publish this tagged repository through a signed-in GitHub CLI. Never overwrites an existing release."""
import json, subprocess as sp, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
OWNER="rishadrenegade"
REPO=OWNER+"/racedriver-grid-2008-graphics-overhaul-better-than-reshade"
TAG="v22.0.0"
def capture(*args):
    return sp.check_output(args,cwd=ROOT,text=True).strip()
def run(*args):
    sp.run(args,cwd=ROOT,check=True)
def require(value,msg):
    if not value:sys.exit(msg)
if __name__=="__main__":
    require(sys.argv[1:] in (["--create-public"],["--release"]),"Choose --create-public for a new project or --release for an existing, verified main branch.")
    run(sys.executable,"tests/verify.py")
    require(capture("gh","api","user","--jq",".login")==OWNER,"Wrong GitHub account.")
    require(not capture("git","status","--porcelain"),"Commit changes or move them outside the repo.")
    require(capture("git","branch","--show-current")=="main","Expected the main branch.")
    head=capture("git","rev-parse","HEAD")
    require(capture("git","rev-list","-1",TAG)==head,"Tag must point to HEAD.")
    if sys.argv[1]=="--create-public":
        require(not capture("git","remote"),"This repo already has a remote.")
        run("gh","repo","create",REPO,"--public","--source=.","--remote=origin","--push","--description","GRID 2-inspired Direct3D 9 graphics overhaul for Race Driver GRID (2008). Soft lighting, exposure and material reflections.")
    remote=json.loads(capture("gh","repo","view",REPO,"--json","visibility,nameWithOwner"))
    require(remote["nameWithOwner"]==REPO and remote["visibility"]=="PUBLIC","Unexpected owner or visibility.")
    require(capture("gh","api","repos/"+REPO+"/commits/main","--jq",".sha")==head,"Published main differs from local HEAD.")
    run("gh","release","create",TAG,"--repo",REPO,"--target",head,"--title","Final 22 • Locked Soft","--notes-file","RELEASE.md","packages/GRID_Final_22.zip","packages/GRID_Cleanup_22.zip","packages/SHA256SUMS.txt")
