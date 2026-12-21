// GRID Final 22. Input is the resolved, display-encoded back buffer.
// Light samples once. Vivid and Natural use a cross and four highlight taps.
sampler2D scene : register(s0);
#if defined(SKYDAY)
// Directly shade the day panorama (v0.xy, s0). Reuse its original
// scale and gamma and preserve texture addressing, including U wrap.
float4 skyKernel : register(c63); // texel xy, blend, unused
float4 skyScale : register(c64);
float3 skyRead(float2 uv){
    return tex2D(scene,uv).rgb;
}
float4 skyTap(float2 tc,float3 anchor,float w){
    float3 c=skyRead(tc);
    float3 e=c-anchor;
    // Diffuse compression steps and reject bright cloud edges.
    float a=w/(1.0+dot(e,e)*49.0);
    return float4(c*a,a);
}
float4 main(float2 uv:TEXCOORD0) : COLOR0 {
    float3 center=skyRead(uv);
    // Native18 panoramas are often enlarged from 4096 x 512. Keep
    // a small angular footprint on those rebuilt textures as well.
    float2 stepUV=max(skyKernel.xy,float2(.000244140625,.001953125))*.94;
    float2 x=float2(stepUV.x,0),y=float2(0,stepUV.y);
    float4 sum=float4(center*2.0,2.0);
    sum+=skyTap(uv+x,center,1.35)+skyTap(uv-x,center,1.35);
    sum+=skyTap(uv+y,center,1.35)+skyTap(uv-y,center,1.35);
    sum+=skyTap(uv+x+y,center,.94)+skyTap(uv-x-y,center,.94);
    sum+=skyTap(uv+x-y,center,.94)+skyTap(uv-x+y,center,.94);
    sum+=skyTap(uv+2.18*x,center,.52)+skyTap(uv-2.18*x,center,.52);
    sum+=skyTap(uv+2.18*y,center,.52)+skyTap(uv-2.18*y,center,.52);
    float3 color=lerp(center,sum.rgb/sum.w,skyKernel.z);
    return float4(pow(max(color*skyScale.x,0.0),skyScale.y),1.0);
}
#elif defined(LAMPSEED) || defined(LAMPSPAN) || defined(LAMPOUT)
// The row scan uses independent red/white maxima in both directions.
// All passes run at the back buffer size. No history and no fixed bins.
sampler2D streakInput : register(s2);
sampler2D lampTag : register(s5);
sampler2D fogTag : register(s6);
float4 lampParams : register(c0); // dy, night, smoke, amount
float4 strideParams : register(c1); // stride / width
#ifdef LAMPSEED
float4 main(float2 uv:TEXCOORD0):COLOR0 {
    float tag=tex2Dlod(lampTag,float4(uv,0,0)).a;
    float3 c=tex2Dlod(scene,float4(uv,0,0)).rgb;
    float red=smoothstep(.20,.50,c.r-max(c.g,c.b))*smoothstep(.48,.89,c.r);
    float white=smoothstep(.57,.965,min(c.r,min(c.g,c.b)))*lampParams.y;
    float smoke=tex2Dlod(fogTag,float4(uv,0,0)).a*lampParams.z;
    float visible=smoothstep(.10,.72,tag)*(1-smoothstep(.004,.115,smoke));
    return float4(red,white,red,white)*visible;
}
#elif defined(LAMPSPAN)
float4 main(float2 uv:TEXCOORD0):COLOR0 {
    float4 peak=tex2Dlod(streakInput,float4(uv,0,0));
    [unroll] for(int j=1;j<=3;j++){
        float d=strideParams.x*j;
        float2 l=tex2Dlod(streakInput,float4(uv-float2(d,0),0,0)).rg;
        float2 r=tex2Dlod(streakInput,float4(uv+float2(d,0),0,0)).ba;
        peak=max(peak,float4(l,r)*exp2(-4.55*d));
    }
    return peak;
}
#else
float3 sampleRow(float2 uv){
    float4 rgba=tex2D(streakInput,uv);
    float2 peak=max(rgba.xy,rgba.zw);
    float2 shaped=peak*(.48+.52*peak*peak);
    return max(shaped.x*float3(1,.067,.025),shaped.y*float3(.83,.92,1));
}
float4 main(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=float2(0,lampParams.x);
    float3 center=sampleRow(uv);
    float3 tight=sampleRow(uv-d)+sampleRow(uv+d);
    float3 spread=sampleRow(uv-3.*d)+sampleRow(uv+3.*d);
    float3 broad=sampleRow(uv-5.*d)+sampleRow(uv+5.*d);
    float3 v=.44*center+.16*tight+.085*spread+.035*broad;
    return float4(min(lampParams.w*(.31*v+.15*max(center-.5*broad,0.)),.62),0);
}
#endif
#elif defined(SPARK)
// Only used for additive unlit sprites. Their vertex tint is TEXCOORD1.
// Weight the warm centre and let the source alpha continue to shape it.
float4 main(float2 uv:TEXCOORD0,float4 tint:TEXCOORD1):COLOR0 {
    float4 a=tex2D(scene,uv)*tint;
    float hot=smoothstep(.055,.34,a.r-a.b)*smoothstep(.095,.48,a.r);
    float v=hot*smoothstep(.025,.41,a.g);
    a.rgb=lerp(a.rgb,a.rgb*float3(2.08,1.74,1.12)+float3(.16,.085,.046)*a.r*a.r,v);
    return a;
}
#else
float4 tuning : register(c0);  // reciprocal width and height, vibrance, tonal strength
float4 optics : register(c1);  // local detail, highlight spread
static const float3 Y = float3(.2126,.7152,.0722);
float3 readScene(float2 uv) {return tex2D(scene,uv).rgb;}
float3 glint(float2 uv){
    float3 c=readScene(uv);
    float w=saturate((dot(c,Y)-.715)*3.51);
    return c*w*w;
}
// The final frame includes HUD pixels. Limit glow sources in the four corners.
float apertureMask(float2 uv){
    float2 t=abs(uv-.5);
    return 1-smoothstep(.18,.265,t.x)*smoothstep(.155,.237,t.y);
}
// Keep the old corner weights for metering and emitter detection only.
// Do not dim the actual rendered scene underneath the race HUD.
float4 hudOptions : register(c16);
float gradeMask(float2 p){return lerp(apertureMask(p),1.0,hudOptions.x);}
// Registers supplied to full lighting passes, in addition to the original c0..10.
float4 surfaceTune : register(c15); // response, streaks, relief, sun gold
float4 controls : register(c14);  // night veto, high-sun gain, sun multiplier, reserved
float4 solar : register(c11);     // projected UV, valid direction, day sky
float4 lens : register(c12);      // lens reflections, shafts, light glow, sparks
float4 material : register(c13);  // local relief, colour transfer, contacts, smoke
#if defined(METER) || defined(COMPOSE) || defined(EXTRACT)
sampler2D eyeHistory : register(s7);
float4 timing : register(c8);
float4 response : register(c9);
#endif
#ifdef METER
// Two RGBA16F pixels.
sampler2D geom : register(s4);
// Left stores EV, flash, scene key and visibility.
// Right holds the start, peak, phase of the flash and raw visibility.
float4 pace : register(c10); // elapsed/rise time, visibility response, spare, spare
// No image, normals, AO, color or depth are reprojected between frames.
float4 main(float2 uv:TEXCOORD0):COLOR0 {
    float lum=0.0,logLum=0.0,weight=0.0,high=0.0;
    [loop] for(int i=0;i<192;i++){
        float row=floor(float(i)*.0625);
        float col=float(i)-16.0*row;
        float2 q=float2(.047+.059*col+.017*frac(row*.618),.072+.075*row+.015*frac(col*.618));
        float w=apertureMask(q)*(.28+.72*saturate(1.0-1.85*length(q-float2(.5,.46))));
        float y=clamp(dot(tex2Dlod(scene,float4(q,0,0)).rgb,Y),.041,.96);
        lum+=w*y; logLum+=w*log2(y); weight+=w;
        high+=w*smoothstep(.68,.94,y);
    }
    float key=(lum/weight)*.6+exp2(logLum/weight)*.4;
    float4 h=tex2Dlod(eyeHistory,float4(.25,.5,0,0));
    float2 sun=solar.xy;
    // Above the screen, test the light path at the top of the glass,
    // never move the disc onto that test point.
    float reach=controls.y;
    if(reach>0.0)sun.y=max(sun.y,.044);
    float2 dist=min(sun,1.0-sun);
    float visible=0.0;
    float edge=min(dist.x,dist.y);
    bool projected=solar.z>.5 && edge>.0;
    [branch] if(projected&&controls.x<.5){
        float2 a=float2(.009,.015);
        float3 center=tex2Dlod(scene,float4(sun,0,0)).rgb;
        float core=dot(center,Y);
        float3 surround=tex2Dlod(scene,float4(sun+a,0,0)).rgb+tex2Dlod(scene,float4(sun-a,0,0)).rgb;
        a.x=-a.x;
        surround+=tex2Dlod(scene,float4(sun+a,0,0)).rgb+tex2Dlod(scene,float4(sun-a,0,0)).rgb;
        float mean=dot(surround,Y)*.25;
        // Blue daylight can be much darker than a white cloud. Preserve
        // the source on either, but reject saturated foreground paint.
        float blue=smoothstep(.012,.134,center.b-center.r)*smoothstep(.16,.48,center.g);
        float base=smoothstep(.335,.65,core)*smoothstep(.225,.54,mean);
        float clear=blue*smoothstep(.22,.49,core)*smoothstep(.18,.42,mean);
        visible=max(base,clear)*smoothstep(.002,.044,edge);
        visible*=.65+.35*apertureMask(sun);
        if(reach>0.0)visible*=reach;
        if(hudOptions.y>.5){
            float4 depth=tex2Dlod(geom,float4(sun,0,0));
            float z=abs(hudOptions.y<1.5?depth.r+depth.g:depth.b+depth.a);
            if(z>.5)visible*=smoothstep(36.0,112.0,z);
        }
    }
    // A missing, clipped or hidden source cannot be replaced with sky
    // luminance. The scene key may still drive the independent eye response.
    float raw=visible;
    // Half precision EV values, one time constant per direction.
    float target=clamp(1.13*log2(.395/key)-.105*high/weight-.08*visible,-.115,timing.w);
    float old=lerp(target,h.r,timing.z);
    float ev=lerp(old,target,target<old?timing.x:timing.y);
    float entry=smoothstep(.034,.205,key-h.b)*smoothstep(.24,.44,key);
    // Keep the old peak calculation. A one-frame event is retained through
    // the rise. Only the scalar envelope has history, never the color frame.
    float4 prior=tex2Dlod(eyeHistory,float4(.75,.5,0,0))*timing.z;
    float first=saturate((raw-prior.a)*1.25-.025);
    float evGap=saturate((ev-target-.028)*1.55)*smoothstep(.245,.435,key);
    float request=max(max(first,entry),evGap)*timing.z;
    float start=prior.r, peak=prior.g, phase=prior.b;
    float pulse=h.g*timing.z;
    // During recovery, remember the falling request. A sustained EV gap
    // must never re-trigger an attack just because the pulse began to decay.
    if(phase>=1.0)peak=min(peak,request);
    if(request>max(peak+.008,pulse+.004)){
        start=pulse; peak=request; phase=0.0;
    }
    if(peak>0.0 && phase<1.0){
        phase=saturate(phase+pace.x);
        pulse=lerp(start,peak,phase*phase*(3.0-2.0*phase));
    }else{
        pulse*=1.0-timing.x; phase=1.0;
    }
    if(controls.x>.5){pulse=0.0;peak=0.0;phase=1.0;}
    visible=min(lerp(h.a*timing.z,raw,pace.y),raw*1.38);
    if(uv.x>.5)return float4(start,peak,phase,raw);
    return float4(ev,pulse,key,visible);
}
#elif defined(COMPOSE)
#ifndef COMPACT
sampler2D paintMap : register(s5);
sampler2D paintFog : register(s6);
// finishFor() encodes car paint as G=.21, B=.035. No other
// material family has that pair. A softly tapered match avoids a
// second silhouette at MSAA edges. No history or extra RT.
float paintWeight(float2 uv,float y){
    float2 q=abs(tex2Dlod(paintMap,float4(uv,0,0)).gb-float2(.21,.035));
    float match=1-smoothstep(.003,.022,max(q.x,q.y*1.8));
    float smoke=tex2Dlod(paintFog,float4(uv,0,0)).a*hudOptions.w;
    return match*hudOptions.z*smoothstep(.38,.84,y)*(1-smoothstep(.002,.09,smoke));
}
#endif
float3 adaptLight(float2 uv,float3 rgb){
    float4 eye=tex2Dlod(eyeHistory,float4(.25,.5,0,0));
    float blend=response.x*response.z*gradeMask(uv);
    float y=dot(rgb,Y);
    float flash=eye.y*response.y*smoothstep(.17,.68,y);
    flash*=1+.48*eye.a*smoothstep(.44,.82,y);
    float gain=exp2((eye.x+response.w+1.09*flash)*blend/2.2);
    // Let the eye settle on midtones without pulling white speculars
    // or the centre of a lamp down to the colour of concrete.
    float preserve=smoothstep(.68,.994,max(rgb.r,max(rgb.g,rgb.b)));
    gain+=max(0,1-gain)*preserve*.94;
    float3 projected=rgb*gain;
    float3 over=max(projected-.74,0);
    float3 roll=projected-over+over/(1+over*2.00);
    float3 result=lerp(projected,roll,saturate((gain-1)*4.2));
    result+=flash*blend*.41*smoothstep(.39,.88,y)*(1-result);
    result=saturate(result);
#ifndef COMPACT
    // Blend some pre-exposure color back into sunlit bodywork only.
    // Keep the measured flash curve and image-wide sun/lens settings.
    [branch] if(hudOptions.z>0 && y>.38){
        float weight=paintWeight(uv,y);
        result=lerp(result,min(result,rgb*.965),1.5*weight);
    }
#endif
    return result;
}
#endif

#ifdef EXTRACT
float brightest(float3 c){return max(c.x,max(c.y,c.z));}
float4 main(float2 uv:TEXCOORD0) : COLOR0 {
    float2 d=tuning.xy, k=float2(d.x,-d.y);
    float3 a=readScene(uv+d),b=readScene(uv-d),c=readScene(uv+k),e=readScene(uv-k);
    // Quarter resolution retains the previous extraction kernel.
    float3 color=lerp(.25*(a+b+c+e),max(max(a,b),max(c,e)),.42);
    // Native and half modes use an overlapping footprint. Include the
    // pixel itself so a subpixel reflection cannot slip between four taps.
    if(tuning.z>.25){
        float3 mid=readScene(uv);
        float2 h=.60*d,j=float2(h.x,-h.y);
        float3 smoothCenter=.25*(readScene(uv+h)+readScene(uv-h)+readScene(uv+j)+readScene(uv-j));
        float3 filtered=.22*mid+.54*smoothCenter+.06*(a+b+c+e);
        color=lerp(filtered,max(mid,max(max(a,b),max(c,e))),.18);
    }
    float2 x=float2(18*d.x,0),y=float2(0,18*d.y);
    float3 nearLight=.25*(readScene(uv+x)+readScene(uv-x)+readScene(uv+y)+readScene(uv-y));
    float2 u=2.35*(x+y),v=2.35*(x-y);
    float3 ring=.25*(readScene(uv+u)+readScene(uv-u)+readScene(uv+v)+readScene(uv-v));
    float3 env=lerp(nearLight,ring,.45);
    float night=1-smoothstep(.105,.39,dot(env,Y));
    float peak=brightest(color),lum=dot(color,Y);
    float sat=peak-min(color.r,min(color.g,color.b));
    float contrast=max(lum-dot(env,Y),.84*(peak-brightest(env)));
    float whites=smoothstep(.58-.18*night,.935-.185*night,lum);
    float neon=smoothstep(.85-.53*night,1.0-.38*night,peak)*smoothstep(.085,.275,sat);
    float isolated=smoothstep(.065,.365,contrast);
    float gate=max(whites,neon)*isolated*apertureMask(uv);
    // Small red lamps and orange sparks should light adjacent pixels, while a
    // bright painted door or an expanse of asphalt should contribute little.
    float red=smoothstep(.16,.49,color.r-max(color.g,color.b))*smoothstep(.39,.81,color.r);
    float amber=smoothstep(.16,.52,color.g-color.b)*smoothstep(.38,.8,color.r)*smoothstep(.025,.21,color.r-color.b);
    float local=smoothstep(.075,.35,contrast)*apertureMask(uv);
    float3 tint=color*lerp(1.0,color/max(.1,peak),.57);
    float source=gate*(.23+.77*night);
    source=max(source,local*red*(.1+.83*night));
    // A painted chevron or road marking must not generate spark bloom.
    float warmPaint=smoothstep(.09,.38,color.g-color.b)*(1.0-night);
    float spark=amber*local*max(.10,night)*lens.w;
    source*=1.0-.70*warmPaint;
    float3 light=tint*source*(.69+1.13*night)+float3(1,.45,.076)*spark*.86;
    // Catch small colored emitters in daylight too. Require a brighter
    // center than both surrounds, to avoid bleeding across paint or sky.
    float peakDelta=peak-max(brightest(nearLight),brightest(ring));
    float isolatedHot=smoothstep(.12,.47,peakDelta)*smoothstep(.71,.99,peak);
    float chromaHot=smoothstep(.12,.47,sat);
    float glintMask=isolatedHot*apertureMask(uv)*(.46+.54*chromaHot);
    light+=tint*glintMask*surfaceTune.y*.53*(1.0-.70*warmPaint);
    // Integrate directional visibility in the glare pass. The sun
    // reading turns off the fan promptly when a building covers it.
    [branch] if(solar.z>.5&&controls.x<.5&&response.x>0&&lens.y>0){
        float sun=tex2Dlod(eyeHistory,float4(.25,.5,0,0)).a*controls.z;
        float2 sourceUV=float2(solar.x,max(-.024,solar.y));
        float2 delta=sourceUV-uv;
        float fall=saturate(1.0-length(delta*float2(d.y/d.x,1))*1.17);
        [branch] if(fall*sun>.002){
            float openSky=0,through=1;
            [loop] for(int i=1;i<=14;i++){
                float2 pos=sourceUV-delta*(i*.07);
                float brightness=dot(tex2Dlod(scene,float4(pos,0,0)).rgb,Y);
                float clearSky=smoothstep(.40,.80,brightness);
                through*=.835+.165*clearSky;
                openSky+=clearSky*through;
            }
            light+=lerp(float3(1,.955,.866),float3(1.18,.943,.41),surfaceTune.w)*(.022*openSky*sun*fall*fall*fall*lens.y)*gradeMask(uv);
        }
    }
    return float4(saturate(light),1);
}
#elif defined(SPREAD)
sampler2D inputLight : register(s2);
float3 diffuseTap(float2 uv){return tex2D(inputLight,uv).rgb;}
float3 tapPair(float2 uv,float2 off){return diffuseTap(uv+off)+diffuseTap(uv-off);}
float4 main(float2 uv:TEXCOORD0):COLOR0 {
    // Bilinear pairs representing a smooth 21-tap kernel in each direction.
    float2 stepUV=tuning.xy;
    float3 c=.144*diffuseTap(uv);
    c+=.228*tapPair(uv,stepUV*1.446);
    c+=.117*tapPair(uv,stepUV*3.396);
    c+=.052*tapPair(uv,stepUV*5.38);
    c+=.022*tapPair(uv,stepUV*7.36);
    c+=.009*tapPair(uv,stepUV*9.35);
    // Stagger the wide kernel by two native pixels in each direction.
    // The added taps reduce comb patterns around small moving highlights.
    if(tuning.z>.5){
        float3 other=.144*tapPair(uv,stepUV*.5);
        other+=.228*(tapPair(uv,stepUV*.946)+tapPair(uv,stepUV*1.946));
        other+=.117*(tapPair(uv,stepUV*2.896)+tapPair(uv,stepUV*3.896));
        other+=.052*(tapPair(uv,stepUV*4.88)+tapPair(uv,stepUV*5.88));
        other+=.022*(tapPair(uv,stepUV*6.86)+tapPair(uv,stepUV*7.86));
        other+=.009*(tapPair(uv,stepUV*8.85)+tapPair(uv,stepUV*9.85));
        c=.5*c+.25*other;
    }
    return float4(c,1);
}
#elif defined(COMPOSE)
sampler2D streakMap : register(s1);
sampler2D brightMap : register(s2);
sampler2D cloudMap : register(s3);
float3 streakSample(float2 uv){return tex2D(streakMap,uv).rgb;}
float3 lightSample(float2 uv){return tex2D(brightMap,uv).rgb;}
float3 cloudSample(float2 uv){return tex2D(cloudMap,uv).rgb;}
float3 pin(float2 uv){
    float3 s=readScene(uv);
    float white=smoothstep(.805,.99,dot(s,Y));
    float red=smoothstep(.18,.51,s.r-max(s.g,s.b))*smoothstep(.45,.87,s.r);
    float sparks=smoothstep(.19,.52,s.g-s.b)*smoothstep(.58,.96,s.r);
    return s*max(white,max(red*(.25+.75*optics.w),sparks*lens.w*.82));
}
float3 filament(float2 uv){
    float3 c=readScene(uv);
    float warm=max(c.r-c.b,c.g-c.b);
    float v=max(dot(c,Y),c.r*saturate(warm*2.6));
    return c*saturate((v-.69)*3.45);
}
float disc(float2 p,float size){
    float r2=dot(p,p)/(size*size);
    return saturate(1-r2)*(.48+.52*smoothstep(.33,.78,r2));
}
float3 opticsPass(float2 uv,float3 rgb){
    float2 p=tuning.xy,dx=float2(p.x,0),dy=float2(0,p.y);
    float3 hot=lightSample(uv),haze=cloudSample(uv);
    float3 s=readScene(uv);
    float3 surround=.25*(readScene(uv+dx*6)+readScene(uv-dx*6)+readScene(uv+dy*6)+readScene(uv-dy*6));
    float y=dot(s,Y);
    float3 diff=max(s-surround,0);
    float edge=smoothstep(.048,.36,max(diff.r,max(diff.g,diff.b)));
    float3 lineGlow;
    // Keep the final shader within the legacy instruction budget.
    lineGlow=.32*(filament(uv+dx*3)+filament(uv-dx*3))+.17*(filament(uv+dx*8)+filament(uv-dx*8));
    float3 lamp=pin(uv);
    float3 localLine=max(lineGlow-lamp*.80,0);
    float3 tight=.72*hot+.255*haze+.085*(lightSample(uv+dx*5)+lightSample(uv-dx*5));
    float3 glow=(tight+.47*localLine*(1-smoothstep(.43,.88,dot(surround,Y))))*lens.z;
    float3 core=lamp*edge;
    glow+=core*float3(1.1,.7,.37)*lens.z;
    float spark=smoothstep(.17,.49,s.g-s.b)*smoothstep(.52,.93,s.r)*edge;
    glow+=float3(.86,.66,.32)*spark*lens.w;
#ifdef COMPACT
    glow+=surfaceTune.y*.39*max(streakSample(uv)-haze,0);
#else
    // The intermediate horizontal blur preserves the lamp color. Reject
    // broad, unmodulated highlights by subtracting the two-axis blur.
    float3 opticalLine=streakSample(uv);
    float2 reach=dx*23.0;
    opticalLine+=.34*(streakSample(uv+reach)+streakSample(uv-reach));
    opticalLine+=.10*(streakSample(uv+2*reach)+streakSample(uv-2*reach));
    opticalLine=max(opticalLine-1.62*haze,0);
    glow+=surfaceTune.y*(.50*opticalLine+.12*max(hot-haze,0));
#endif
    // Keep daytime yellow detail confined to its actual pixel footprint.
    // Leave night lamps and off-color daylight highlights alone.
    float painted=smoothstep(.08,.39,s.g-s.b)*(1-smoothstep(.12,.40,s.r-s.g));
    glow*=lerp(.66-.48*painted,1.0,optics.w);
    float3 sunFX=0;
    float solarTint=0;
    float4 meter=tex2Dlod(eyeHistory,float4(.25,.5,0,0));
    [branch] if(solar.z>.5 && controls.x<.5 && meter.a>.001 && response.x>0 && lens.x>0){
        float2 sourceUV=float2(solar.x,max(-.024,solar.y));
        float2 aspect=float2(p.y/p.x,1);
        float2 q=(uv-.5)*aspect;
        float2 source=(sourceUV-.5)*aspect;
        float2 delta=q-source;
        float dist=length(delta);
        float2 crosshair=abs(delta);
        float streak=exp2(-crosshair.y*370-crosshair.x*6.7);
        float axis=min(crosshair.x,crosshair.y);
        float diag=abs(crosshair.x-crosshair.y);
        float spikes=exp2(-min(axis*710,diag*470)-10.2*dist);
        float solarCore=9.8*exp2(-dist*59)+.48*exp2(-dist*11.5)+1.98*streak+1.48*spikes;
        float3 ghosts=float3(.31,.80,1)*disc(q+source*.39,.056);
        ghosts+=float3(1,.54,.21)*disc(q+source*.76,.071);
        ghosts+=float3(.44,.97,.77)*disc(q-source*.36,.03);
        ghosts+=float3(.79,.45,.98)*disc(q+source*.13,.017);
        float ring=exp2(-abs(length(q+source*.49)-.088)*390);
        float burst=controls.z*meter.a*(1+.65*meter.g);
        // Blend toward neutral white only at the brightest intensities.
        // Apply warmth locally in the penumbra, outside the scene grade.
        float radiance=solarCore*lens.x*burst;
        float whiteCore=smoothstep(1.8,5.7,radiance);
        float warm=surfaceTune.w*smoothstep(.072,.29,radiance);
        float3 spectrum=lerp(float3(1,.898,.70),lerp(float3(1.25,.933,.245),float3(1.065,.99,.917),whiteCore),warm);
        solarTint=warm*smoothstep(.085,.49,radiance)*(1-smoothstep(.94,4.6,radiance));
        sunFX=(spectrum*solarCore+.93*ghosts+float3(.18,.24,.34)*ring)*lens.x*burst;
    }
    float3 add=(glow+sunFX)*gradeMask(uv)*optics.z;
    float3 result=rgb+(1-exp2(-1.58*add))*(1-rgb);
    // Even on a bright cloud, keep a warm shoulder around the white point.
    result*=1-float3(0,.014,.126)*solarTint*gradeMask(uv)*optics.z;
    return result;
}
#endif
#ifdef DEPTH
sampler2D geom : register(s4);
float4 camera : register(c2); // half-frustum tangent, depth channel, reserved
float4 fx : register(c3); // AO amount, SSR amount, ray reach and fade end
float zAt(float2 uv){
    float4 z=tex2Dlod(geom,float4(uv,0,0));
    // The velocity-depth buffer stores a high term and a residual.
    // The reduced depth variant has a second pair for the opposite bound.
    return min(abs(lerp(z.b+z.a,z.r+z.g,camera.z)),4000.0);
}
float3 viewPos(float2 uv,float z){
    return float3((uv-.5)*float2(2,-2)*camera.xy,1)*z;
}
float2 screenAt(float3 p){
    return .5 + p.xy * float2(.5,-.5) / (camera.xy*max(p.z,.03));
}
float edgeFade(float2 uv){
    float2 f=min(uv,1-uv);
    return saturate(min(f.x,f.y)*13.0);
}
float3 adjacent(float2 uv,float2 stepUV){
    float2 t=uv+stepUV;
    return viewPos(t,zAt(t));
}
float3 gradient3(float3 a,float3 b){
    return abs(a.z)<abs(b.z)?a:b;
}
float3 safeUnit(float3 v){return v*rsqrt(max(dot(v,v),1e-10));}
// Use a wider symmetric derivative on continuous geometry. Fall back to
// the side closer in depth at silhouettes and around foreground cars.
float3 wideDerivative(float2 uv,float3 p,float2 stepUV){
    float3 a=adjacent(uv,stepUV)-p;
    float3 b=p-adjacent(uv,-stepUV);
    float curvature=abs(a.z-b.z);
    float support=.0018*p.z+.16*(abs(a.z)+abs(b.z));
    float both=1-smoothstep(support,3*support,curvature);
    return lerp(gradient3(a,b),.5*(a+b),both);
}
float3 surfaceNormal(float2 uv,float3 p){
    float2 foot=optics.zw*(camera.z>.5?2:4);
    float3 x=wideDerivative(uv,p,float2(foot.x,0));
    float3 y=wideDerivative(uv,p,float2(0,foot.y));
    float3 n=safeUnit(cross(x,y));
    if(dot(n,p)>0)n=-n;
    return n;
}

sampler2D smokeOpacity : register(s6);
float4 maskInfo : register(c7);
float smokeAt(float2 uv){
    if(maskInfo.x<.5)return 1;
    float a=tex2Dlod(smokeOpacity,float4(uv,0,0)).a;
    return 1-smoothstep(.004,.105,a);
}
float throughSmoke(float2 uv){
    // Suppress the whole overlay if replay failed for every
    // detected particle draw. Strict mode always takes this path.
    if(maskInfo.z>.5 && maskInfo.y>.5 && (maskInfo.y>1.5 || maskInfo.x<.5))return 0;
    if(maskInfo.x<.5)return 1;
    float2 offset=tuning.xy*2.5;
    float2 other=float2(offset.x,-offset.y);
    float c=tex2Dlod(smokeOpacity,float4(uv,0,0)).a;
    float edge=tex2Dlod(smokeOpacity,float4(uv+offset,0,0)).a+
               tex2Dlod(smokeOpacity,float4(uv-offset,0,0)).a+
               tex2Dlod(smokeOpacity,float4(uv+other,0,0)).a+
               tex2Dlod(smokeOpacity,float4(uv-other,0,0)).a;
    return 1-smoothstep(.003,.11,max(c,.48*edge));
}
#if defined(ILLUMINATE)
// Secondary diffuse lighting only. GRID owns projected lights.
float3 currentColor(float2 uv){return tex2Dlod(scene,float4(uv,0,0)).rgb;}
float3 diffuseGI(float2 uv,float3 p,float3 n,float3 surface){
    if(p.z>=63 || camera.w<=0)return 0;
    float3 irradiance=0;
    float2 dir=float2(.92388,.38268);
    float rad=clamp(1.97/(camera.y*p.z),.017,.19);
    // Interleaved near/far spiral. Test depth halfway to the source
    // in perspective to reject bounce through visible occluders.
    [loop] for(int i=0;i<12;i++){
        float2 q=uv+dir*float2(camera.y/camera.x,1)*(rad*(.115+.078*i));
        float z=zAt(q);
        float3 v=viewPos(q,z)-p;
        float d2=dot(v,v);
        float cosine=saturate((dot(n,v)-.016)*rsqrt(d2+.001));
        float middle=(2*p.z*z)/max(.01,p.z+z);
        float clearPath=smoothstep(-.21,-.016,zAt((q+uv)*.5)-middle);
        float weight=cosine*smokeAt(q)*clearPath*saturate(1-d2*.058)*edgeFade(q)*apertureMask(q);
        float3 incoming=currentColor(q);
        float3 colorFlux=max(0,incoming+(.59*(incoming-dot(incoming,Y))));
        irradiance+=colorFlux*colorFlux*weight;
        dir=float2(-.737369*dir.x-.67549*dir.y,.67549*dir.x-.737369*dir.y);
    }
    float3 reflectance=.48+.52*sqrt(saturate(surface));
    float3 energy=irradiance*.125*material.y*reflectance;
    return camera.w*(1-smoothstep(33,63,p.z))*energy/(1+energy*4.6);
}
float4 main(float2 uv:TEXCOORD0):COLOR0{
    float z=zAt(uv);
    if(!(z>.12 && z<125))return 0;
    float3 p=viewPos(uv,z);
    float3 n=surfaceNormal(uv,p);
    float3 surface=currentColor(uv);
    if(maskInfo.w<.5)return 0;
    float3 lit=diffuseGI(uv,p,n,surface);
    float visibility=throughSmoke(uv);
    // Smoke draws supply opacity. A short integration toward the light
    // adds a lit edge and denser interior while suppressing AO under smoke.
    float3 scatter=0;
    [branch] if(maskInfo.x>.5&&material.w>0){
        float density=tex2Dlod(smokeOpacity,float4(uv,0,0)).a;
        [branch] if(density>.003){
            float2 d=solar.z>.5?(solar.xy-uv)*.016:float2(.002,-.009);
            float optical=0;
            [loop] for(int i=1;i<=4;i++)optical+=tex2Dlod(smokeOpacity,float4(uv+d*i,0,0)).a;
            float transmitted=exp2(-optical*1.85);
            float thick=1-exp2(-5*density);
            float3 tint=lerp(float3(.405,.53,.72),float3(1,.973,.89),solar.w);
            float3 nearSource=currentColor(uv+d*2.5);
            scatter=material.w*thick*transmitted*(.063*tint+.04*nearSource);
        }
    }
    float3 room=saturate(1-surface);
    return float4((lit*visibility*room+scatter)*room*edgeFade(uv)*apertureMask(uv),0);
}

#else
// Contact shadows use the actual projected light direction and current linear
// scene depth. Reject the far side of silhouettes and unsupported pixels.
float sunContact(float2 uv,float3 p,float3 n){
    if(solar.z<.5||p.z>43||material.z<=0)return 0;
    float3 l=safeUnit(viewPos(solar.xy,1));
    float visibility=0;
    [loop] for(int i=1;i<=6;i++){
        float len=.035*i*i+.024;
        float3 ray=p+n*(.016+.00082*p.z)+l*len;
        float2 q=screenAt(ray);
        float block=ray.z-zAt(q);
        float bias=.014+.0009*p.z;
        float occ=smoothstep(bias,2.4*bias,block)*(1-smoothstep(.14,.39,block));
        visibility=max(visibility,occ*edgeFade(q)*smokeAt(q)*(1-.086*i));
    }
    return visibility*saturate(dot(n,l)*4)*.195*material.z*(1-smoothstep(23,43,p.z));
}
float occlusion(float2 uv,float3 p,float3 n,float radius,out float3 bounce){
    float ao=0; bounce=0;
    float2 dir=float2(.9689124,.247404);
    // Spiral with a fixed phase to avoid frame noise.
    [loop] for(int i=0;i<8;i++){
        float2 q=uv+dir*tuning.xy*radius*(.21+.111*i);
        float3 dv=viewPos(q,zAt(q))-p;
        float d2=dot(dv,dv);
        float hemi=saturate((dot(n,dv)-.013)*rsqrt(d2+.0008)-.088);
        float uncovered=smokeAt(q);
        ao+=uncovered*hemi*saturate(1-d2*.48);
        // Local diffuse color transfer. Reject unrelated depth layers.
        float3 lit=tex2Dlod(scene,float4(q,0,0)).rgb;
        float facing=saturate(dot(n,dv)*rsqrt(d2+.0008)+.10);
        bounce+=uncovered*lit*lit*facing*saturate(1-d2*.41)*apertureMask(q);

        dir=float2(-.73737*dir.x-.67549*dir.y,.67549*dir.x-.73737*dir.y);
    }
    return saturate(ao*.22);
}
#ifdef TRACE
// Screen space ray march against GRID's linear depth texture.
sampler2D reflectivity : register(s5);
float4 reflection(float2 uv,float3 p,float3 n,float3 properties){
    float3 v=safeUnit(p);
    float3 r=reflect(v,n);
    if(fx.y<=0)return float4(0,0,0,0);
    float weight=properties.r;
    float rough=properties.g;
    float variation=surfaceTune.x*camera.w;
    float grazing=1-saturate(abs(dot(n,v)));
    float fresnel=grazing*grazing*grazing*grazing*grazing;
    float coat=lerp(1.16,.48,saturate(rough*1.23));
    weight*=lerp(1,coat*(.93+.42*fresnel),variation);
    weight*=edgeFade(uv)*(1-smoothstep(.78*fx.w,fx.w,p.z));
    if(weight<.012)return float4(0,0,0,0);
    float3 start=p+n*(.055+.0012*p.z);
    float distanceAlong=.22+.011*p.z;
    float last=0;
    float front=0;
    float2 hitUV=uv;
    float confidence=0;
    [loop] for(int j=0;j<54;j++){
        float3 ray=start+r*distanceAlong;
        float2 q=screenAt(ray);
        if(ray.z<.2 || ray.z>=4000. || edgeFade(q)<=0 || distanceAlong>fx.z)break;
        float sceneZ=zAt(q);
        float gap=ray.z-sceneZ;
        if(gap<-.03)front=1;
        if(front>0 && gap>=0 && sceneZ>.1){
            float lo=last;
            float hi=distanceAlong;
            [loop] for(int k=0;k<8;k++){
                float md=.5*(lo+hi);
                float3 pm=start+md*r;
                if(pm.z>zAt(screenAt(pm)))hi=md; else lo=md;
            }
            float3 h=start+hi*r;
            hitUV=screenAt(h);
            float hitZ=zAt(hitUV);
            float thick=.065+min(1.3,.009*h.z);
            confidence=(1-smoothstep(.18,1.0,abs(h.z-hitZ)/thick))*edgeFade(hitUV);
            float2 probe=optics.zw*1.5;
            float dz=abs(zAt(hitUV+probe)-zAt(hitUV-probe));
            confidence*=1-smoothstep(.027,.11,dz/max(hitZ,.1));
            confidence*=1-smoothstep(.33*fx.z,fx.z,hi);
            confidence*=1-smoothstep(3900.,3999.,hitZ);
            float span=length(hitUV-uv);
            confidence*=smoothstep(.006,.024,span)*(1-smoothstep(.73,1.36,span));
            // Reject the top and bottom instrument areas as reflection sources.
            float2 corner=abs(hitUV-.5);
            confidence*=1-smoothstep(.19,.29,corner.x)*smoothstep(.10,.23,corner.y);
            break;
        }
        last=distanceAlong;
        distanceAlong=distanceAlong*1.192+.091;
    }
    if(confidence<.04)return float4(0,0,0,0);
    // A small spatial filter softens reflected detail. No frame history.
    float2 arm=tuning.xy*float2(2.0,3.0)*lerp(1,.42+3.4*rough*rough,variation);
    confidence*=throughSmoke(hitUV)*smokeAt((hitUV+uv)*.5);
    float3 reflected=tex2Dlod(scene,float4(hitUV,0,0)).rgb*.4;
    reflected+=.15*tex2Dlod(scene,float4(hitUV+float2(arm.x,0),0,0)).rgb;
    reflected+=.15*tex2Dlod(scene,float4(hitUV-float2(arm.x,0),0,0)).rgb;
    reflected+=.15*tex2Dlod(scene,float4(hitUV+float2(0,arm.y),0,0)).rgb;
    reflected+=.15*tex2Dlod(scene,float4(hitUV-float2(0,arm.y),0,0)).rgb;
    // Suppress very grazing rays that magnify depth noise.
    float angular=smoothstep(.035,.145,abs(dot(v,n)));
    float blend=confidence*weight*fx.y*angular;
    // Authoritative native reflection remains beneath this bounded layer.
    reflected=lerp(reflected, dot(reflected,Y).xxx, .22*rough*variation);
    return float4(reflected,min(.62,saturate(blend)));
}
#endif
float4 main(float2 uv:TEXCOORD0) : COLOR0 {
    float z=zAt(uv);
    if(!(z>.1 && z<fx.w))return float4(0,0,0,0);
    float3 p=viewPos(uv,z);
    float3 n=surfaceNormal(uv,p);
    float coverage=throughSmoke(uv)*maskInfo.w;
    // A depth step with no visible contrast is suspect under translucent
    // particles. Soften AO and SSR boundaries even in a thin mask.
    if(maskInfo.z>.5 && maskInfo.y>.5){
        float2 h=tuning.xy*float2(3,1);
        float e=abs(zAt(uv+h)-zAt(uv-h))/max(z,.2);
        float3 a=tex2Dlod(scene,float4(uv+h,0,0)).rgb;
        float3 b=tex2Dlod(scene,float4(uv-h,0,0)).rgb;
        coverage*=1-smoothstep(.025,.105,e)*(1-smoothstep(.018,.088,dot(abs(a-b),Y)));
    }
    if(coverage<.002)return 0;
    float shadow=0; float3 fill=0;
    if((fx.x>0 || (material.z>0 && camera.w>0)) && z<65){
        float radius=clamp(.39/(camera.y*z*tuning.y),4,28);
        float3 bounce;
        float ao=occlusion(uv,p,n,radius,bounce);
        float mask=edgeFade(uv)*(1-smoothstep(30,65,z));
        shadow=saturate(fx.x*ao*mask);
        if(camera.w>0 && material.z>0)shadow=saturate(shadow+sunContact(uv,p,n)*mask);
        float3 here=tex2Dlod(scene,float4(uv,0,0)).rgb;
        float shade=(1-smoothstep(.22,.70,dot(here,Y)))*mask*camera.w;
        float3 sky=float3(.009,.014,.021)*saturate(.56+.44*n.y);
        fill=min(.053,bounce*.019*material.y+sky*.7)*shade;
    }

    // A conservative corner mask leaves the instruments alone.
    float2 corners=abs(uv-.5);
    float hud=(1-hudOptions.x)*smoothstep(.22,.35,corners.x)*smoothstep(.15,.29,corners.y);
    float4 hit=0;
#ifdef TRACE
    float3 properties=tex2Dlod(reflectivity,float4(uv,0,0)).rgb;
    hit=reflection(uv,p,n,properties);
    #ifndef COMPACT
    // Additional diffuse relief on rough scenery. Stable scene derivatives
    // follow the texture and fade out at edges, in the distance and in smoke.
    float relief=properties.b*surfaceTune.z*camera.w*(1-smoothstep(18,51,z));
    [branch] if(relief>.065&&fx.y>0){
        float2 face=solar.xy-uv;
        float2 toward=solar.z>.5?face*rsqrt(.001+dot(face,face)):float2(-.53,-.85);
        float2 duv=tuning.xy*toward*2.35;
        float hi=dot(tex2Dlod(scene,float4(uv+duv,0,0)).rgb,Y);
        float lo=dot(tex2Dlod(scene,float4(uv-duv,0,0)).rgb,Y);
        float di=abs(zAt(uv+duv)-zAt(uv-duv))/max(.5,z);
        float edge=(1-smoothstep(.015,.052,di))*(1-smoothstep(.095,.285,abs(hi-lo)));
        float slope=clamp((lo-hi)*.48,-.060,.060)*edge*relief;
        float diffuse=saturate((hi+lo)*1.52);
        shadow+=max(-slope,0)*diffuse;
        fill+=float3(1,.982,.936)*max(slope,0)*diffuse;
    }
    #endif
#endif
    // Blend indirect light without replacing the resolved color image.
    float gray=dot(hit.rgb,Y);
    float3 reflectedTint=saturate(gray+(hit.rgb-gray)*1.115);
    float3 energy=reflectedTint*hit.a+fill;
    float a=hit.a+(1-hit.a)*shadow+max(fill.r,max(fill.g,fill.b));
    return float4(saturate(energy/max(a,.0001)),min(.32+hit.a*.68,a)*(1-hud)*coverage);
}
#endif
#elif !defined(EXTRACT) && !defined(SPREAD) && !defined(METER)
float4 main(float2 uv:TEXCOORD0) : COLOR0 {
    float3 c=readScene(uv);
    float y=dot(c,Y);
    float3 glow=0;
#ifndef LIGHT
    float2 p=tuning.xy;
    float3 a=readScene(uv+float2(p.x,0));
    float3 b=readScene(uv-float2(p.x,0));
    float3 d=readScene(uv+float2(0,p.y));
    float3 e=readScene(uv-float2(0,p.y));
    float detail=y-dot(.25*(a+b+d+e),Y);
    float contrast=abs(dot(a-b,Y))+abs(dot(d-e,Y));
    float sharp=clamp(detail*optics.x,-.015,.015)*(1-saturate(contrast*1.24));
#ifdef COMPOSE
    float2 h=float2(p.x*2.25,0),v=float2(0,p.y*2.25);
    float xp=dot(readScene(uv+h),Y),xm=dot(readScene(uv-h),Y);
    float yp=dot(readScene(uv+v),Y),ym=dot(readScene(uv-v),Y);
    float avg=.25*(xp+xm+yp+ym);
    // A narrow mid-scale contrast pass adds form to asphalt and walls.
    // High contrast edges and instrument panels receive no extra detail.
    float2 r=float2(6.0*p.x,4.3*p.y);
    float coarse=dot((readScene(uv+r)+readScene(uv-r)+readScene(uv+float2(-r.x,r.y))+readScene(uv+float2(r.x,-r.y)))*.25,Y);
    // A screen-space slope approximation. Limit the contribution from
    // isolated stripes and sharp edges so that decals stay legible.
    float2 sunOffset=solar.xy-uv;
    float2 toSource=sunOffset*rsqrt(.06+dot(sunOffset,sunOffset));
    float side=clamp(dot(float2(xm-xp,ym-yp),toSource)*.114,-.009,.009);
    float textureShading=clamp((avg-coarse)*.19+side*solar.z,-.021,.021);
    sharp+=material.x*textureShading*(1-smoothstep(.06,.27,contrast+abs(y-coarse)));
    sharp*=gradeMask(uv)*smoothstep(.02,.14,y)*(1-smoothstep(.83,.99,y));
#endif
    c=saturate(c+sharp);
    y=dot(c,Y);
    float2 arm=3.6*p;
#ifndef COMPOSE
    glow=.25*(glint(uv+arm)+glint(uv-arm)+glint(uv+float2(-arm.x,arm.y))+glint(uv+float2(arm.x,-arm.y)));
#endif
#endif
    float hi=max(c.r,max(c.g,c.b)),lo=min(c.r,min(c.g,c.b));
    float chroma=hi-lo;
    float mid=4*y*(1-y);
    float vivid=tuning.z*(1-saturate(chroma*1.38));
    float3 rgb=y+(c-y)*(1+vivid);
    // Lift dim paint and asphalt, taper smoothly at both ends.
    float lift=(.092-.049*y)*mid*tuning.w;
    float toe=.012*saturate(12*y)*(1-saturate(3.4*y));
    float target=y+lift-toe*tuning.w;
    float3 delta=rgb-y;
    float blue=saturate((c.b-c.r)*4.4)*saturate((c.b-c.g)*7.0);
#ifdef COMPOSE
    float protect=gradeMask(uv);
    float3 balance=float3(-.003,.001,.005)*(1-.67*saturate(1.8*chroma));
    delta+=mid*protect*(balance+blue*float3(-.006,.002,.006));
    target+=.117*(y-.39)*mid*protect;
    target-=.003*protect*smoothstep(.02,.18,y)*(1-smoothstep(.22,.47,y));
    target-=.007*smoothstep(.81,1,y)*protect;
    delta*=1-.024*protect*smoothstep(.12,.45,chroma);
#else
    delta+=mid*tuning.w*(float3(.018,.006,-.012)*saturate(2.8*y-.72)+blue*float3(-.060,.005,.042));
#endif
    // Reduce chroma at gamut boundaries, retaining bright decals.
    float top=max(delta.r,max(delta.g,delta.b));
    float bottom=-min(delta.r,min(delta.g,delta.b));
    float room=min((1-target)/max(top,.0001),target/max(bottom,.0001));
    rgb=target+delta*saturate(room);
    rgb+=glow*optics.y*(1-rgb)*float3(.98,.99,1);
#ifdef COMPOSE
    rgb=adaptLight(uv,opticsPass(uv,rgb));
#endif
    return float4(saturate(rgb),1);
}

#endif

#endif
