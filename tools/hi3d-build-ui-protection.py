from pathlib import Path
import struct,json,numpy as np,mmap,datetime
P=Path(__file__).resolve().parents[1];S=P/'OpenXR_Native_SDK/Samples';A=S/'samples/basicdemo/assets/ocean';T=P/'records';T.mkdir(exist_ok=True)
names=['hi3d-town-high.glb','hi3d-ocean-animated-high.glb','hi3d-tidal-key-runtime.glb','hi3d-court-runtime.glb','hi3d-kang-runtime.glb','hi3d-xu-runtime.glb','hi3d-lou-runtime.glb','hi3d-shi-runtime.glb']
dtype={5120:np.int8,5121:np.uint8,5122:np.int16,5123:np.uint16,5125:np.uint32,5126:np.float32};width={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def trs(n):
 if 'matrix' in n:return np.array(n['matrix']).reshape(4,4).T
 x,y,z,w=n.get('rotation',[0,0,0,1]);m=np.eye(4);m[:3,:3]=[[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]];m[:3,:3]*=n.get('scale',[1,1,1]);m[:3,3]=n.get('translation',[0,0,0]);return m
def fl(x):return format(float(x),'.9g')+('f' if '.' in format(float(x),'.9g') or 'e' in format(float(x),'.9g') else '.0f')
out=['#pragma once','#include "hi3d-UiProtection.h"','namespace UiSafeData {'];reports=[]
for slot,name in enumerate(names):
 with (A/name).open('rb') as f:
  raw=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ);jl=struct.unpack_from('<I',raw,12)[0];g=json.loads(raw[20:20+jl]);offset=20+jl+8
  def acc(ai):
   a=g['accessors'][ai];assert 'sparse' not in a;b=g['bufferViews'][a['bufferView']];dt=np.dtype(dtype[a['componentType']]);c=width[a['type']];v=np.ndarray((a['count'],c),dt,buffer=raw,offset=offset+b.get('byteOffset',0)+a.get('byteOffset',0),strides=(b.get('byteStride',dt.itemsize*c),dt.itemsize))
   if a.get('normalized') and a['componentType']!=5126:v=v.astype(float)/np.iinfo(dt).max
   return v
  parents=[-1]*len(g['nodes']);groups=[];vertices=0;skin_vertices=0;max_weight_error=0
  for i,n in enumerate(g['nodes']):
   for ch in n.get('children',[]):parents[ch]=i
  for node,n in enumerate(g['nodes']):
   if 'mesh' not in n:continue
   for prim in g['meshes'][n['mesh']]['primitives']:
    attrs=prim['attributes'];positions=acc(attrs['POSITION']).astype(float);vertices+=len(positions)
    if 'skin' not in n:
     groups.append((node,positions.min(axis=0),positions.max(axis=0)));continue
    skin_vertices+=len(positions);skin=g['skins'][n['skin']];ibm=acc(skin['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype(float)
    assert 'JOINTS_1' not in attrs, 'Native shader uses JOINTS_0 only'
    ids=[];weights=[]
    for k in range(2):
     if f'JOINTS_{k}' in attrs:ids.append(acc(attrs[f'JOINTS_{k}']).astype(int));weights.append(acc(attrs[f'WEIGHTS_{k}']).astype(float))
    joints=np.concatenate(ids,axis=1);weights=np.concatenate(weights,axis=1);error=np.max(np.abs(weights.sum(axis=1)-1));max_weight_error=max(max_weight_error,float(error));assert error<.005 and np.all(weights>=0),(name,error)
    rigid=weights.sum(axis=1)<=.0001
    if np.any(rigid):groups.append((node,positions[rigid].min(axis=0),positions[rigid].max(axis=0)))
    for joint in np.unique(joints[weights>0]):
     mask=np.any((joints==joint)&(weights>0),axis=1);v=positions[mask];bound=v@ibm[joint,:3,:3].T+ibm[joint,:3,3];groups.append((skin['joints'][joint],bound.min(axis=0),bound.max(axis=0)))
  # Merge all local boxes controlled by the same node. Positive skin weights form
  # a convex combination; their transformed box union conservatively contains it.
  merged={}
  for node,lo,hi in groups:
   if node not in merged:merged[node]=[lo,hi]
   else:merged[node]=[np.minimum(merged[node][0],lo),np.maximum(merged[node][1],hi)]
  out.append(f'inline const UiSafe::Node Nodes{slot}[]={{')
  for i,n in enumerate(g['nodes']):out.append('{'+str(parents[i])+',{{'+','.join(fl(x) for x in trs(n).T.ravel())+'}}},')
  out.append('};');out.append(f'inline const UiSafe::Group Groups{slot}[]={{')
  for node,(lo,hi) in merged.items():out.append('{'+str(node)+',{'+','.join(fl(x) for x in lo)+'},{'+','.join(fl(x) for x in hi)+'}},')
  out.append('};');reports.append({'slot':slot,'source':name,'nodes':len(parents),'groups':len(merged),'verticesCovered':vertices,'skinnedVerticesCovered':skin_vertices,'maxWeightSumError':max_weight_error})
out.append('inline const UiSafe::Data Models[]={')
for slot in range(8):out.append(f'{{Nodes{slot},sizeof(Nodes{slot})/sizeof(*Nodes{slot}),Groups{slot},sizeof(Groups{slot})/sizeof(*Groups{slot})}},')
out+=['};','}'];(S/'samples/basicdemo/cpp/hi3d-UiProtectionData.h').write_text('\n'.join(out)+'\n')
(T/'hi3d-model-protection-metadata.json').write_text(json.dumps({'method':'Rigid mesh local vertex bounds; per-influencing-joint inverse-bind vertex bounds; all positive normalized weights; runtime joint transforms and model pose/scale','models':reports},indent=2))
print(json.dumps(reports,indent=2))
