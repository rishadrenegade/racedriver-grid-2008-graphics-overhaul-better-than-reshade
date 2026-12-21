from pathlib import Path
import json
s=Path('Grade.hlsl').read_text()
Path('grade.h').write_text('static const char shaderText[]=\n'+ '\n'.join(json.dumps(l+'\n') for l in s.splitlines())+';\n')
api=json.loads(Path('methods.json').read_text())
assert list(map(len,api))==[17,119,10]
code=[]
for n in range(10):
 args=',Word'*n
 code.append('typedef Word (WIN *F%d)(Ptr%s);'%(n,args))
code.append('typedef float (WIN *FFloat)(Ptr);')
Path('calls.h').write_text('\n'.join(code)+'\n')
code=[]
for i,sections in enumerate(api):
 funcs=[]
 for idx,(name,n) in enumerate(sections):
  custom={'CreateTexture','CreateCubeTexture','QueryInterface','AddRef','Release','CreateDevice','GetDirect3D','Reset','Present','GetSwapChain','GetDevice','CreateVertexShader','SetVertexShader','CreatePixelShader','SetPixelShader','DrawPrimitive','DrawIndexedPrimitive','DrawPrimitiveUP','DrawIndexedPrimitiveUP'}
  key='do'+name if name in custom else 'via'+str(i)+name
  if i==2 and name=='Present':key='doChainPresent'
  if name not in custom:
   args=''.join(', Word a%d'%k for k in range(n))
   params=''.join(',a%d'%k for k in range(n))
   rt,fn=('float','FFloat') if name=='GetNPatchMode' else ('Word','F%d'%n)
   code.append('static %s WIN %s(Wrap *w%s){return ((%s)VT(w->inner,%d))(w->inner%s);}'%(rt,key,args,fn,idx,params))
  funcs.append(' (Ptr)'+key)
 code.append('static Ptr vtable%d[]={\n%s\n};'%(i,',\n'.join(funcs)))
Path('forward.h').write_text('\n'.join(code)+'\n')

