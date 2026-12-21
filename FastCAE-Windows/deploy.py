from pathlib import Path
import subprocess as sp,sys,shutil,os
root=Path(__file__).parent.resolve()
tools=root/'Tools/Win64'
qt=Path('C:/Qt/Qt5.14.2/5.14.2/msvc2017_64')
def copy(p,d):
 if not (d/p.name).exists() or (d/p.name).stat().st_mtime!=p.stat().st_mtime:shutil.copy2(p,d/p.name)
for app in sys.argv[1:]:
 src=root/app/'output/bin'
 dst=root/'Run'/app/'bin'
 dst.mkdir(parents=True,exist_ok=True)
 executables=sorted(src.glob('*.exe'))
 if not executables: raise FileNotFoundError(f'No executable in {src}')
 for p in list(src.glob('*.dll'))+executables:copy(p,dst)
 paths=['OCC/bin','VTK942/bin','PythonQt/bin','SARibbon/bin','hdf5/bin','cgns/bin','qwt/bin','dime/bin','gmsh/bin','OpenMesh/bin','OpenVolumeMesh/bin','OpenGL/freeglut/bin/x64','OpenGL/glew/bin/Release/x64','metis/bin']
 if app=='AppFlowPHengLEI':paths.append('VTK/bin')
 for lib in paths:
  for p in (tools/lib).glob('*.dll'):copy(p,dst)
 for name in ['python37.dll','python3.dll']:copy(tools/'Python37'/name,dst)
 for name in ['Lib','DLLs']:
  if not (dst/name).exists():shutil.copytree(tools/'Python37'/name,dst/name,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
 for name in ['Qt5Core','Qt5Widgets','Qt5Gui','Qt5Network','Qt5Xml','Qt5PrintSupport','Qt5OpenGL','Qt5Svg','Qt5Concurrent','Qt5Multimedia','Qt5MultimediaWidgets','Qt5Positioning','Qt5Qml','Qt5Quick','Qt5Sql','Qt5UiTools','Qt5Designer','Qt5Help','Qt5XmlPatterns','Qt5WebSockets','Qt5SerialPort','Qt5Script','Qt5WinExtras','Qt5Test','Qt5QuickWidgets','Qt5QmlModels','Qt5Sensors','Qt5Bluetooth','Qt5Location','Qt5Nfc','Qt5TextToSpeech','Qt5WebChannel','Qt5RemoteObjects','Qt5WebEngineWidgets','Qt5WebEngineCore','Qt5WebEngine']:
  p=qt/'bin'/(name+'.dll')
  if p.exists() and 'WebEngine' not in name:copy(p,dst)
 for p in ['platforms/qwindows.dll','styles/qwindowsvistastyle.dll','imageformats/qsvg.dll','imageformats/qico.dll','imageformats/qjpeg.dll','iconengines/qsvgicon.dll']:
  (dst/Path(p).parent).mkdir(exist_ok=True)
  copy(qt/'plugins'/p,dst/Path(p).parent)
 for p in ['libEGL.dll','libGLESv2.dll','d3dcompiler_47.dll','opengl32sw.dll']:
  if (qt/'bin'/p).exists():copy(qt/'bin'/p,dst)
 (dst/'qt.conf').write_text('[Paths]\nPrefix=.\nPlugins=.\n')
 (dst.parent/'WorkDir').mkdir(exist_ok=True)
 mpi=root/'MSMPI/Extracted'
 for name in ['msmpi','msmpires']:
  src64=mpi/(name+'64.dll')
  target=dst/(name+'.dll')
  if not target.exists() or target.stat().st_size!=src64.stat().st_size:shutil.copy2(src64,target)
 for name in ['MicrosoftMPI_Redistributable_EULA.rtf','MPI_Redistributables_TPN.txt']:copy(mpi/name,dst)
 if app=='APPGeomOCC' and not (dst/'CADOCC.ini').exists():
  (dst/'CADOCC.ini').write_text('[General]\nLoadZHCN=true\n[Language]\nValue=chinese\n')
 if app=='APPRadioss':
  copy(tools/'gmsh/gmsh.exe',dst)
  archive=root.parent/'可执行程序/AppRadioss-v1.6.7z'
  for folder,entry in [('OpenRadioss','exec/engine_win64.exe'),('gmsh','gmsh.exe')]:
   if not (dst/folder/entry).is_file():
    sp.run(['tar.exe','-xf',str(archive),'-C',str(dst),'--strip-components','1','AppRadioss/'+folder],check=True)
    if not (dst/folder/entry).is_file():raise FileNotFoundError(dst/folder/entry)
 print(app,*(p.name for p in executables),flush=True)

