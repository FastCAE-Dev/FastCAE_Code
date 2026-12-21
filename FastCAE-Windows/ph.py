from pathlib import Path
import subprocess as s,os,sys,re,concurrent.futures as cf
base=Path.cwd()
ps={p.stem:p for p in base.glob('**/*.pro') if 'Tools' not in p.parts and not re.search(r'TEMPLATE\s*=\s*subdirs',p.read_text(encoding="utf-8-sig",errors="replace"))}
def make(p):
 with (p.parent/'config.log').open('wb') as f:
  return s.call(['qmake',p.name,'-spec','win32-msvc','CONFIG+=release','CONFIG+=Release','LIBS+=user32.lib gdi32.lib opengl32.lib','CONFIG-=debug_and_release','QMAKE_CXXFLAGS+=/utf-8 /bigobj /wd4819 /wd4996','QMAKE_CXXFLAGS_RELEASE+=/MP4'],cwd=p.parent,stdout=f,stderr=s.STDOUT)
def build(p):
 with (p.parent/'build.log').open('wb') as f:
  return s.call([r'C:\Qt\Qt5.14.2\Tools\QtCreator\bin\jom.exe','-j','12','-k'],cwd=p.parent,stdout=f,stderr=s.STDOUT)
with cf.ThreadPoolExecutor(5) as pool:
 for name,status in zip(ps,pool.map(make,ps.values())):
  if status:print('config error',name,flush=True)
deps={}
for name,p in ps.items():
 m=(p.parent/'Makefile').read_text(errors='replace')
 libs=re.search(r'^LIBS\s*=.*',m,re.M)
 deps[name]={k for k in ps if k!=name and libs and re.search(r'(?<![\w])'+k+r'\.lib\b',libs.group(),re.I)}
for k,p in ps.items():
 m=p.read_text(encoding="utf-8-sig",errors="replace").split('unix{')[0]
 deps[k]|={x for x in re.findall(r'(?m)^\s*-l(\w+)',m) if x in ps and x!=k}
print(deps,flush=True)
done=set()
failed=set()
with cf.ThreadPoolExecutor(3) as pool:
 while True:
  todo=[k for k in ps if k not in done|failed and not deps[k]-done]
  if not todo:break
  print('building',todo,flush=True)
  for name,status in zip(todo,pool.map(build,[ps[k] for k in todo])):
   if status:failed.add(name)
   else:done.add(name)
  print('completed',len(done),'errors',failed,flush=True)
print('remaining',{k:deps[k]-done for k in ps if k not in done},flush=True)

