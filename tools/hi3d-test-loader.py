from pathlib import Path
import subprocess
P=Path(__file__).resolve().parents[1];S=P/'OpenXR_Native_SDK/Samples';T=S/'3rdParty';K=T/'khronos';CTS=K/'openxr/OpenXR-CTS/src';B=CTS/'conformance/framework/pbr'
includes=[P/'OpenXR_Native_SDK/OpenXR',T/'tinygltf',T/'stb',T/'type-lite/include',T/'span-lite/include',T/'mikktspace',K,K/'pch',CTS/'common',CTS/'conformance/framework',B,B/'..',T]
cmd=['clang++','-std=c++17','-O2','-ffunction-sections','-Wl,-dead_strip','-Wno-deprecated-declarations']
cmd += [str(P/'tests/hi3d-test-loader-r8.cpp')]+[str(B/n) for n in ['GltfLoader.cpp','PbrMaterial.cpp','PbrModel.cpp','PbrCommon.cpp']]+[str(B/'../gltf/GltfHelper.cpp'),str(T/'mikktspace/mikktspace.c')]
for p in includes:cmd+=['-I',str(p)]
cmd+=['-o',str(P/'tmp/hi3d-loader-test')]
(P/'tmp').mkdir(exist_ok=True);(P/'records').mkdir(exist_ok=True)
log=P/'records/hi3d-loader-tests.txt'
with log.open('w') as f:
 subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,check=True)
 subprocess.run([str(P/'tmp/hi3d-loader-test'),str(S/'samples/basicdemo/assets/ocean/hi3d-ocean-animated-high.glb')],stdout=f,stderr=subprocess.STDOUT,check=True)
print('Native loader CPU tests passed.')
