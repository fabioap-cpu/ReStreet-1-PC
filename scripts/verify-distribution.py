import argparse, hashlib, json, re, subprocess, zipfile
from pathlib import Path, PurePosixPath
p=argparse.ArgumentParser(description='Audit the exact tracked source files or a runtime release.')
p.add_argument('path',type=Path)
p.add_argument('--kind',choices=['source','release'],required=True)
a=p.parse_args()
forbidden_parts={'generated','hdd','logs','crashdumps','analysis','checkpoints','_deps','work'}
forbidden_ext={'.xbe','.iso','.viv','.big','.bh','.mad','.ast','.xbx','.xpr','.xwb','.xsb','.dmp','.obj','.o','.pdb','.map'}
errors=[]
if a.path.is_file():
    with zipfile.ZipFile(a.path) as z:
        entries=[(n,z.read(n)) for n in z.namelist() if not n.endswith('/')]
elif a.kind=='source':
    listed=subprocess.run(['git','-C',str(a.path),'ls-files','-z'],capture_output=True,check=True)
    names=[n for n in listed.stdout.decode('utf-8').split(chr(0)) if n]
    entries=[(n,(a.path/n).read_bytes()) for n in names]
else:
    entries=[(f.relative_to(a.path).as_posix(),f.read_bytes()) for f in a.path.rglob('*') if f.is_file()]
if not entries:raise SystemExit('No files were audited; refusing an empty audit.')
for name,data in entries:
    path=PurePosixPath(name.replace(chr(92),'/'))
    parts=[x.lower() for x in path.parts]
    suffix=path.suffix.lower()
    if path.is_absolute() or '..' in path.parts:errors.append(name+': unsafe path')
    if any(x in forbidden_parts for x in parts):errors.append(name+': forbidden directory')
    if suffix in forbidden_ext:errors.append(name+': game or development artifact')
    if path.name.lower()=='fifastreet.dll':errors.append(name+': compiled game code')
    if 'assets' in parts and not(a.kind=='release' and name=='assets/LEIA-ME.txt'):errors.append(name+': assets are not allowed')
    if a.kind=='source' and suffix in {'.exe','.dll','.lib','.zip'}:errors.append(name+': binary not allowed in source')
    if a.kind=='source' and any(x in parts for x in ('third_party','.cache','dist','out','build')):errors.append(name+': downloaded or generated content')
    if a.kind=='release' and suffix=='.cpp':errors.append(name+': unexpected generated/source C++')
    if suffix in {'.py','.ps1','.bat','.md','.txt','.toml','.cmake','.cpp','.h'}:
        normalized=data.decode('utf-8',errors='ignore').replace(chr(92),'/')
        if re.search(r'(?i)[a-z]:/Users/[^/\r\n]+',normalized):errors.append(name+': private user directory')
if a.kind=='release':
    names={n for n,_ in entries}
    for needed in ['FIFAStreet.exe','FIFAStreetConfig.exe','compiler/clang.exe','compiler/lld-link.exe','compiler/xbe_recomp.exe','compiler/FIFAStreet.lib','compiler/config/game.toml','settings.toml','LICENSE.txt','NOTICE.md']:
        if needed not in names:errors.append(needed+': required file missing')
    for name,data in entries:
        if name=='settings.toml':
            text=data.decode('utf-8-sig')
            if 'fps_cap = 60' not in text or 'frame_interpolation = false' not in text:errors.append(name+': original 60 FPS settings missing')
print(json.dumps(dict(kind=a.kind,files=len(entries),bytes=sum(len(b) for _,b in entries),errors=errors),indent=2))
if errors:raise SystemExit(1)