#include <atomic>
#pragma once
#include <atomic>

#include <atomic>
#include "render/render_api.h"
#include <atomic>
#include "render/vulkan/vulkan_include.h"
#include <atomic>

#include <atomic>
struct SDL_Window;
#include <atomic>

#include <atomic>
struct GPUTexture {
#include <atomic>
    VkImage Image = VK_NULL_HANDLE;
#include <atomic>
    VkImageView View = VK_NULL_HANDLE;
#include <atomic>
    VmaAllocation Allocation = VK_NULL_HANDLE;
#include <atomic>
    VkFormat Format = VK_FORMAT_UNDEFINED;
#include <atomic>
    uint32_t Width = 0;
#include <atomic>
    uint32_t Height = 0;
#include <atomic>
    uint32_t NumMips = 1;
#include <atomic>
    VkImageViewType ViewType = VK_IMAGE_VIEW_TYPE_2D;
#include <atomic>
    std::string Name;
#include <atomic>
    // Direct3D 12 (docs/backends.md): set instead of the Vulkan handles when the
#include <atomic>
    // D3D12 backend uploaded the texture. The descriptor values are
#include <atomic>
    // D3D12_CPU/GPU_DESCRIPTOR_HANDLE::ptr, kept as integers so this struct and
#include <atomic>
    // every file that holds a GPUTexture need no d3d12.h.
#include <atomic>
    void *D3D12Resource = nullptr;
#include <atomic>
    uint64_t D3D12SrvCpu = 0;
#include <atomic>
    uint64_t D3D12SrvGpu = 0;
#include <atomic>
};
#include <atomic>

#include <atomic>
struct GPUBuffer {
#include <atomic>
    VkBuffer Buffer = VK_NULL_HANDLE;
#include <atomic>
    VmaAllocation Allocation = VK_NULL_HANDLE;
#include <atomic>
    void *pMapped = nullptr;
#include <atomic>
    VkDeviceSize Size = 0;
#include <atomic>
};
#include <atomic>

#include <atomic>
// Sub-allocation from the per-frame host visible ring buffer (dynamic vertex,
#include <atomic>
// index and uniform data). Valid until the frame is presented.
#include <atomic>
struct TransientAllocation {
#include <atomic>
    VkBuffer Buffer = VK_NULL_HANDLE;
#include <atomic>
    VkDeviceSize Offset = 0;
#include <atomic>
    void *pData = nullptr;
#include <atomic>
};
#include <atomic>

#include <atomic>
// Offscreen render target: color (sampled after the pass) + optional depth
#include <atomic>
// (sampled after the pass through a depth only view). The render passes of
#include <atomic>
// render targets in the main formats are compatible with the main render
#include <atomic>
// pass, so the same pipelines can be used.
#include <atomic>
struct RenderTarget {
#include <atomic>
    GPUTexture Color;
#include <atomic>
    GPUTexture Depth;                               // View: depth aspect, sampled
#include <atomic>
    VkImageView DepthAttachmentView = VK_NULL_HANDLE; // Depth (+ stencil) aspect
#include <atomic>
    VkFramebuffer Framebuffer = VK_NULL_HANDLE;
#include <atomic>
    uint32_t Width = 0;
#include <atomic>
    uint32_t Height = 0;
#include <atomic>
    bool bHasDepth = false;
#include <atomic>
    bool bInitialized = false; // Contents defined (a pass can load them)
#include <atomic>
    // Cube targets: one attachment view / framebuffer per face (Color.View
#include <atomic>
    // is the cube view), the depth buffer is shared by the faces.
#include <atomic>
    uint32_t NumLayers = 1;
#include <atomic>
    uint32_t InitializedLayers = 0; // Bit mask
#include <atomic>
    VkImageView LayerViews[6] = {};
#include <atomic>
    VkFramebuffer LayerFramebuffers[6] = {};
#include <atomic>
};
#include <atomic>

#include <atomic>
enum class eBlendMode : uint8_t {
#include <atomic>
    BM_Opaque = 0,
#include <atomic>
    BM_Alpha,
#include <atomic>
    BM_PremultipliedAlpha,
#include <atomic>
    BM_Additive,
#include <atomic>
};
#include <atomic>

#include <atomic>
enum class eCullMode : uint8_t {
#include <atomic>
    CM_None = 0,
#include <atomic>
    CM_Back,
#include <atomic>
    CM_Front,
#include <atomic>
};
#include <atomic>

#include <atomic>
struct VertexAttributeDesc {
#include <atomic>
    uint32_t Location;
#include <atomic>
    uint32_t Binding;
#include <atomic>
    VkFormat Format;
#include <atomic>
    uint32_t Offset;
#include <atomic>
};
#include <atomic>

#include <atomic>
// Stencil use of a pipeline (flash masks: ClipDepth layers).
#include <atomic>
enum class eStencilMode : uint8_t {
#include <atomic>
    SM_None = 0,
#include <atomic>
    SM_Increment, // mask shape: stencil + 1, no colour
#include <atomic>
    SM_Decrement, // mask shape removed: stencil - 1, no colour
#include <atomic>
    SM_TestEqual, // masked content: stencil == reference
#include <atomic>
    SM_Count
#include <atomic>
};
#include <atomic>

#include <atomic>
struct PipelineDesc {
#include <atomic>
    const uint32_t *pVertexSPIRV = nullptr;
#include <atomic>
    size_t VertexSPIRVSize = 0; // in bytes
#include <atomic>
    const uint32_t *pFragmentSPIRV = nullptr;
#include <atomic>
    size_t FragmentSPIRVSize = 0; // in bytes
#include <atomic>

#include <atomic>
    std::vector<VertexAttributeDesc> Attributes;
#include <atomic>
    std::vector<uint32_t> BindingStrides;
#include <atomic>
    VkPrimitiveTopology Topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
#include <atomic>

#include <atomic>
    eBlendMode Blend = eBlendMode::BM_Opaque;
#include <atomic>
    eCullMode Cull = eCullMode::CM_None;
#include <atomic>
    bool bDepthTest = false;
#include <atomic>
    bool bDepthWrite = false;
#include <atomic>
    bool bFrontFaceCW = false;
#include <atomic>
    eStencilMode Stencil = eStencilMode::SM_None; // reference: dynamic state
#include <atomic>
    VkPipelineLayout Layout = VK_NULL_HANDLE;
#include <atomic>
    VkRenderPass RenderPass = VK_NULL_HANDLE; // Main render pass if null
#include <atomic>
};
#include <atomic>

#include <atomic>
enum class eSamplerFilter : uint8_t { SF_Linear = 0, SF_Point };
#include <atomic>
enum class eSamplerAddress : uint8_t { SA_Clamp = 0, SA_Wrap, SA_Mirror };
#include <atomic>

#include <atomic>
class RenderDevice {
#include <atomic>
public:
#include <atomic>
    static constexpr uint32_t kFramesInFlight = 2;
#include <atomic>
    static constexpr uint32_t kMaxTexturesPerSet = 4;
#include <atomic>
    static constexpr uint32_t kPushConstantsSize = 128;
#include <atomic>

#include <atomic>
    inline VkDevice getDevice() const { return device; }
#include <atomic>
    // Every caller that records into the frame's command buffer fetches it
#include <atomic>
    // here, so the fetch counts as a "touch": EdenRenderer skips re-binding
#include <atomic>
    // the pipeline / vertex + index buffers / push constants of consecutive
#include <atomic>
    // draws only while no one else has touched the buffer since its last draw
#include <atomic>
    // (anything else may have bound its own state in between).
#include <atomic>
    inline VkCommandBuffer getCommandBuffer() const {
#include <atomic>
        flushPendingRecords();
#include <atomic>
        ++commandTouches;
#include <atomic>
        return frames[frameIndex].CommandBuffer;
#include <atomic>
    }
#include <atomic>
    // A deferred recorder (EdenRenderer's parallel recording) registers here
#include <atomic>
    // while it holds draws that must reach the frame's command buffer before
#include <atomic>
    // anything else does: every fetch of the buffer and every device-side
#include <atomic>
    // recording call (render target begin / end / clear, timestamps, the main
#include <atomic>
    // pass, the frame end) flushes it first, so the command order is exactly
#include <atomic>
    // the order of the calls. The hook is dropped before it runs.
#include <atomic>
    struct PendingRecordHook {
#include <atomic>
        virtual void flushPendingRecords() = 0;
#include <atomic>

#include <atomic>
    protected:
#include <atomic>
        ~PendingRecordHook() = default;
#include <atomic>
    };
#include <atomic>
    inline void setPendingRecordHook( PendingRecordHook *pHook ) { pPendingRecordHook = pHook; }
#include <atomic>
    inline void flushPendingRecords() const {
#include <atomic>
        if ( pPendingRecordHook != nullptr ) {
#include <atomic>
            PendingRecordHook *pHook = pPendingRecordHook;
#include <atomic>
            pPendingRecordHook = nullptr;
#include <atomic>
            pHook->flushPendingRecords();
#include <atomic>
        }
#include <atomic>
    }
#include <atomic>
    // The offscreen render target pass being recorded (secondary command
#include <atomic>
    // buffers inherit it).
#include <atomic>
    inline bool isInRenderTarget() const { return pCurrentTarget != nullptr; }
#include <atomic>
    inline VkRenderPass getActiveRenderPass() const { return activeRenderPass; }
#include <atomic>
    VkFramebuffer getCurrentFramebuffer() const;
#include <atomic>
    uint32_t getCurrentTargetWidth() const;
#include <atomic>
    uint32_t getCurrentTargetHeight() const;
#include <atomic>
    inline uint32_t getGraphicsQueueFamily() const { return graphicsQueueFamily; }
#include <atomic>
    // Ends the current render target pass and begins it again with LOAD ops
#include <atomic>
    // (same target and layer, the pass barrier in between). bSecondary: the
#include <atomic>
    // new pass takes its contents from secondary command buffers
#include <atomic>
    // (vkCmdExecuteCommands only); otherwise it is inline again, with the
#include <atomic>
    // viewport and scissor that were in effect re-set.
#include <atomic>
    void restartRenderTarget( bool bSecondary );
#include <atomic>
    // The dynamic viewport / scissor in effect in the frame's command buffer.
#include <atomic>
    // Everything that changes them goes through here, so a deferred recorder's
#include <atomic>
    // secondary command buffers (which inherit no dynamic state) start from
#include <atomic>
    // exactly what an inline draw would have used.
#include <atomic>
    void setViewport( const VkViewport &viewport );
#include <atomic>
    void setScissor( const VkRect2D &scissor );
#include <atomic>
    inline const VkViewport &getCurrentViewport() const { return currentViewport; }
#include <atomic>
    inline const VkRect2D &getCurrentScissor() const { return currentScissor; }
#include <atomic>
    // The same buffer without the touch (EdenRenderer's own draws).
#include <atomic>
    inline VkCommandBuffer peekCommandBuffer() const { return frames[frameIndex].CommandBuffer; }
#include <atomic>
    inline uint64_t getCommandTouches() const { return commandTouches; }
#include <atomic>
    inline uint32_t getBackbufferWidth() const { return swapchainExtent.width; }
#include <atomic>
    inline uint32_t getBackbufferHeight() const { return swapchainExtent.height; }
#include <atomic>
    inline VkRenderPass getMainRenderPass() const { return mainRenderPass; }
#include <atomic>
    inline VkPipelineLayout getDefaultPipelineLayout() const {
#include <atomic>
        return defaultPipelineLayout;
#include <atomic>
    }
#include <atomic>
    inline bool supportsBC() const { return bSupportsBC; }
#include <atomic>
    // Features required by the SPIR-V produced from the original D3D9 shaders
#include <atomic>
    // (.sob -> DXVK DXSO): runtime descriptor arrays, demote, clip distances.
#include <atomic>
    inline bool supportsDxsoShaders() const { return bSupportsDxso; }
#include <atomic>
    // Ray tracing: the device has the whole extension chain
#include <atomic>
    // (VK_KHR_acceleration_structure + VK_KHR_ray_query and what they need),
#include <atomic>
    // so acceleration structures can be built and ray queries run. Nothing
#include <atomic>
    // renders with it yet, see docs/re/ray_tracing.md.
#include <atomic>
    inline bool supportsRayTracing() const { return bSupportsRayTracing; }
#include <atomic>
    // The device was created with the extensions / features Intel XeSS asked for.
#include <atomic>
    inline bool isXessReady() const { return bXessReady; }
#include <atomic>
    // The instance / device were created with the extensions NVIDIA NGX (DLSS) asked for.
#include <atomic>
    inline bool isDlssReady() const { return bDlssReady; }
#include <atomic>
    inline VkInstance getInstance() const { return instance; }
#include <atomic>
    // Options > Advanced: whether the extensions were requested at all. The
#include <atomic>
    // device is created once, so this must be set before create().
#include <atomic>
    void setRayTracingEnabled( bool bEnable ) { bWantRayTracing = bEnable; }
#include <atomic>
    inline bool wantsRayTracing() const { return bWantRayTracing; }
#include <atomic>
    inline uint32_t getFrameSlot() const { return frameIndex; }
#include <atomic>
    inline VkDeviceSize getUniformBufferAlignment() const { return uniformBufferAlignment; }
#include <atomic>
    inline uint64_t getFrameNumber() const { return frameNumber; }
#include <atomic>
    inline const char *getDeviceName() const { return deviceName.c_str(); }
#include <atomic>

#include <atomic>
public:
#include <atomic>
    RenderDevice();
#include <atomic>
    ~RenderDevice();
#include <atomic>

#include <atomic>
    bool create( SDL_Window *pWindow, bool bVSync, bool bValidation );
#include <atomic>
    void destroy();
#include <atomic>
    void waitIdle();
#include <atomic>

#include <atomic>
    // Frame flow. beginFrame returns false if the swapchain is not ready
#include <atomic>
    // (e.g. minimized window).
#include <atomic>
    // beginFrame opens the command buffer; the main (swapchain) render pass
#include <atomic>
    // starts with beginMainPass (or at endFrame). Offscreen render targets
#include <atomic>
    // are drawn in between.
#include <atomic>
    bool beginFrame( const ColorRGBA &clearColor );
#include <atomic>
    void beginMainPass();
#include <atomic>
    void endFrame();
#include <atomic>
    inline bool isInMainPass() const { return bInMainPass; }
#include <atomic>

#include <atomic>
    // Offscreen render targets (colorFormat VK_FORMAT_UNDEFINED: swapchain
#include <atomic>
    // format).
#include <atomic>
    RenderTarget *createRenderTarget( uint32_t width, uint32_t height, VkFormat colorFormat, bool bDepth,
#include <atomic>
                                      const char *pName );
#include <atomic>
    RenderTarget *createCubeRenderTarget( uint32_t size, bool bDepth, const char *pName );
#include <atomic>
    void destroyRenderTarget( RenderTarget *pTarget );
#include <atomic>
    void beginRenderTarget( RenderTarget *pTarget, bool bClear, const ColorRGBA &clearColor = ColorRGBA(),
#include <atomic>
                            uint32_t layer = 0 );
#include <atomic>
    void endRenderTarget();
#include <atomic>
    // Clears the depth of the render target being drawn (inside its pass).
#include <atomic>
    void clearRenderTargetDepth();
#include <atomic>
    // Copies a region of a render target depth (D32_SFLOAT) to a host
#include <atomic>
    // visible buffer (outside render passes; read it once the frame slot
#include <atomic>
    // fence has been waited, i.e. kFramesInFlight frames later).
#include <atomic>
    bool copyRenderTargetDepth( RenderTarget *pTarget, int32_t x, int32_t y, uint32_t width, uint32_t height,
#include <atomic>
                                GPUBuffer *pDestination );
#include <atomic>
    // Same for the colour attachment (4 bytes per texel formats: R32F, RGBA8).
#include <atomic>
    bool copyRenderTargetColor( RenderTarget *pTarget, int32_t x, int32_t y, uint32_t width, uint32_t height,
#include <atomic>
                                GPUBuffer *pDestination );
#include <atomic>
    // Image -> image copy recorded into the frame's command buffer (no host
#include <atomic>
    // readback): numLayers mip-0 subresources starting at baseLayer, same size
#include <atomic>
    // and format. Both images must have been rendered to (or sampled) once:
#include <atomic>
    // the layouts are expected in SHADER_READ_ONLY_OPTIMAL, the state a
#include <atomic>
    // target is left in by endRenderTarget. Used to move the environment cube
#include <atomic>
    // faces from their scratch target to the sampled one, so a car drawn into
#include <atomic>
    // the cube never samples an image that is also the pass's render target.
#include <atomic>
    bool copyTexture( GPUTexture *pSource, GPUTexture *pDestination, uint32_t numLayers = 1, uint32_t baseLayer = 0 );
#include <atomic>
    // Render pass of the pass being recorded (pipelines are created for it).
#include <atomic>
    inline VkRenderPass getCurrentRenderPass() const { return currentRenderPass; }
#include <atomic>
    // A render pass identity that survives a run (the pipeline manifest): kMainPassKey for the swapchain pass, else the
#include <atomic>
    // target pass key (formats + clear). False for an unknown handle. getRenderPassForKey creates a target pass on demand
#include <atomic>
    // (main thread only).
#include <atomic>
    static constexpr uint64_t kMainPassKey = ~0ull;
#include <atomic>
    bool getRenderPassKey( VkRenderPass pass, uint64_t &outKey ) const;
#include <atomic>
    VkRenderPass getRenderPassForKey( uint64_t key );
#include <atomic>
    inline VkFormat getSwapchainFormat() const { return swapchainFormat; }
#include <atomic>
    void requestSwapchainRecreation() { bSwapchainDirty = true; }
#include <atomic>
    // Options > Video: VSync changes the present mode, so the swapchain is rebuilt.
#include <atomic>
    void setVSync( bool bEnable ) {
#include <atomic>
        if ( bVSync != bEnable ) {
#include <atomic>
            bVSync = bEnable;
#include <atomic>
            bSwapchainDirty = true;
#include <atomic>
        }
#include <atomic>
    }
#include <atomic>
    SDL_Window *getWindow() const { return pWindow; }
#include <atomic>
    // Options > Video, texture filtering: anisotropy of the linear samplers
#include <atomic>
    // (1 = off). Samplers made before keep their handles; getSampler() hands
#include <atomic>
    // out the new ones, callers that cached a handle must ask again.
#include <atomic>
    void setMaxAnisotropy( uint32_t level ) {
#include <atomic>
        maxAnisotropy = level < 1 ? 1 : ( level > deviceMaxAnisotropy ? deviceMaxAnisotropy : level );
#include <atomic>
    }
#include <atomic>
    uint32_t getMaxAnisotropy() const { return maxAnisotropy; }
#include <atomic>

#include <atomic>
    // Resources
#include <atomic>
    GPUTexture *createTexture2D( uint32_t width,
#include <atomic>
                                 uint32_t height,
#include <atomic>
                                 uint32_t numMips,
#include <atomic>
                                 VkFormat format,
#include <atomic>
                                 const void *const *ppMipData,
#include <atomic>
                                 const uint32_t *pMipSizes,
#include <atomic>
                                 const char *pName );
#include <atomic>
    // Generic texture (2D, cube: 6 layers, 3D). ppData/pSizes: numLayers x
#include <atomic>
    // numMips entries, layer major (one entry per mip for volumes).
#include <atomic>
    GPUTexture *createTexture( VkImageViewType viewType,
#include <atomic>
                               uint32_t width,
#include <atomic>
                               uint32_t height,
#include <atomic>
                               uint32_t depth,
#include <atomic>
                               uint32_t numLayers,
#include <atomic>
                               uint32_t numMips,
#include <atomic>
                               VkFormat format,
#include <atomic>
                               const void *const *ppData,
#include <atomic>
                               const uint32_t *pSizes,
#include <atomic>
                               const char *pName );
#include <atomic>
    void destroyTexture( GPUTexture *pTexture );
#include <atomic>
    inline VkRenderPass getRenderPass() const { return mainRenderPass; }
#include <atomic>
    inline VkPipelineCache getPipelineCache() const { return pipelineCache; }
#include <atomic>
    // No usable <userdata>/pipeline_cache.bin: the first start, or a new driver.
#include <atomic>
    inline bool isPipelineCacheNew() const { return bPipelineCacheNew; }
#include <atomic>
    inline VkPhysicalDevice getPhysicalDevice() const { return physicalDevice; }
#include <atomic>

#include <atomic>
    GPUBuffer *createBuffer( VkDeviceSize size,
#include <atomic>
                             VkBufferUsageFlags usage,
#include <atomic>
                             const void *pInitialData );
#include <atomic>
    void destroyBuffer( GPUBuffer *pBuffer );
#include <atomic>

#include <atomic>
    // Ray tracing (valid when supportsRayTracing()). Acceleration structures
#include <atomic>
    // and their inputs are referenced by device address rather than bound, so
#include <atomic>
    // those buffers need VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, and VMA
#include <atomic>
    // refuses that usage unless the allocator was created with the buffer
#include <atomic>
    // device address flag.
#include <atomic>
    VkDeviceAddress getBufferDeviceAddress( GPUBuffer *pBuffer );
#include <atomic>
    // Device local buffer without host mapping (acceleration structure storage,
#include <atomic>
    // scratch space).
#include <atomic>
    GPUBuffer *createDeviceBuffer( VkDeviceSize size, VkBufferUsageFlags usage );
#include <atomic>
    // Host visible buffer meant to be read back (createBuffer is write only).
#include <atomic>
    GPUBuffer *createReadbackBuffer( VkDeviceSize size, VkBufferUsageFlags usage );
#include <atomic>
    // Host visible buffer memory (createBuffer / createReadbackBuffer).
#include <atomic>
    void writeBuffer( GPUBuffer *pBuffer, const void *pSource, VkDeviceSize size );
#include <atomic>
    void readBuffer( GPUBuffer *pBuffer, void *pDestination, VkDeviceSize size );
#include <atomic>
    // Makes the GPU writes to a readback buffer visible to pMapped (non-coherent memory).
#include <atomic>
    void invalidateBuffer( GPUBuffer *pBuffer );
#include <atomic>
    // Records 'record' into a one time command buffer and waits for it (asset
#include <atomic>
    // uploads, acceleration structure builds: call it outside a frame).
#include <atomic>
    void executeImmediate( const std::function<void( VkCommandBuffer )> &record );
#include <atomic>
    // Texture uploads and host waits since the last call (the [hitch] line and
#include <atomic>
    // the [perf] upload line): what a streaming frame spent on the GPU side of
#include <atomic>
    // its loads.
#include <atomic>
    struct UploadStats {
#include <atomic>
        uint32_t Textures = 0;
#include <atomic>
        uint64_t Bytes = 0;
#include <atomic>
        uint32_t Submits = 0;     // batches (or, -syncuploads, textures) submitted
#include <atomic>
        uint32_t Waits = 0;       // host waits on an immediate fence
#include <atomic>
        double WaitMs = 0.0;
#include <atomic>
    };
#include <atomic>
    UploadStats takeUploadStats();
#include <atomic>
    // Writes the VkPipelineCache to <userdata>/pipeline_cache.bin (done at
#include <atomic>
    // destroy; loaded back at device creation).
#include <atomic>
    void savePipelineCache();
#include <atomic>
    // minAccelerationStructureScratchOffsetAlignment of the device.
#include <atomic>
    inline VkDeviceSize getAccelScratchAlignment() const { return accelScratchAlignment; }
#include <atomic>

#include <atomic>
    // The frame's transient ring itself, for meshes whose streams live in it
#include <atomic>
    // (EdenWorld's impostor batches: EdenMesh points at GPUBuffers).
#include <atomic>
    inline GPUBuffer *getTransientBuffer() { return &frames[frameIndex].TransientBuffer; }
#include <atomic>
    TransientAllocation allocateTransient( VkDeviceSize size,
#include <atomic>
                                           VkDeviceSize alignment = 16 );
#include <atomic>

#include <atomic>
    VkSampler getSampler( eSamplerFilter filter, eSamplerAddress address ) {
#include <atomic>
        return getSampler( filter, address, address );
#include <atomic>
    }
#include <atomic>
    VkSampler getSampler( eSamplerFilter filter, eSamplerAddress addressU, eSamplerAddress addressV );
#include <atomic>

#include <atomic>
    // Default pipeline layout: set 0 = kMaxTexturesPerSet combined image
#include <atomic>
    // samplers (fragment), push constants = kPushConstantsSize bytes.
#include <atomic>
    VkDescriptorSet allocateTextureSet( GPUTexture *const *ppTextures,
#include <atomic>
                                        uint32_t numTextures,
#include <atomic>
                                        VkSampler sampler );
#include <atomic>

#include <atomic>
    VkPipeline createPipeline( const PipelineDesc &desc );
#include <atomic>
    void destroyPipeline( VkPipeline pipeline );
#include <atomic>
    // A pipeline made by createPipeline with the default (main) render pass, for the pass being recorded now: the
#include <atomic>
    // pipeline itself in the swapchain pass, else a variant built for the current target pass and cached (the 2D / Flash
#include <atomic>
    // pipelines draw the HUD gauge textures into depth-less targets - VUID-vkCmdDraw-renderPass-02684).
#include <atomic>
    VkPipeline getPipelineForCurrentPass( VkPipeline base );
#include <atomic>
    // Names an image for the validation layer's messages (debug utils; only when the layer is on).
#include <atomic>
    void setImageName( VkImage image, const char *pName );
#include <atomic>
    // A new colour render target starts defined: black, in SHADER_READ_ONLY_OPTIMAL (the layout its passes leave it in).
#include <atomic>
    // Targets are sampled before their first pass wrote them (the cloud history, the car environment scratch cube's
#include <atomic>
    // other faces): that read was of an UNDEFINED layout (VUID-vkCmdDraw-None-09600). Recorded in the upload batch.
#include <atomic>
    void clearNewColorImage( VkImage image, uint32_t numLayers );
#include <atomic>

#include <atomic>
    // Screenshot of the last presented frame (debug / automated tests). The
#include <atomic>
    // capture carries the burnt-in build stamp (source/debug/build_stamp.h)
#include <atomic>
    // unless bBuildStamp is false - the photo camera saves clean photos.
#include <atomic>
    bool saveScreenshot( const char *pPath );
#include <atomic>
    void requestScreenshot( const char *pPath, bool bBuildStamp = true ) {
#include <atomic>
        pendingScreenshot = pPath;
#include <atomic>
        pendingScreenshotStamp = bBuildStamp;
#include <atomic>
    }
#include <atomic>

#include <atomic>
    // A lost Vulkan device (VK_ERROR_DEVICE_LOST: the driver reset the GPU
#include <atomic>
    // after a hang or a timeout) can never present again. Set once, reported
#include <atomic>
    // once - the game loop leaves on it (source/tdu_instance.cpp) instead of
#include <atomic>
    // spinning on failing presents with the window frozen on the last image.
#include <atomic>
    inline bool hasDeviceLost() const { return bDeviceLost; }
#include <atomic>

#include <atomic>
    // VMA's device memory usage, summed over the heaps (perf logging: a device
#include <atomic>
    // lost after a long drive is often the driver running out of memory).
#include <atomic>
    void getMemoryUsage( uint64_t &usedBytes, uint64_t &budgetBytes ) const;
#include <atomic>
    // The most dynamic data one frame has taken so far (allocateTransient).
#include <atomic>
    uint64_t getTransientPeak() const { return transientPeak; }
#include <atomic>

#include <atomic>
    // GPU pass timing (-loggputimes): a timestamp pair per named pass,
#include <atomic>
    // recorded in the frame's command buffer and read back when the frame
#include <atomic>
    // slot is reused - its fence has been waited by then, so the results are
#include <atomic>
    // ready with no host stall (the -lumalog trick). The averages print as a
#include <atomic>
    // [perf] gpu: line every 120 frames, next to the CPU [perf] scene line.
#include <atomic>
    // vkCmdWriteTimestamp is not allowed inside a render pass, so beginGpuPass
#include <atomic>
    // must be called outside one: right before the pass's beginRenderTarget.
#include <atomic>
    void beginGpuPass( const char *pName );
#include <atomic>
    void endGpuPass();
#include <atomic>

#include <atomic>
private:
#include <atomic>
    struct FrameData {
#include <atomic>
        VkCommandPool CommandPool = VK_NULL_HANDLE;
#include <atomic>
        VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
#include <atomic>
        VkSemaphore ImageAvailable = VK_NULL_HANDLE;
#include <atomic>
        VkFence Fence = VK_NULL_HANDLE;
#include <atomic>
        VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;
#include <atomic>
        GPUBuffer TransientBuffer;
#include <atomic>
        VkDeviceSize TransientOffset = 0;
#include <atomic>
        // Overflow log cap (see allocateTransient): a flooded frame once
#include <atomic>
        // measured 400k+ failing allocations - logging each was 2.6 GB of log
#include <atomic>
        // per minute, which read as a hang. The count still lands in the last
#include <atomic>
        // line of the frame.
#include <atomic>
        uint32_t TransientOverflows = 0;
#include <atomic>
        VkDeviceSize TransientMissing = 0; // bytes that did not fit
#include <atomic>
        std::vector<GPUTexture *> PendingTextureDeletes;
#include <atomic>
        std::vector<GPUBuffer *> PendingBufferDeletes;
#include <atomic>
        // The queues of the PREVIOUS recycle of this slot: a destroy queued
#include <atomic>
        // while frame N used this slot is flushed when slot N+2*kFramesInFlight
#include <atomic>
        // begins, not N+kFramesInFlight. One recycle only retires frame N's own
#include <atomic>
        // fence and resets this slot's descriptor pools - the eden renderers'
#include <atomic>
        // sets of that same frame N live in pools that reset later still (at
#include <atomic>
        // the next scene begin), and destroying a view/buffer they hold is the
#include <atomic>
        // use-after-destroy the validation layers caught (graffiti textures,
#include <atomic>
        // then device lost on long sessions).
#include <atomic>
        std::vector<GPUTexture *> PendingTextureDeletesOld;
#include <atomic>
        std::vector<GPUBuffer *> PendingBufferDeletesOld;
#include <atomic>
        // -lumalog: rows of the presented image (diagnostics).
#include <atomic>
        GPUBuffer *pLumaProbe = nullptr;
#include <atomic>
        uint64_t LumaFrame = 0;
#include <atomic>
        bool bLumaPending = false;
#include <atomic>
    };
#include <atomic>

#include <atomic>
    SDL_Window *pWindow;
#include <atomic>
    VkInstance instance;
#include <atomic>
    VkDebugUtilsMessengerEXT debugMessenger;
#include <atomic>
    VkSurfaceKHR surface;
#include <atomic>
    VkPhysicalDevice physicalDevice;
#include <atomic>
    VkDevice device;
#include <atomic>
    VkQueue graphicsQueue;
#include <atomic>
    uint32_t graphicsQueueFamily;
#include <atomic>
    VmaAllocator allocator;
#include <atomic>
    std::string deviceName;
#include <atomic>

#include <atomic>
    VkSwapchainKHR swapchain;
#include <atomic>
    VkFormat swapchainFormat;
#include <atomic>
    VkExtent2D swapchainExtent;
#include <atomic>
    std::vector<VkImage> swapchainImages;
#include <atomic>
    std::vector<VkImageView> swapchainViews;
#include <atomic>
    std::vector<VkFramebuffer> framebuffers;
#include <atomic>
    std::vector<VkSemaphore> renderFinishedSemaphores;
#include <atomic>
    GPUTexture depthTexture;
#include <atomic>
    VkRenderPass mainRenderPass;
#include <atomic>
    bool bVSync;
#include <atomic>
    uint32_t maxAnisotropy = 1;
#include <atomic>
    bool enabledAnisotropy = false;
#include <atomic>
    uint32_t deviceMaxAnisotropy = 1;
#include <atomic>
    bool bSwapchainDirty;
#include <atomic>
    bool bDeviceLost = false;
#include <atomic>
    bool bSupportsBC;
#include <atomic>
    bool bSupportsDxso = false;
#include <atomic>
    bool bSupportsRayTracing = false;
#include <atomic>
    bool bXessReady = false;
#include <atomic>
    bool bDlssReady = false;
#include <atomic>
    bool bDlssInstance = false;
#include <atomic>
    bool bWantRayTracing = true;
#include <atomic>
    VkDeviceSize accelScratchAlignment = 256;
#include <atomic>
    VkDeviceSize uniformBufferAlignment = 256;
#include <atomic>
    bool bFrameStarted;
#include <atomic>
    bool bInMainPass = false;
#include <atomic>
    ColorRGBA frameClearColor;
#include <atomic>
    VkRenderPass currentRenderPass = VK_NULL_HANDLE;
#include <atomic>
    // Every texture / buffer this device made and nobody has handed back to destroyTexture / destroyBuffer yet: what is
#include <atomic>
    // left at destroy() is reported (name, size) and freed, instead of leaking out of vkDestroyDevice
#include <atomic>
    // (VUID-vkDestroyDevice-device-05137).
#include <atomic>
    std::unordered_set<GPUTexture *> liveTextures;
#include <atomic>
    std::unordered_map<GPUBuffer *, VkDeviceSize> liveBuffers;
#include <atomic>
    std::unordered_map<VkPipeline, PipelineDesc> mainPassPipelineDescs; // the createPipeline calls with RenderPass == null
#include <atomic>
    std::map<std::pair<VkPipeline, VkRenderPass>, VkPipeline> passPipelineVariants;
#include <atomic>
    mutable uint64_t commandTouches = 0; // see getCommandBuffer
#include <atomic>
    mutable PendingRecordHook *pPendingRecordHook = nullptr;
#include <atomic>
    VkRenderPass activeRenderPass = VK_NULL_HANDLE; // the begun one (LOAD variant after a restart)
#include <atomic>
    uint32_t currentTargetLayer = 0;
#include <atomic>
    VkViewport currentViewport = {};
#include <atomic>
    VkRect2D currentScissor = {};
#include <atomic>
    void recordPassBarrier( VkCommandBuffer commandBuffer );
#include <atomic>
    RenderTarget *pCurrentTarget = nullptr;
#include <atomic>
    std::unordered_map<uint64_t, VkRenderPass> targetRenderPasses;
#include <atomic>

#include <atomic>
    FrameData frames[kFramesInFlight];
#include <atomic>
    uint32_t frameIndex;
#include <atomic>
    uint32_t imageIndex;
#include <atomic>
    std::atomic<uint64_t> frameNumber; // the pipeline workers log it
#include <atomic>

#include <atomic>
    // GPU pass timing (see beginGpuPass): one query pool per frame slot, two
#include <atomic>
    // queries per pass; the pass names are recorded on the CPU next to them
#include <atomic>
    // so the read back line can name the passes.
#include <atomic>
    static constexpr uint32_t kMaxGpuPasses = 16;
#include <atomic>
    struct GpuPassSlot {
#include <atomic>
        VkQueryPool QueryPool = VK_NULL_HANDLE;
#include <atomic>
        char Names[kMaxGpuPasses][16] = {};
#include <atomic>
        uint32_t NumPasses = 0;
#include <atomic>
    };
#include <atomic>
    GpuPassSlot gpuPasses[kFramesInFlight];
#include <atomic>
    float timestampPeriodNs = 0.0f; // 0: the device or queue has no timestamps
#include <atomic>
    bool bGpuTiming = false;        // -loggputimes and timestamps available
#include <atomic>
    struct GpuPassAverage {
#include <atomic>
        char Name[16] = {};
#include <atomic>
        double SumMs = 0.0;
#include <atomic>
        uint32_t Frames = 0;
#include <atomic>
    };
#include <atomic>
    GpuPassAverage gpuAverages[kMaxGpuPasses];
#include <atomic>
    uint32_t gpuNumAverages = 0;
#include <atomic>
    uint32_t gpuReadFrames = 0;
#include <atomic>
    void readGpuPasses();
#include <atomic>

#include <atomic>
    VkCommandPool uploadCommandPool;
#include <atomic>
    // Batched texture uploads (see createTexture): the copies of every texture
#include <atomic>
    // created since the last submit share one open command buffer; it is
#include <atomic>
    // submitted (fence, no wait) before the frame's own submit, before any
#include <atomic>
    // immediate submit, or when its staging passes kUploadBatchBytes. Same
#include <atomic>
    // queue, so the queue submission order plus the barriers in the batch make
#include <atomic>
    // the textures ready for every later submit. The staging buffers are freed
#include <atomic>
    // when the batch's fence signals (retireUploads). -syncuploads = the old
#include <atomic>
    // submit-and-wait per texture (the A/B).
#include <atomic>
    static constexpr VkDeviceSize kUploadBatchBytes = 64ull << 20;
#include <atomic>
    struct UploadInFlight {
#include <atomic>
        VkFence Fence = VK_NULL_HANDLE;
#include <atomic>
        VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
#include <atomic>
        std::vector<GPUBuffer *> Staging;
#include <atomic>
    };
#include <atomic>
    VkCommandBuffer uploadBatch = VK_NULL_HANDLE;
#include <atomic>
    std::vector<GPUBuffer *> uploadBatchStaging;
#include <atomic>
    VkDeviceSize uploadBatchBytes = 0;
#include <atomic>
    std::vector<UploadInFlight> uploadsInFlight;
#include <atomic>
    UploadStats uploadStats;
#include <atomic>
    VkCommandBuffer getUploadBatch();
#include <atomic>
    void submitUploadBatch();
#include <atomic>
    void retireUploads( bool bWaitAll );
#include <atomic>
    VkDescriptorSetLayout textureSetLayout;
#include <atomic>
    VkPipelineLayout defaultPipelineLayout;
#include <atomic>
    VkPipelineCache pipelineCache;
#include <atomic>
    bool bPipelineCacheNew = true;
#include <atomic>
    VkDeviceSize transientPeak = 0;
#include <atomic>
    std::unordered_map<uint32_t, VkSampler> samplers;
#include <atomic>
    std::string pendingScreenshot;
#include <atomic>
    bool pendingScreenshotStamp = true;
#include <atomic>

#include <atomic>
private:
#include <atomic>
    bool createInstance( bool bValidation );
#include <atomic>
    bool pickPhysicalDevice();
#include <atomic>
    bool createDevice();
#include <atomic>
    bool createSwapchain();
#include <atomic>
    void destroySwapchain();
#include <atomic>
    bool createMainRenderPass();
#include <atomic>
    VkRenderPass getTargetRenderPass( VkFormat colorFormat, VkFormat depthFormat, bool bClear );
#include <atomic>
    bool createFrameResources();
#include <atomic>
    bool createTransientBuffer( GPUBuffer &buffer, VkDeviceSize size );
#include <atomic>
    void growTransientBuffer( FrameData &frame );
#include <atomic>
    void flushPendingDeletes( FrameData &frame );
#include <atomic>
    VkCommandBuffer beginImmediateCommands();
#include <atomic>
    void endImmediateCommands( VkCommandBuffer commandBuffer );
#include <atomic>
    void captureSwapchainImage( const char *pPath, bool bBuildStamp );
#include <atomic>
    void reportDeviceLost( const char *pWhere, VkResult result );
#include <atomic>
    bool waitForFrameFence( FrameData &frame );
#include <atomic>
};
