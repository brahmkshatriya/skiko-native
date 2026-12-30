#include "ganesh/GrDirectContext.h"
#include "ganesh/gl/GrGLInterface.h"
#include "common.h"
#include "ganesh/gl/GrGLDirectContext.h" // TODO: skia update: check if it's correct
#if defined(__linux__) && !defined(__ANDROID__)
#include <dlfcn.h>
#include "ganesh/gl/GrGLAssembleInterface.h"
#endif

#ifdef SK_METAL
#include "ganesh/mtl/GrMtlBackendContext.h"
#include "ganesh/mtl/GrMtlDirectContext.h"
#endif

#ifdef SK_DIRECT3D
#include "ganesh/d3d/GrD3DBackendContext.h"
#include "ganesh/d3d/GrD3DDirectContext.h"
#endif

#ifdef SK_VULKAN
#include "include/gpu/ganesh/vk/GrVkDirectContext.h"
#include "include/gpu/ganesh/vk/GrVkTypes.h"
#include "include/gpu/vk/VulkanBackendContext.h"
#include "include/gpu/vk/VulkanExtensions.h"
#include "include/gpu/vk/VulkanMemoryAllocator.h"
#include "VulkanMemoryAllocators.hh"
#endif // SK_VULKAN

#if defined(__linux__) && !defined(__ANDROID__)
namespace {
using SkikoEglGetCurrentContextFn = void* (*)();
using SkikoEglGetProcAddressFn = GrGLFuncPtr (*)(const char*);
using SkikoGlxGetCurrentContextFn = void* (*)();
using SkikoGlxGetProcAddressFn = GrGLFuncPtr (*)(const unsigned char*);

static GrGLFuncPtr skikoEglGetProc(void* ctx, const char* name) {
    auto fn = reinterpret_cast<SkikoEglGetProcAddressFn>(ctx);
    return fn ? fn(name) : nullptr;
}

static GrGLFuncPtr skikoGlxGetProc(void* ctx, const char* name) {
    auto fn = reinterpret_cast<SkikoGlxGetProcAddressFn>(ctx);
    return fn ? fn(reinterpret_cast<const unsigned char*>(name)) : nullptr;
}

static sk_sp<GrDirectContext> makeLinuxDynamicGLDirectContext() {
    if (void* egl = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL)) {
        auto getCtx = reinterpret_cast<SkikoEglGetCurrentContextFn>(dlsym(egl, "eglGetCurrentContext"));
        auto getProc = reinterpret_cast<SkikoEglGetProcAddressFn>(dlsym(egl, "eglGetProcAddress"));
        if (getCtx && getProc && getCtx() != nullptr) {
            sk_sp<const GrGLInterface> iface = GrGLMakeAssembledInterface(
                reinterpret_cast<void*>(getProc), skikoEglGetProc);
            if (iface) return GrDirectContexts::MakeGL(iface);
        }
    }
    void* glx = dlopen("libGLX.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!glx) glx = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (glx) {
        auto getCtx = reinterpret_cast<SkikoGlxGetCurrentContextFn>(dlsym(glx, "glXGetCurrentContext"));
        auto getProc = reinterpret_cast<SkikoGlxGetProcAddressFn>(dlsym(glx, "glXGetProcAddress"));
        if (!getProc) {
            getProc = reinterpret_cast<SkikoGlxGetProcAddressFn>(dlsym(glx, "glXGetProcAddressARB"));
        }
        if (getCtx && getProc && getCtx() != nullptr) {
            sk_sp<const GrGLInterface> iface = GrGLMakeAssembledInterface(
                reinterpret_cast<void*>(getProc), skikoGlxGetProc);
            if (iface) return GrDirectContexts::MakeGL(iface);
        }
    }
    return nullptr;
}
} // namespace

// libskia_static.a's GrGLMakeNativeInterface fallback references glXGetCurrentContext and
// glXGetProcAddress even when callers supply an explicit GrGLInterface via EGL/SDL. Provide
// hidden dlopen-backed trampolines so Linux native binaries can link -lOpenGL without pulling
// libGL.so.1 -> libGLX.so.0 -> libX11.so.6 into DT_NEEDED on Wayland-only systems.
extern "C" __attribute__((visibility("hidden"))) void* glXGetCurrentContext(void) {
    void* glx = dlopen("libGLX.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!glx) glx = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!glx) return nullptr;
    auto fn = reinterpret_cast<SkikoGlxGetCurrentContextFn>(dlsym(glx, "glXGetCurrentContext"));
    return fn ? fn() : nullptr;
}

extern "C" __attribute__((visibility("hidden"))) GrGLFuncPtr glXGetProcAddress(
    const unsigned char* procName
) {
    void* glx = dlopen("libGLX.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!glx) glx = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!glx) return nullptr;
    auto fn = reinterpret_cast<SkikoGlxGetProcAddressFn>(dlsym(glx, "glXGetProcAddress"));
    if (!fn) fn = reinterpret_cast<SkikoGlxGetProcAddressFn>(dlsym(glx, "glXGetProcAddressARB"));
    return fn ? fn(procName) : nullptr;
}
#endif

SKIKO_EXPORT KNativePointer org_jetbrains_skia_DirectContext__1nMakeGL
  () {
#if defined(__linux__) && !defined(__ANDROID__)
    return static_cast<KNativePointer>(makeLinuxDynamicGLDirectContext().release());
#else
    return static_cast<KNativePointer>(GrDirectContexts::MakeGL().release());
#endif
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_DirectContext__1nMakeGLWithInterface
  (KNativePointer ptr) {
    sk_sp<GrGLInterface> iface = sk_ref_sp(reinterpret_cast<GrGLInterface*>(ptr));
    return static_cast<KNativePointer>(GrDirectContexts::MakeGL(iface).release());
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_DirectContext__1nMakeMetal
  (KNativePointer devicePtr, KNativePointer queuePtr) {
#ifdef SK_METAL
    GrMtlBackendContext backendContext = {};
    GrMTLHandle device = reinterpret_cast<GrMTLHandle>((devicePtr));
    GrMTLHandle queue = reinterpret_cast<GrMTLHandle>((queuePtr));
    backendContext.fDevice.retain(device);
    backendContext.fQueue.retain(queue);
    sk_sp<GrDirectContext> instance = GrDirectContexts::MakeMetal(backendContext);
    return static_cast<KNativePointer>(instance.release());
#else
    return nullptr;
#endif // SK_METAL
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_DirectContext__1nMakeDirect3D
  (KNativePointer adapterPtr, KNativePointer devicePtr, KNativePointer queuePtr) {
#ifdef SK_DIRECT3D
    GrD3DBackendContext backendContext = {};
    IDXGIAdapter1* adapter = reinterpret_cast<IDXGIAdapter1*>(adapterPtr);
    ID3D12Device* device = reinterpret_cast<ID3D12Device*>(devicePtr);
    ID3D12CommandQueue* queue = reinterpret_cast<ID3D12CommandQueue*>(queuePtr);
    backendContext.fAdapter.retain(adapter);
    backendContext.fDevice.retain(device);
    backendContext.fQueue.retain(queue);
    sk_sp<GrDirectContext> instance = GrDirectContexts::MakeD3D(backendContext);
    return static_cast<KNativePointer>(instance.release());
#else // SK_DIRECT3D
    return nullptr;
#endif // SK_DIRECT3D
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_DirectContext__1nMakeVulkan
  (KNativePointer instancePtr, KNativePointer physicalDevicePtr, KNativePointer devicePtr,
   KNativePointer queuePtr, KInt graphicsQueueIndex,
   KNativePointer instanceProcAddr, KNativePointer deviceProcAddr, KInt apiVersion,
   KNativePointer /*allocatorPtr*/) {
#ifdef SK_VULKAN
    skgpu::VulkanBackendContext backendContext = {};
    backendContext.fInstance       = reinterpret_cast<VkInstance>      (instancePtr);
    backendContext.fPhysicalDevice = reinterpret_cast<VkPhysicalDevice>(physicalDevicePtr);
    backendContext.fDevice         = reinterpret_cast<VkDevice>        (devicePtr);
    backendContext.fQueue          = reinterpret_cast<VkQueue>         (queuePtr);
    backendContext.fGraphicsQueueIndex = static_cast<uint32_t>(graphicsQueueIndex);
    backendContext.fGetProc = [instanceProcAddr, deviceProcAddr](const char* name, VkInstance instance, VkDevice device) -> PFN_vkVoidFunction {
        if (device != VK_NULL_HANDLE)
            return reinterpret_cast<PFN_vkGetDeviceProcAddr>  (deviceProcAddr)  (device, name);
        return     reinterpret_cast<PFN_vkGetInstanceProcAddr>(instanceProcAddr)(instance, name);
    };
    backendContext.fMaxAPIVersion = static_cast<uint32_t>(apiVersion);

    skgpu::VulkanExtensions extensions;
    extensions.init(backendContext.fGetProc, backendContext.fInstance, backendContext.fPhysicalDevice,
                    0, nullptr, 0, nullptr);
    backendContext.fVkExtensions = &extensions;

    backendContext.fMemoryAllocator =
        skgpu::VulkanMemoryAllocators::Make(backendContext, skgpu::ThreadSafe::kYes);

    sk_sp<GrDirectContext> instance = GrDirectContexts::MakeVulkan(backendContext);
    return static_cast<KNativePointer>(instance.release());
#else
    return nullptr;
#endif // SK_VULKAN
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nFlushDefault
  (KNativePointer ptr) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>((ptr));
    context->flush(GrFlushInfo());
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nFlush
  (KNativePointer ptr, KNativePointer skSurfacePtr) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>(ptr);
    SkSurface* skSurface = reinterpret_cast<SkSurface*>(skSurfacePtr);
    context->flush(skSurface);
}

SKIKO_EXPORT KLong org_jetbrains_skia_DirectContext__1nGetResourceCacheLimit
  (KNativePointer ptr) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>(ptr);
    return (KLong) context->getResourceCacheLimit();
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nSetResourceCacheLimit
  (KNativePointer ptr, KLong maxResourceBytes) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>(ptr);
    context->setResourceCacheLimit((size_t) maxResourceBytes);
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nFreeGpuResources
  (KNativePointer ptr) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>(ptr);
    context->freeGpuResources();
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nPurgeUnlockedResources
  (KNativePointer ptr, KBoolean scratchResourcesOnly) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>(ptr);
    context->purgeUnlockedResources(
        scratchResourcesOnly ? GrPurgeResourceOptions::kScratchResourcesOnly
                             : GrPurgeResourceOptions::kAllResources);
}

GrSyncCpu grSyncCpuFromBool(bool syncCpu) {
    if (syncCpu) return GrSyncCpu::kYes;
    return GrSyncCpu::kNo;
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nFlushAndSubmit
  (KNativePointer ptr, KNativePointer skSurfacePtr, KBoolean syncCpu) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>(ptr);
    SkSurface* skSurface = reinterpret_cast<SkSurface*>(skSurfacePtr);
    context->flushAndSubmit(skSurface, grSyncCpuFromBool(syncCpu));
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nSubmit
  (KNativePointer ptr, KBoolean syncCpu) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>((ptr));
    context->submit(grSyncCpuFromBool(syncCpu));
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nReset
  (KNativePointer ptr, KInt flags) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>((ptr));
    context->resetContext((uint32_t) flags);
}

SKIKO_EXPORT void org_jetbrains_skia_DirectContext__1nAbandon
  (KNativePointer ptr, KInt flags) {
    GrDirectContext* context = reinterpret_cast<GrDirectContext*>((ptr));
    context->abandonContext();
}

