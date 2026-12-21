import os,re,subprocess as sp,sys
from ctypes import *
os.environ['LIBGL_ALWAYS_SOFTWARE']='1'
os.environ['EGL_PLATFORM']='surfaceless'
lib=CDLL('libEGL.so.1');gl=CDLL('libGLESv2.so.2')
i=c_int;p=c_void_p;f=c_float;cs=c_char_p
def func(gl,name,r,*args):
 fn=getattr(gl,name);fn.argtypes=args;fn.restype=r
 return fn
def make(raw):
 for line in raw.splitlines():
  if not line:continue
  k,n,*args=line.split()
  types={'i':i,'p':p,'f':f,'s':cs,'v':None}
  globals()[n]=func(lib if n.startswith('egl') else gl,n,types[k],*(types[t] for t in args))
make("""p eglGetDisplay p
i eglInitialize p p p
i eglBindAPI i
i eglChooseConfig p p p i p
p eglCreateContext p p p p
i eglMakeCurrent p p p p
s glGetString i
i glGetError
i glCreateShader i
v glShaderSource i i p p
v glCompileShader i
v glGetShaderiv i i p
v glGetShaderInfoLog i i p p
i glCreateProgram
v glAttachShader i i
v glLinkProgram i
v glGetProgramiv i i p
v glUseProgram i
i glGetUniformLocation i s
v glUniform4f i f f f f
v glUniform1i i i
v glGenTextures i p
v glActiveTexture i
v glBindTexture i i
v glTexParameteri i i i
v glTexImage2D i i i i i i i i p
v glGenFramebuffers i p
v glBindFramebuffer i i
v glFramebufferTexture2D i i i i i
i glCheckFramebufferStatus i
v glViewport i i i i
v glDrawArrays i i i
v glReadPixels i i i i i i p""")
d=eglGetDisplay(None);assert d and eglInitialize(d,None,None)
assert eglBindAPI(0x30A0)
cfg=p();num=i();assert eglChooseConfig(d,(i*5)(0x3033,1,0x3040,64,0x3038),byref(cfg),1,byref(num)) and num.value
ctx=eglCreateContext(d,cfg,None,(i*3)(0x3098,3,0x3038));assert ctx and eglMakeCurrent(d,None,None,ctx)
print(glGetString(0x1f01))
vsrc='#version 300 es\nvoid main(){gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.);}'
s=sp.check_output(['cpp','-P','-DMETER',sys.argv[1]+'/Source/Grade.hlsl'],text=True)
s=re.sub(r'(\w+ \w+) : register\(.*?\);',r'uniform \1;',s)
s=s.replace('static const','const').replace('float4 main(float2 uv:TEXCOORD0):COLOR0','float4 meter(float2 uv)').replace('[loop]','').replace('[branch]','')
s=s.replace('1-smoothstep','1.0-smoothstep').replace('),1.0,hudOptions', '),1.0,hudOptions')
s=re.sub('float([234])',r'vec\1',s)
s='''#version 300 es
precision highp float;
precision highp sampler2D;
#define frac fract
#define saturate(x) clamp(x,0.0,1.0)
#define lerp mix
#define tex2Dlod(t,q) textureLod(t,(q).xy,(q).w)
#define tex2D texture
out vec4 result;
'''+s+'\nvoid main(){result=meter(gl_FragCoord.xy/vec2(2.0,1.0));}'
program=glCreateProgram()
for ty,src in ((0x8B31,vsrc),(0x8B30,s)):
 shader=glCreateShader(ty);txt=cs(src.encode());glShaderSource(shader,1,byref(txt),None);glCompileShader(shader)
 ok=i();glGetShaderiv(shader,0x8B81,byref(ok))
 if not ok.value:
  error=create_string_buffer(3000);glGetShaderInfoLog(shader,3000,None,error);print(error.value);sys.exit(1)
 glAttachShader(program,shader)
glLinkProgram(program);glGetProgramiv(program,0x8B82,byref(ok));assert ok.value
glUseProgram(program)
def loc(tag):return glGetUniformLocation(program,tag.encode())
tex=(i*3)();glGenTextures(3,tex)
for t in tex:
 glBindTexture(3553,t)
 for param in [0x2800,0x2801]:glTexParameteri(3553,param,0x2600)
 glTexImage2D(3553,0,0x881A,2,1,0,6408,5126,None)
fb=i();glGenFramebuffers(1,byref(fb));glBindFramebuffer(36160,fb.value)
glViewport(0,0,2,1)
glUniform1i(loc('scene'),0);glUniform1i(loc('geom'),0);glUniform1i(loc('eyeHistory'),1)
idx=1
def step(dt,luma,day=1,visible=1,valid=1,rise=280):
 global idx
 def r(T):
  x=dt/T
  return 1-1/(1+x+x*x*.5+x**3/6)
 glUniform4f(loc('timing'),r(810),r(1280),valid,.87)
 glUniform4f(loc('pace'),dt/rise,r(100),0,0)
 glUniform4f(loc('solar'),.5,.45,visible,day);glUniform4f(loc('controls'),1-day,0,1,0)
 glActiveTexture(33984);glBindTexture(3553,tex[0]);glTexImage2D(3553,0,0x881A,2,1,0,6408,5126,(f*8)(*[luma]*8))
 glActiveTexture(33985);glBindTexture(3553,tex[idx]);idx=3-idx
 glFramebufferTexture2D(36160,36064,3553,tex[idx],0);assert glCheckFramebufferStatus(36160)==36053
 glDrawArrays(4,0,3)
 b=(f*8)();glReadPixels(0,0,2,1,6408,5126,b);assert glGetError()==0
 return list(b)
for rate in (40,60,120,144):
 step(50,.22,visible=0,valid=0)
 frames=[step(round(1000*(j+1)/rate)-round(1000*j/rate),.75) for j in range(rate)]
 a=[k[1] for k in frames]
 j=a.index(max(a))
 print(rate,'fps  first %.4f  peak %.4f at %.1f ms  at 1 s %.4f'%(a[0],a[j],1000*(j+1)/rate,a[-1]))
 if sys.argv[1]!='GRIDFocus20':
  assert max(a)==1 and 0<a[0]<.05 and .27<=(j+1)/rate<=.31 and all(x<=y for x,y in zip(a[:j],a[1:j+1])) and all(x>=y for x,y in zip(a[j:],a[j+1:])) and a[-1]<.45
 assert step(16,.10,day=0,visible=0)[1]==0
if sys.argv[1]!='GRIDFocus20':
 step(16,.73,valid=0,visible=0)
 flash=[step(16,.73,visible=1)[1] for _ in range(35)]
 assert 0<flash[0]<.05 and max(flash)>.99
 step(16,.7,visible=0,valid=0)
 assert all(step(16,.7,visible=0)[1]==0 for _ in range(30))
 print('daylight-only trigger, night veto, stable key and reset passed')
