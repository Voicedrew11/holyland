// The exact float steps of VU1's arithmetic (vu1_*_maths.h, ripple_maths.h): each a product, sum or error term worked
// out as written, never fused with another (an FMA) nor reordered.
//
// Elsewhere `precise` keeps them so (VU_PRECISE). On macOS (PCR_MOLTENVK) SPIRV-Cross makes each `precise` operation a
// call to a helper it marks never to be inlined (spvFMul, spvFAdd, spvFSub: [[clang::optnone]]), and the placing of the
// vertices (scn_place_*.comp) and the native draws' vertex shaders spent most of their time in those calls: on an M1 a
// scene's GPU time 14.7 ms with them, 10.4 without. There each step's result is instead passed through VU_HIDE: its bits
// XORed with a zero the compiler cannot know (one a dispatch or a draw has at run time, VU_ZERO), so that Metal's fast
// maths can neither fuse it into the next step nor reorder the steps around it, at the cost of one integer XOR.
#ifndef VU_EXACT_H
#define VU_EXACT_H
#ifdef PCR_MOLTENVK
#ifdef PCR_STAGE_VERTEX
#extension GL_ARB_shader_draw_parameters : require
// (every native draw is one instance: scn_draw.cpp's and pcr_canvas.cpp's commands)
#define VU_ZERO (uint(gl_InstanceIndex) - uint(gl_BaseInstanceARB))
#else
// (every dispatch of them is one workgroup deep: scn_draw.cpp's place_vertices, pcr_plane_pass.cpp)
#define VU_ZERO (gl_NumWorkGroups.z - 1u)
#endif
#define VU_PRECISE
#define VU_HIDE(x) uintBitsToFloat(floatBitsToUint(x) ^ VU_ZERO)
#else
#define VU_PRECISE precise
#define VU_HIDE(x) (x)
#endif
#endif
