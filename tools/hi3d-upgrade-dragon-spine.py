"""Upgrade the known Hi3D kang runtime asset in place, preserving the bind pose and layout."""
import json
import struct
import sys
from pathlib import Path
import numpy as np

path = Path(sys.argv[1])
source = path.read_bytes()
size = struct.unpack_from('<I', source, 12)[0]
doc = json.loads(source[20:20+size])
buf = bytearray(source[28+size:])
nodes, skin = doc['nodes'], doc['skins'][0]
root, neck, head, tail = skin['joints']
assert [nodes[i]['name'] for i in (root, neck, head, tail)] == ['Companion_'+n for n in ['Root','Neck','Head','Tail']]
assert len(skin['joints']) == 4


def read(index, dtype, cols):
    a = doc['accessors'][index]; v = doc['bufferViews'][a['bufferView']]
    assert 'byteStride' not in v and 'sparse' not in a
    return np.frombuffer(buf, dtype=dtype, count=a['count']*cols, offset=v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,cols).copy()


def write(index, data):
    a = doc['accessors'][index]; v = doc['bufferViews'][a['bufferView']]
    pos = v.get('byteOffset',0)+a.get('byteOffset',0)
    raw = data.tobytes()
    buf[pos:pos+len(raw)] = raw
    if 'min' in a: a['min'] = data.min(axis=0).tolist()
    if 'max' in a: a['max'] = data.max(axis=0).tolist()


def qmatrix(q):
    x,y,z,w = q
    return np.array([[1-2*y*y-2*z*z,2*x*y-2*z*w,2*x*z+2*y*w],
                     [2*x*y+2*z*w,1-2*x*x-2*z*z,2*y*z-2*x*w],
                     [2*x*z-2*y*w,2*y*z+2*x*w,1-2*x*x-2*y*y]])


def new(name, pos, parent):
    index = len(nodes)
    nodes.append({'name':'Companion_'+name, 'translation':pos.tolist()})
    nodes[parent].setdefault('children', []).append(index)
    skin['joints'].append(index)
    return index

old_matrices = read(skin['inverseBindMatrices'], '<f4', 16).reshape(-1,4,4).transpose(0,2,1)
rests = np.linalg.inv(old_matrices.astype(np.float64))
root_pos = rests[0][:3,3]
spine1 = np.array([-.016,.23,.006]); spine2 = np.array([-.068,.55,-.007])
a = new('Spine_1', spine1, root)
b = new('Spine_2', spine2-spine1, a)
nodes[root]['children'].remove(neck)
nodes[b]['children'] = [neck]
nodes[neck]['translation'] = (np.array(nodes[neck]['translation'])-spine2).tolist()
for anim in doc['animations']:
    for ch in anim['channels']:
        if ch['target'] == {'node':neck,'path':'translation'}:
            s = anim['samplers'][ch['sampler']]; idx=s['output']; keys=read(idx,'<f4',3)
            if s.get('interpolation')=='CUBICSPLINE': keys[1::3] -= spine2
            else: keys -= spine2
            write(idx,keys)

p1=np.array([2.215,.59,.19]); p2=np.array([2.325,.75,.20]); tail_world=rests[3]
new('Tail_1', tail_world[:3,:3].T@(p1-tail_world[:3,3]),tail)
new('Tail_2', tail_world[:3,:3].T@(p2-p1),len(nodes)-1)
supplement=[]
for rotation,position in ((np.eye(3),root_pos+spine1),(np.eye(3),root_pos+spine2),
                          (tail_world[:3,:3],p1),(tail_world[:3,:3],p2)):
    m=np.eye(4);m[:3,:3]=rotation;m[:3,3]=position
    supplement.append(np.linalg.inv(m))
raw=np.concatenate([old_matrices,np.asarray(supplement)]).transpose(0,2,1).astype('<f4').tobytes()
view=len(doc['bufferViews']); offset=len(buf); buf.extend(raw)
doc['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(raw)})
surface=next(n for n in nodes if n.get('skin')==0)
index=len(doc['accessors']); doc['accessors'].append({'bufferView':view,'componentType':5126,'count':8,'type':'MAT4'});skin['inverseBindMatrices']=index


def ease(x):
    x=np.clip(x,0,1);return x*x*(3-2*x)

for p in doc['meshes'][surface['mesh']]['primitives']:
    attr=p['attributes']; px=read(attr['POSITION'],'<f4',3); y=px[:,1]
    jtype={5121:'u1',5123:'<u2'}[doc['accessors'][attr['JOINTS_0']]['componentType']]
    indices=read(attr['JOINTS_0'],jtype,4); weights=read(attr['WEIGHTS_0'],'<f4',4)
    ws=np.zeros((len(px),8),dtype=np.float32)
    for lane in range(4): np.add.at(ws,(np.arange(len(px)),indices[:,lane]),weights[:,lane])
    spine=ease((y-.11)/.34)*.92; second=ease((y-.36)/.38)
    ws[:,4]=ws[:,0]*spine*(1-second);ws[:,5]=ws[:,0]*spine*second;ws[:,0]*=1-spine
    tail_f=ease((y-.37)/.31)*ease((.58-px[:,2])/.39);tip=ease((y-.61)/.22)
    ws[:,6]=ws[:,3]*tail_f*(1-tip);ws[:,7]=ws[:,3]*tail_f*tip;ws[:,3]*=1-tail_f
    top=np.argsort(-ws,axis=1,kind='stable')[:,:4];new_weights=np.take_along_axis(ws,top,axis=1)
    new_weights/=new_weights.sum(axis=1, keepdims=True)
    assert np.isfinite(new_weights).all() and all((new_weights[top==i]>.04).sum()>50 for i in range(4,8))
    write(attr['JOINTS_0'],top.astype(jtype));write(attr['WEIGHTS_0'],new_weights.astype('<f4'))
doc['buffers'][0]['byteLength']=len(buf)
head=json.dumps(doc,ensure_ascii=False,separators=(',',':')).encode();head+=b' '*((-len(head))%4)
output=path.with_name('.'+path.name+'.tmp')
assert not output.exists()
output.write_bytes(struct.pack('<4sIIII',b'glTF',2,28+len(head)+len(buf),len(head),0x4E4F534A)+head+struct.pack('<II',len(buf),0x004E4942)+buf)
output.replace(path)
print('Dragon: 8 weighted joints; rest neck/head/tail transforms retained; 4 influences per vertex')
