// Match only the reflection families in the supplied GRID 2008 pack.
typedef struct { U size,hash,cut,term,scale,write; } ReflectSig;
static const ReflectSig reflective[]={
 {265,0xc9ff8429u,194,0x80000000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_basic_cheap
 {295,0x5ace9ecau,194,0x80000000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_basic_cheap_glass
 {319,0xb893da5eu,299,0x80ff0000u,0x00000000u,0x80170800u}, // car_basic.cg.fp_dustSpecmapOcclusionReflective
 {365,0x3225433au,345,0x80ff0000u,0x00000000u,0x80170800u}, // car_basic.cg.fp_dustSpecmapOcclusionReflectiveNormal
 {396,0x745d1767u,363,0x80ff0000u,0x00000000u,0x80170800u}, // car_basic.cg.fp_dustSpecmapOcclusionReflectiveNormalEmisive
 {385,0x97ea76b9u,348,0x80ff0000u,0x00000000u,0x80170800u}, // car_basic.cg.fp_dustSpecmapOcclusionReflectiveNormalEmisive_Reflection
 {390,0xe16d6921u,370,0x80ff0000u,0x00000000u,0x80170800u}, // car_basic.cg.fp_dustSpecmapOcclusionReflectiveNormalScratches
 {407,0x8813aa1fu,326,0x80aa0000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_glass_headlights
 {411,0xaede97bfu,326,0x80aa0000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_glass_headlights_reflection
 {362,0xe738a303u,294,0x80000002u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_glass_windows
 {400,0x3f8cddf4u,323,0x80ff0000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_paintDustSpecmapOcclusionReflective
 {443,0x9b49b63au,366,0x80550000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_paintDustSpecmapOcclusionReflectiveNormal
 {468,0x72e49e94u,391,0x80550000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_paintDustSpecmapOcclusionReflectiveNormalScratches
 {497,0x10ffb416u,420,0x80550000u,0x00000000u,0x801f0800u}, // car_basic.cg.fp_paintDustSpecmapOcclusionReflectiveNormalScratchesGlow
 {266,0x774f0241u,246,0x80000002u,0x00000000u,0x80170800u}, // car_basic.cg.fp_reflective
 {301,0x3005f8e8u,262,0x80ff0002u,0x00000000u,0x801f0800u}, // character.cg.fp_body
 {345,0x306d6f77u,233,0x80000000u,0x00000000u,0x801f0800u}, // character.cg.fp_eye
 {329,0xbaef64cau,269,0x80ff0001u,0x00000000u,0x801f0800u}, // character.cg.fp_helm
 {381,0x4e6feed2u,243,0x80ff0001u,0x00000000u,0x801f0800u}, // character.cg.fp_skin
 {270,0x81dc19d8u,214,0x80ff0001u,0x00000000u,0x801f0800u}, // character.cg.fp_visor
 {333,0xc22e03b6u,309,0x80550003u,0x80ff0002u,0x80170800u}, // decal_reflective.cg.fp
 {213,0x16c29c34u,202,0x80550000u,0x00000000u,0x80170800u}, // interior.cg.fp
 {276,0x9124579eu,246,0x80ff0000u,0x00000000u,0x801f0800u}, // interior.cg.fp_di_nm_sp_oc_en_am
 {236,0x8966e7e9u,217,0x80ff0001u,0x00000000u,0x80170800u}, // interior.cg.fp_di_sp_em_en_am
 {168,0x43dca8fau,96,0x80ff0000u,0x00000000u,0x801f0800u}, // interior.cg.fp_sp_em_en
 {206,0xf3dc9959u,195,0x80000000u,0x00000000u,0x80170800u}, // interior.cg.fp_windscreen
 {220,0x434dfb80u,214,0x80ff0000u,0x00000000u,0x80170800u}, // motec.cg.fp
 {271,0xad86b62au,214,0x80550001u,0x00000000u,0x801f0800u}, // object_catseyes.cg.fp
 {278,0xa2f92355u,222,0x80000001u,0x00000000u,0x801f0800u}, // object_emissive_ao.cg.fp
 {284,0xc262e42eu,232,0x80ff0000u,0x00000000u,0x801f0800u}, // object_emissive_ao_xfade.cg.fp
 {286,0x4d30670bu,229,0x80550001u,0x00000000u,0x801f0800u}, // object_emissive_ripple.cg.fp
 {249,0xc53fbb44u,201,0x80550002u,0x00000000u,0x801f0800u}, // object_lod_xfade.cg.fp
 {243,0x02ec699au,191,0x80550001u,0x00000000u,0x801f0800u}, // object_simple.cg.fp
 {263,0x43cc6386u,211,0x80000001u,0x00000000u,0x801f0800u}, // object_simple_ao.cg.fp
 {269,0x0e97898du,221,0x80ff0000u,0x00000000u,0x801f0800u}, // object_simple_ao_xfade.cg.fp
 {292,0x1fd362f4u,240,0x80550001u,0x00000000u,0x801f0800u}, // object_simple_dxt5nm.cg.fp
 {312,0xd60e20a3u,260,0x80ff0000u,0x00000000u,0x801f0800u}, // object_simple_dxt5nm_ao.cg.fp
 {324,0xac2f7093u,276,0x80ff0000u,0x00000000u,0x801f0800u}, // object_simple_dxt5nm_ao_xfade.cg.fp
 {304,0xac2f8503u,256,0x80ff0001u,0x00000000u,0x801f0800u}, // object_simple_dxt5nm_xfade.cg.fp
 {262,0x06339f0du,206,0x80550001u,0x00000000u,0x801f0800u}, // object_simple_emissive_instanced.cg.fp
 {287,0x9a05a9acu,230,0x80550001u,0x00000000u,0x801f0800u}, // object_simple_night_emissive.cg.fp
 {331,0x47280524u,300,0x80ff0000u,0xa0000035u,0x801f0800u}, // track_surface_reflective.cg.fp
 {280,0x3a303666u,249,0x80000001u,0xa0000035u,0x801f0800u}, // track_surface_simple_reflective.cg.fp
 {222,0x7bfb3586u,188,0x80000002u,0xa000001au,0x801f0800u}, // water.cg.fp
};
