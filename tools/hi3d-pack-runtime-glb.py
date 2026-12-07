"""Lossless glTF vertex-stream reindexing; no decimation or attribute rounding."""
from pathlib import Path
import argparse,copy,json,struct,time
import numpy as np

DT={5120:np.dtype('i1'),5121:np.dtype('u1'),5122:np.dtype('<i2'),5123:np.dtype('<u2'),5125:np.dtype('<u4'),5126:np.dtype('<f4')}
NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16,'MAT3':9,'MAT2':4}

def pack(source,target):
    start=time.perf_counter()
    raw=Path(source).read_bytes();magic,version,length=struct.unpack_from('<III',raw)
    assert magic==0x46546c67 and version==2 and length==len(raw)
    jsz,jkind=struct.unpack_from('<II',raw,12);assert jkind==0x4e4f534a
    g=json.loads(raw[20:20+jsz]);bsz,bkind=struct.unpack_from('<II',raw,20+jsz);assert bkind==0x004e4942
    data=memoryview(raw)[28+jsz:28+jsz+bsz]
    assert len(g['buffers'])==1 and not g.get('extensionsRequired')
    out=copy.deepcopy(g);newbin=bytearray();newviews=[]
    def append(blob,target=None):
        newbin.extend(b'\0'*(-len(newbin)%4));off=len(newbin);newbin.extend(blob)
        v={'buffer':0,'byteOffset':off,'byteLength':len(blob)}
        if target:v['target']=target
        newviews.append(v);return len(newviews)-1
    def array(ai):
        a=g['accessors'][ai];assert not a.get('sparse')
        v=g['bufferViews'][a['bufferView']];dt=DT[a['componentType']];n=NC[a['type']]
        return np.ndarray((a['count'],n),dt,buffer=data,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',dt.itemsize*n),dt.itemsize))
    def add_accessor(oldid,values,index=False):
        a=copy.deepcopy(g['accessors'][oldid]);a['bufferView']=append(values.tobytes(),34963 if index else 34962)
        a['byteOffset']=0;a['count']=len(values)
        if index:
            a['componentType']=5125;a['min']=[int(values.min())];a['max']=[int(values.max())]
        out['accessors'].append(a);return len(out['accessors'])-1
    items=[]
    for mi,mesh in enumerate(g['meshes']):
        for pi,p in enumerate(mesh['primitives']):
            assert p.get('mode',4)==4 and not p.get('targets')
            attrs={k:np.ascontiguousarray(array(ai)) for k,ai in p['attributes'].items()}
            n=len(attrs['POSITION']);assert all(len(a)==n for a in attrs.values())
            # Exact bytes of ALL attributes: preserve hard edges, UV seams,
            # joint weights, colors and signed floats, not position-only welds.
            record=np.concatenate([a.view('u1').reshape(n,-1) for a in attrs.values()],axis=1)
            key=record.view(np.dtype((np.void,record.shape[1]))).reshape(-1)
            _,first,inverse=np.unique(key,return_index=True,return_inverse=True)
            order=np.argsort(first);first=first[order]
            rank=np.empty(len(order),dtype=np.uint32);rank[order]=np.arange(len(order),dtype=np.uint32)
            remap=rank[inverse];oldidx=array(p['indices']).reshape(-1)
            assert len(oldidx)%3==0 and int(oldidx.max())<n
            q=out['meshes'][mi]['primitives'][pi]
            for name,a in attrs.items():
                values=a[first]
                # Every original attribute row can be reconstructed bit-for-bit.
                for lo in range(0,n,131072):
                    assert np.array_equal(values[remap[lo:lo+131072]].view('u1'),a[lo:lo+131072].view('u1'))
                q['attributes'][name]=add_accessor(p['attributes'][name],values)
            indices=remap[oldidx].astype('<u4');q['indices']=add_accessor(p['indices'],indices,True)
            items.append({'mesh':mesh.get('name',str(mi)),'primitive':pi,'beforeVertices':n,'afterVertices':len(first),'triangles':len(indices)//3})
            print(f'{mi}:{pi} {n} -> {len(first)} vertices; all attribute rows exact',flush=True)
            del record,key,inverse,rank,remap,attrs
    # Compact accessor indices without changing node order, animation channels,
    # skin joints, hierarchy or material assignments.
    used=set()
    for mesh in out['meshes']:
        for p in mesh['primitives']:
            used.update(p['attributes'].values());used.add(p['indices'])
    for skin in out.get('skins',[]):
        if 'inverseBindMatrices' in skin:used.add(skin['inverseBindMatrices'])
    for anim in out.get('animations',[]):
        for s in anim['samplers']:used.update([s['input'],s['output']])
    ids=sorted(used);amap={old:new for new,old in enumerate(ids)}
    out['accessors']=[out['accessors'][i] for i in ids]
    for mesh in out['meshes']:
        for p in mesh['primitives']:
            p['attributes']={k:amap[i] for k,i in p['attributes'].items()};p['indices']=amap[p['indices']]
    for skin in out.get('skins',[]):
        if 'inverseBindMatrices' in skin:skin['inverseBindMatrices']=amap[skin['inverseBindMatrices']]
    for anim in out.get('animations',[]):
        for s in anim['samplers']:
            s['input']=amap[s['input']];s['output']=amap[s['output']]
    # Old view IDs and appended view IDs have disjoint ranges.
    old_count=len(g['bufferViews']);appended=newviews;newviews=[];viewmap={}
    finalbin=bytearray()
    def copyview(vi):
        if vi in viewmap:return viewmap[vi]
        v=copy.deepcopy(g['bufferViews'][vi] if vi<old_count else appended[vi-old_count])
        original=data if vi<old_count else newbin
        begin=v.get('byteOffset',0);blob=original[begin:begin+v['byteLength']]
        finalbin.extend(b'\0'*(-len(finalbin)%4));v['buffer']=0;v['byteOffset']=len(finalbin);finalbin.extend(blob)
        viewmap[vi]=len(newviews);newviews.append(v);return len(newviews)-1
    # Added accessors currently point into appended[], distinguish them by old
    # accessor identity before traversing the compacted accessor list.
    for a,old_ai in zip(out['accessors'],ids):
        vi=a['bufferView']+(old_count if old_ai>=len(g['accessors']) else 0)
        a['bufferView']=copyview(vi)
    for image in out.get('images',[]):
        assert 'bufferView' in image and not image.get('uri')
        image['bufferView']=copyview(image['bufferView'])
    out['bufferViews']=newviews;out['buffers']=[{'byteLength':len(finalbin)}]
    out.setdefault('asset',{}).setdefault('extras',{})['hi3dRuntimePacking']='exact-all-attribute-indexing-v1'
    assert out.get('nodes')==g.get('nodes')
    js=json.dumps(out,separators=(',',':'),ensure_ascii=False).encode();js+=b' '*(-len(js)%4);finalbin.extend(b'\0'*(-len(finalbin)%4))
    output=Path(target);assert not output.exists();output.parent.mkdir(parents=True,exist_ok=True)
    with output.open('wb') as f:
        f.write(struct.pack('<III',magic,2,28+len(js)+len(finalbin)));f.write(struct.pack('<II',len(js),jkind));f.write(js);f.write(struct.pack('<II',len(finalbin),bkind));f.write(finalbin)
    return {'source':Path(source).name,'output':output.name,'sourceBytes':len(raw),'outputBytes':output.stat().st_size,
            'beforeVertices':sum(x['beforeVertices'] for x in items),'afterVertices':sum(x['afterVertices'] for x in items),
            'triangles':sum(x['triangles'] for x in items),'allAttributesBitExact':True,'nodeOrderAndHierarchyUnchanged':True,
            'textureAndAnimationBytesUnchanged':True,'elapsedSeconds':time.perf_counter()-start,'primitives':items}

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('source');ap.add_argument('target');ap.add_argument('report');a=ap.parse_args()
    result=pack(a.source,a.target);Path(a.report).write_text(json.dumps(result,ensure_ascii=False,indent=2));print(json.dumps({k:v for k,v in result.items() if k!='primitives'},ensure_ascii=False))
