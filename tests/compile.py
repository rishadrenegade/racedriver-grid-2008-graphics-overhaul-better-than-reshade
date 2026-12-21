from ctypes import *
from pathlib import Path
import re
l=CDLL('libshaderc.so.1')
def fn(name,rv,*args):
 f=getattr(l,'shaderc_'+name)
 f.argtypes=args;f.restype=rv
 return f
p=c_void_p;i=c_int;s=c_char_p;n=c_size_t
cc=fn('compiler_initialize',p)()
op=fn('compile_options_initialize',p)()
fn('compile_options_set_source_language',None,p,i)(op,1)
fn('compile_options_set_auto_map_locations',None,p,c_bool)(op,True)
fn('compile_options_set_auto_bind_uniforms',None,p,c_bool)(op,True)
comp=fn('compile_into_spv',p,p,s,n,i,s,s,p)
status=fn('result_get_compilation_status',i,p)
err=fn('result_get_error_message',s,p)
free=fn('result_release',None,p)
src=Path('src/renderer/Source/Grade.hlsl').read_text()
src=re.sub(r'sampler2D ([a-zA-Z]+) : register\(s(\d+)\);',r'Texture2D \1 : register(t\2); SamplerState \1S : register(s\2);',src)
src="""#define tex2Dlod(t,uv) t.SampleLevel(t##S,(uv).xy,(uv).w)
#define tex2D(t,uv) t.Sample(t##S,(uv))
"""+src
fail=0
for mode in ['METER','COMPOSE','COMPOSE COMPACT','DEPTH','DEPTH TRACE','DEPTH TRACE COMPACT','DEPTH ILLUMINATE','EXTRACT','SKYDAY','LAMPSEED','LAMPSPAN','LAMPOUT','SPARK','SPREAD','LIGHT','']:
 code=(''.join('#define '+m+' 1\n' for m in mode.split())+src).encode()
 res=comp(cc,code,len(code),1,b'Grade.hlsl',b'main',op)
 if status(res):
  fail+=1
  if fail<4: print(mode,err(res).decode()[:520])
 else:print(mode or 'base', 'OK')
 free(res)
print('failed',fail)
assert not fail
