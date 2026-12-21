// Stage signatures only. Normal texture decode and final normalize stay native.
static const struct {U hash,words,at,reg,scalar;float factor;} normalPrograms[]={
 {0x88323fa7u,382,168,0x80210000u,0x80000000u,0.80f}, // track_surface.cg.fp
 {0xd60e20a3u,312,77,0x80210000u,0x80000000u,0.68f}, // object_simple_dxt5nm_ao_instanced.cg.fp
 {0x47280524u,331,168,0x80280000u,0x80ff0000u,0.80f}, // track_surface_reflective.cg.fp
 {0xac2f8503u,304,90,0x80280000u,0x80ff0000u,0.68f}, // object_simple_dxt5nm_xfade.cg.fp
 {0xac2f7093u,324,93,0x80280000u,0x80ff0000u,0.68f}, // object_simple_dxt5nm_ao_xfade.cg.fp
 {0x1fd362f4u,292,74,0x80210000u,0x80000000u,0.68f}, // object_simple_dxt5nm.cg.fp
};
