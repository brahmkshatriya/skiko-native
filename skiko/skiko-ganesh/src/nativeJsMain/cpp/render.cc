#include <ganesh/mtl/GrMtlTypes.h>

#include "ganesh/GrBackendSurface.h"
#include "ganesh/GrDirectContext.h"
#include "common.h"
#include "ganesh/gl/GrGLDirectContext.h"
#include "ganesh/gl/GrGLBackendSurface.h"
#ifdef SK_METAL
#include "ganesh/mtl/GrMtlBackendSurface.h"
#endif

SKIKO_EXPORT KNativePointer org_jetbrains_skiko_RenderTargetsKt_makeGLRenderTargetNative
    (KInt width, KInt height, KInt sampleCnt, KInt stencilBits, KInt fbId, KInt fbFormat) {
    GrGLFramebufferInfo glInfo = { static_cast<unsigned int>(fbId), static_cast<unsigned int>(fbFormat) };
    GrBackendRenderTarget obj = GrBackendRenderTargets::MakeGL(width, height, sampleCnt, stencilBits, glInfo);
    GrBackendRenderTarget* target = new GrBackendRenderTarget(obj);
    return reinterpret_cast<KNativePointer>(target);
}

extern "C" KNativePointer org_jetbrains_skia_DirectContext__1nMakeGL();

SKIKO_EXPORT KNativePointer org_jetbrains_skiko_RenderTargetsKt_makeGLContextNative() {
#if defined(__linux__) && !defined(__ANDROID__)
    return org_jetbrains_skia_DirectContext__1nMakeGL();
#else
    return reinterpret_cast<KNativePointer>(GrDirectContexts::MakeGL().release());
#endif
}

SKIKO_EXPORT KNativePointer org_jetbrains_skiko_RenderTargetsKt_makeMetalRenderTargetNative
    (KInt width, KInt height, KInt sampleCnt) {
#ifdef SK_METAL
    // TODO: create properly.
    GrMtlTextureInfo mtlInfo;
    GrBackendRenderTarget obj = GrBackendRenderTargets::MakeMtl(width, height, mtlInfo);
    GrBackendRenderTarget* instance = new GrBackendRenderTarget(obj);
    return reinterpret_cast<KNativePointer>(instance);
#else
    return 0;
#endif
}


SKIKO_EXPORT KNativePointer org_jetbrains_skiko_RenderTargetsKt_makeMetalContextNative
    () {
    TODO("implement org_jetbrains_skiko_RenderTargetsKt_makeMetalContextNative");
}

#if 0
SKIKO_EXPORT KNativePointer org_jetbrains_skiko_RenderTargetsKt_makeMetalContextNative
    () {
#ifdef SK_METAL
    void* device = nullptr;
    void* queue = nullptr;
    getMetalDeviceAndQueue(&device, &queue);
    return reinterpret_cast<KNativePointer>(GrDirectContext::MakeMetal(device, queue).release());
#else
    return 0;
#endif
}
#endif

