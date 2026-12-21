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
s=sp.check_output(['cpp','-P','-DCOMPOSE','src/renderer/Source/Grade.hlsl'],text=True)
s=s[:s.index('sampler2D streakMap')]
s+='\nuniform float4 supplied;vec4 meter(vec2 uv){return vec4(adaptLight(uv,supplied.rgb),1.0);}'
s=re.sub(r'(\w+ \w+) : register\(.*?\);',r'uniform \1;',s)
s=s.replace('static const','const').replace('float4 main(float2 uv:TEXCOORD0):COLOR0','float4 meter(float2 uv)').replace('[loop]','').replace('[branch]','')
s=s.replace('1-smoothstep','1.0-smoothstep').replace('),1.0,hudOptions', '),1.0,hudOptions')
s=s.replace('1-smoothstep','1.0-smoothstep').replace('1+.48','1.+.48').replace('1+over','1.+over').replace('1-gain','1.-gain').replace('1-result','1.-result').replace('max(0,','max(0.,')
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
s=s.replace('-.74,0)', '-.74,0.)').replace('(gain-1)', '(gain-1.)').replace('hudOptions.z>0 ', 'hudOptions.z>0. ')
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

tex=(i*4)();glGenTextures(4,tex)
for j,name in enumerate(['eyeHistory','paintMap','paintFog']):
 glUniform1i(loc(name),j)
def bind(j,a):
 glActiveTexture(33984+j);glBindTexture(3553,tex[j])
 for param in [0x2800,0x2801]:glTexParameteri(3553,param,0x2600)
 glTexImage2D(3553,0,0x881A,2,1,0,6408,5126,(f*8)(*(list(a)*2)))
bind(3,[0]*4)
fb=i();glGenFramebuffers(1,byref(fb));glBindFramebuffer(36160,fb.value)
glFramebufferTexture2D(36160,36064,3553,tex[3],0)
glViewport(0,0,2,1)
def highlight(rgb,trim=.40,mat=(.21176,.03529),smoke=0,flash=1):
 bind(0,[.16,flash,.7,.9]);bind(1,[.42,mat[0],mat[1],0]);bind(2,[0,0,0,smoke])
 glUniform4f(loc('response'),1,.775,1,.13)
 glUniform4f(loc('supplied'),*rgb,1)
 glUniform4f(loc('hudOptions'),1,2,trim,1)
 glDrawArrays(4,0,3)
 b=(f*8)();glReadPixels(0,0,2,1,6408,5126,b);assert glGetError()==0
 return list(b[:3])
for rgb in [(.9,.76,.26),(.75,.84,.99),(.86,.86,.86),(.1,.13,.22)]:
 old=highlight(rgb,0);new=highlight(rgb)
 assert old==highlight(rgb,smoke=.2) and old==highlight(rgb,mat=(.55,.64))
 assert (new!=old)==(rgb[0]>.38)
 assert all(x<=y for x,y in zip(new,old))
 print('input',rgb,'v21 peak',[round(x,3)for x in old],'v22',[round(x,3)for x in new])
