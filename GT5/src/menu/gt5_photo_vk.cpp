// gt5_photo_vk.cpp - [photo] Photo Mode's work on the finished picture with Vulkan (see gt5_photo_vk.h).
//
// One compute pass: the window's picture is copied out of the swap chain's image, added to the average (in light, 32-bit floats), and
// the average so far is copied back in its place. Compute, because every driver lets a shader read and write these two formats, while
// blending into floats is something a driver may lack. A photo to be saved is copied into a buffer of its own behind an event, and a
// thread waits for the card and writes the file (as gt5_shot_vk.cpp does with a screenshot). The average takes 16 bytes a pixel, 133 MB
// at 3840 x 2160; it goes two seconds after Photo Mode closes.
#include "gt5_photo_vk.h"
#include "gt5_photo_spirv.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <thread>

/* The shader; after a change of it: python GT5/scripts/look_spirv.py (writes gt5_photo_spirv.h).
[photo.hlsl]
struct Photo { uint4 crop; uint2 size; float weight; float dim; uint add, show, bgr; };
[[vk::push_constant]] Photo p;
[[vk::image_format("rgba8")]] RWTexture2D<float4> pic : register(u0);
[[vk::image_format("rgba32f")]] RWTexture2D<float4> sum : register(u1);
float3 light(float3 c) { return lerp(pow((c + 0.055) / 1.055, 2.4), c / 12.92, float3(c <= 0.04045)); }
float3 screen(float3 c) { return lerp(1.055 * pow(max(c, 0.0031308), 1.0 / 2.4) - 0.055, c * 12.92, float3(c <= 0.0031308)); }
[numthreads(8, 8, 1)]
void main(uint2 at : SV_DispatchThreadID)
{
    if (any(at >= p.size)) return;
    float3 a = 0.0;
    if (p.weight < 1.0) a = sum[at].rgb;
    if (p.add) {
        float3 c = pic[at].rgb;
        if (p.bgr) c = c.bgr;
        a = lerp(a, light(c), p.weight);
        sum[at] = float4(a, 1.0);
    }
    if (p.show) {
        float3 c = screen(saturate(a));
        if (p.crop.z > p.crop.x && (any(at < p.crop.xy) || any(at >= p.crop.zw))) c *= p.dim;
        pic[at] = float4(p.bgr ? c.bgr : c, 1.0);
    }
}
[end] */

namespace gt5photovk {
namespace {

#define PHOTO_FNS(X) \
    X(vkGetPhysicalDeviceMemoryProperties) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkInvalidateMappedMemoryRanges) \
    X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkCreateEvent) X(vkDestroyEvent) \
    X(vkGetEventStatus) X(vkCmdSetEvent) X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) \
    X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreateComputePipelines) X(vkDestroyPipeline) X(vkCmdPipelineBarrier) \
    X(vkCmdCopyImage) X(vkCmdCopyImageToBuffer) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdPushConstants) X(vkCmdDispatch)
#define X(n) PFN_##n n;
struct Fns { PHOTO_FNS(X) };
#undef X

struct Img { VkImage img = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE; };
struct Consts { uint32_t crop[4], size[2]; float weight, dim; uint32_t add, show, bgr; };
const unsigned QUIET = 16;                     // pictures after which no command buffer can still name something
const unsigned IDLE = 120;                     // and after which the average's memory goes
const unsigned AGAIN = 30;                     // and after which memory there was none of is asked for again

struct State {
    Fns f = {};
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkDevice dev = VK_NULL_HANDLE;
    bool failed = false;
    // the window
    VkFormat fmt = VK_FORMAT_UNDEFINED;
    uint32_t w = 0, h = 0;
    bool can = false;
    // made with the first photo
    VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
    VkPipeline pipe = VK_NULL_HANDLE;
    Img pic, sum, kept;                        // kept: Frame::keep
    bool fresh = false, holds = false;         // just made: no layout yet; the average has a picture in it
    bool used = false;                         // since the last presented()
    unsigned idle = 0;
    unsigned wait = 0;                         // no memory: pictures until it is asked for again
    bool said_room = false;
    // a photo being read and written
    std::atomic<bool> busy{false};
    VkBuffer buf = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkEvent ev = VK_NULL_HANDLE;
    unsigned since = 0;                        // pictures presented since it was recorded
    std::thread worker;
} s;

bool fail(const char* what)
{
    if (!s.failed) fprintf(stderr, "[photo] Photo Mode is off in this run: %s could not be made\n", what);
    s.failed = true;
    return false;
}

bool is_bgra(VkFormat f) { return f == VK_FORMAT_B8G8R8A8_UNORM || f == VK_FORMAT_B8G8R8A8_SRGB; }
bool knows(VkFormat f) { return is_bgra(f) || f == VK_FORMAT_R8G8B8A8_UNORM || f == VK_FORMAT_R8G8B8A8_SRGB; }

// Memory with what is wanted, the first kind of it there is.
bool memory(const VkMemoryRequirements& mr, std::initializer_list<VkMemoryPropertyFlags> kinds, VkDeviceMemory* mem)
{
    VkPhysicalDeviceMemoryProperties mp;
    s.f.vkGetPhysicalDeviceMemoryProperties(s.phys, &mp);
    for (const VkMemoryPropertyFlags want : kinds)
        for (uint32_t t = 0; t < mp.memoryTypeCount; t++) {
            if (!(mr.memoryTypeBits >> t & 1u) || (mp.memoryTypes[t].propertyFlags & want) != want) continue;
            VkMemoryAllocateInfo ai = {}; ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize = mr.size; ai.memoryTypeIndex = t;
            return s.f.vkAllocateMemory(s.dev, &ai, nullptr, mem) == VK_SUCCESS;
        }
    return false;
}

void drop(Img* i)
{
    if (i->view) s.f.vkDestroyImageView(s.dev, i->view, nullptr);
    if (i->img) s.f.vkDestroyImage(s.dev, i->img, nullptr);
    if (i->mem) s.f.vkFreeMemory(s.dev, i->mem, nullptr);
    *i = Img();
}

bool make(Img* i, VkFormat fmt)
{
    VkImageCreateInfo ii = {}; ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ii.imageType = VK_IMAGE_TYPE_2D; ii.format = fmt; ii.extent = { s.w, s.h, 1 }; ii.mipLevels = ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VkMemoryRequirements mr;
    bool ok = s.f.vkCreateImage(s.dev, &ii, nullptr, &i->img) == VK_SUCCESS;
    if (ok) { s.f.vkGetImageMemoryRequirements(s.dev, i->img, &mr); ok = memory(mr, { VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT }, &i->mem); }
    ok = ok && s.f.vkBindImageMemory(s.dev, i->img, i->mem, 0) == VK_SUCCESS;
    VkImageViewCreateInfo vi = {}; vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vi.image = i->img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = fmt; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    ok = ok && s.f.vkCreateImageView(s.dev, &vi, nullptr, &i->view) == VK_SUCCESS;
    if (!ok) drop(i);
    return ok;
}

// What doesn't depend on the window: once.
bool common()
{
    if (s.pipe) return true;
    VkDescriptorSetLayoutBinding b[2] = {};
    for (uint32_t i = 0; i < 2; i++) { b[i].binding = i; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT; b[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; }
    VkDescriptorSetLayoutCreateInfo di = {}; di.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO; di.bindingCount = 2; di.pBindings = b;
    if (s.f.vkCreateDescriptorSetLayout(s.dev, &di, nullptr, &s.dsl) != VK_SUCCESS) return fail("its descriptor layout");
    const VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2 };
    VkDescriptorPoolCreateInfo pi = {}; pi.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO; pi.maxSets = 1; pi.poolSizeCount = 1; pi.pPoolSizes = &ps;
    if (s.f.vkCreateDescriptorPool(s.dev, &pi, nullptr, &s.pool) != VK_SUCCESS) return fail("its descriptor pool");
    VkDescriptorSetAllocateInfo ai = {}; ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO; ai.descriptorPool = s.pool; ai.descriptorSetCount = 1; ai.pSetLayouts = &s.dsl;
    if (s.f.vkAllocateDescriptorSets(s.dev, &ai, &s.set) != VK_SUCCESS) return fail("its descriptor set");
    const VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(Consts) };
    VkPipelineLayoutCreateInfo li = {}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; li.setLayoutCount = 1; li.pSetLayouts = &s.dsl;
    li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr;
    if (s.f.vkCreatePipelineLayout(s.dev, &li, nullptr, &s.layout) != VK_SUCCESS) return fail("its pipeline layout");
    VkShaderModuleCreateInfo mi = {}; mi.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; mi.codeSize = sizeof k_photo_cs_spv; mi.pCode = k_photo_cs_spv;
    VkComputePipelineCreateInfo ci = {}; ci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO; ci.layout = s.layout;
    ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.pName = "main";
    if (s.f.vkCreateShaderModule(s.dev, &mi, nullptr, &ci.stage.module) != VK_SUCCESS) return fail("its shader");
    const bool ok = s.f.vkCreateComputePipelines(s.dev, VK_NULL_HANDLE, 1, &ci, nullptr, &s.pipe) == VK_SUCCESS;
    s.f.vkDestroyShaderModule(s.dev, ci.stage.module, nullptr);
    return ok || fail("its pipeline");
}

bool pictures()
{
    if (s.sum.img) return true;
    if (s.wait) return false;
    if (!make(&s.pic, VK_FORMAT_R8G8B8A8_UNORM) || !make(&s.sum, VK_FORMAT_R32G32B32A32_SFLOAT)) {
        drop(&s.pic);
        if (!s.said_room) fprintf(stderr, "[photo] no memory on the graphics card for a photo of %u x %u now\n", s.w, s.h);
        s.said_room = true;
        s.wait = AGAIN;
        return false;
    }
    s.said_room = false;
    const VkDescriptorImageInfo ii[2] = { { VK_NULL_HANDLE, s.pic.view, VK_IMAGE_LAYOUT_GENERAL }, { VK_NULL_HANDLE, s.sum.view, VK_IMAGE_LAYOUT_GENERAL } };
    VkWriteDescriptorSet w[2] = {};
    for (uint32_t i = 0; i < 2; i++) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[i].dstSet = s.set; w[i].dstBinding = i; w[i].descriptorCount = 1; w[i].pImageInfo = &ii[i];
        w[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    }
    s.f.vkUpdateDescriptorSets(s.dev, 2, w, 0, nullptr);      // (the pictures it named before are gone: no command buffer has it)
    s.fresh = true; s.holds = false;
    return true;
}

void pictures_drop() { drop(&s.pic); drop(&s.sum); drop(&s.kept); s.holds = false; s.idle = 0; }

void buffer_drop()
{
    if (s.ev) s.f.vkDestroyEvent(s.dev, s.ev, nullptr);
    if (s.buf) s.f.vkDestroyBuffer(s.dev, s.buf, nullptr);
    if (s.mem) s.f.vkFreeMemory(s.dev, s.mem, nullptr);       // unmaps it
    s.ev = VK_NULL_HANDLE; s.buf = VK_NULL_HANDLE; s.mem = VK_NULL_HANDLE;
}

void barrier(VkCommandBuffer cb, VkImage img, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags from, VkAccessFlags wrote, VkPipelineStageFlags to,
             VkAccessFlags next)
{
    VkImageMemoryBarrier m = {}; m.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    m.srcAccessMask = wrote; m.dstAccessMask = next; m.oldLayout = a; m.newLayout = b;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = img; m.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    s.f.vkCmdPipelineBarrier(cb, from, to, 0, 0, nullptr, 0, nullptr, 1, &m);
}

void run(const float* px, uint32_t w, uint32_t h, gt5photogpu::Done done)
{
    bool ok = false;
    for (int i = 0; i < 5000 && !ok; i++) {                   // ten seconds
        const VkResult r = s.f.vkGetEventStatus(s.dev, s.ev);
        if (r == VK_EVENT_SET) ok = true;
        else if (r != VK_EVENT_RESET) break;
        else std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    if (ok) {
        VkMappedMemoryRange mr = {}; mr.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE; mr.memory = s.mem; mr.size = VK_WHOLE_SIZE;
        s.f.vkInvalidateMappedMemoryRanges(s.dev, 1, &mr);
    }
    done(ok ? px : nullptr, ok ? w : 0, ok ? h : 0, ok ? (size_t)w * 4u : 0);
    s.busy.store(false);
}

// The average into a buffer of its own; a thread takes it from there.
bool read_back(VkCommandBuffer cb, gt5photogpu::Done done)
{
    if (s.busy.load() || (s.buf && s.since < QUIET)) return false;
    if (s.worker.joinable()) s.worker.join();                 // the last photo's thread has finished (busy was false)
    buffer_drop();
    VkBufferCreateInfo bi = {}; bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size = (VkDeviceSize)s.w * s.h * 16u; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkEventCreateInfo ei = {}; ei.sType = VK_STRUCTURE_TYPE_EVENT_CREATE_INFO;
    VkMemoryRequirements mr;
    void* map = nullptr;
    const VkMemoryPropertyFlags vis = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    bool ok = s.f.vkCreateBuffer(s.dev, &bi, nullptr, &s.buf) == VK_SUCCESS && s.f.vkCreateEvent(s.dev, &ei, nullptr, &s.ev) == VK_SUCCESS;
    if (ok) {
        s.f.vkGetBufferMemoryRequirements(s.dev, s.buf, &mr);
        ok = memory(mr, { vis | VK_MEMORY_PROPERTY_HOST_CACHED_BIT, vis }, &s.mem) &&      // (reading the other kind takes seconds)
             s.f.vkBindBufferMemory(s.dev, s.buf, s.mem, 0) == VK_SUCCESS && s.f.vkMapMemory(s.dev, s.mem, 0, VK_WHOLE_SIZE, 0, &map) == VK_SUCCESS && map;
    }
    if (!ok) {
        fprintf(stderr, "[photo] no memory to read the photo back (%u x %u)\n", s.w, s.h);
        buffer_drop();
        return false;
    }
    const VkPipelineStageFlags T = VK_PIPELINE_STAGE_TRANSFER_BIT;
    barrier(cb, s.sum.img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT, T, VK_ACCESS_TRANSFER_READ_BIT);
    VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.imageExtent = { s.w, s.h, 1 };
    s.f.vkCmdCopyImageToBuffer(cb, s.sum.img, VK_IMAGE_LAYOUT_GENERAL, s.buf, 1, &r);
    VkBufferMemoryBarrier hb = {}; hb.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    hb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; hb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    hb.srcQueueFamilyIndex = hb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; hb.buffer = s.buf; hb.size = VK_WHOLE_SIZE;
    s.f.vkCmdPipelineBarrier(cb, T, VK_PIPELINE_STAGE_HOST_BIT | T, 0, 0, nullptr, 1, &hb, 0, nullptr);
    s.f.vkCmdSetEvent(cb, s.ev, T);
    s.since = 0;
    s.busy.store(true);
    try { s.worker = std::thread(run, (const float*)map, s.w, s.h, done); }
    catch (...) { s.busy.store(false); return false; }        // the buffer and the event go with the next photo
    return true;
}

}  // namespace

bool init(VkInstance inst, VkPhysicalDevice phys, VkDevice dev, PFN_vkGetInstanceProcAddr gipa)
{
    bool ok = true;
#define X(n) s.f.n = (PFN_##n)gipa(inst, #n); ok = ok && s.f.n;
    PHOTO_FNS(X)
#undef X
    s.phys = phys;
    s.dev = ok ? dev : VK_NULL_HANDLE;
    s.failed = false;
    return ok;
}

bool swapchain(VkFormat fmt, uint32_t w, uint32_t h, VkImageUsageFlags usage)
{
    if (!s.dev) return false;
    if (!w || !h) { s.can = false; return false; }            // the window's pictures are made again, mostly at the size they had
    if (w != s.w || h != s.h || fmt != s.fmt) pictures_drop();
    s.fmt = fmt; s.w = w; s.h = h;
    s.can = knows(fmt) && (usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    return s.can;
}

bool record(VkCommandBuffer cb, VkImage img, const gt5photogpu::Frame& f, gt5photogpu::Done done)
{
    if (!f.accumulate && !f.preview && !f.save && !(f.hold && s.kept.img)) { s.used = s.used || s.sum.img; return true; }
    if (!s.dev || s.failed || !s.can || !cb || !img || !common() || !pictures()) return false;
    if (!s.holds && !(f.accumulate && f.weight >= 1.0f)) return false;
    s.used = true;
    const VkPipelineStageFlags T = VK_PIPELINE_STAGE_TRANSFER_BIT, C = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    const VkAccessFlags tw = VK_ACCESS_TRANSFER_WRITE_BIT, tr = VK_ACCESS_TRANSFER_READ_BIT, rw = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    const VkImageLayout G = VK_IMAGE_LAYOUT_GENERAL, DST = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, SRC = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    VkImageCopy c = {}; c.srcSubresource = c.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.extent = { s.w, s.h, 1 };
    if (f.accumulate || f.preview) {
        const VkImageLayout was = s.fresh ? VK_IMAGE_LAYOUT_UNDEFINED : G;
        if (f.accumulate) {                                   // (the bytes as they are, whatever order of colours the window has)
            barrier(cb, img, DST, SRC, T, tw, T, tr);
            barrier(cb, s.pic.img, was, G, C | T, VK_ACCESS_SHADER_WRITE_BIT, T, tw);
            s.f.vkCmdCopyImage(cb, img, SRC, s.pic.img, G, 1, &c);
            barrier(cb, s.pic.img, G, G, T, tw, C, rw);
        } else barrier(cb, s.pic.img, was, G, C | T, VK_ACCESS_SHADER_WRITE_BIT, C, rw);
        barrier(cb, s.sum.img, was, G, C | T, VK_ACCESS_SHADER_WRITE_BIT, C, rw);
        s.fresh = false;
        Consts k = {};
        for (int i = 0; i < 4; i++) k.crop[i] = (uint32_t)f.crop[i];
        k.size[0] = s.w; k.size[1] = s.h; k.dim = 0.35f;
        k.weight = f.accumulate ? f.weight : 0.0f;            // (1: the first picture, what was there before isn't read)
        k.add = f.accumulate; k.show = f.preview; k.bgr = is_bgra(s.fmt);
        s.f.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, s.pipe);
        s.f.vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, s.layout, 0, 1, &s.set, 0, nullptr);
        s.f.vkCmdPushConstants(cb, s.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof k, &k);
        s.f.vkCmdDispatch(cb, (s.w + 7u) / 8u, (s.h + 7u) / 8u, 1);
        if (f.accumulate) s.holds = true;
        // back as it came: what is laid over the picture next waits for a transfer's write
        barrier(cb, img, f.accumulate ? SRC : DST, DST, T, f.accumulate ? 0 : tw, T, tw);
        if (f.preview) {
            barrier(cb, s.pic.img, G, G, C, VK_ACCESS_SHADER_WRITE_BIT, T, tr);
            s.f.vkCmdCopyImage(cb, s.pic.img, G, img, DST, 1, &c);
        }
    }
    if (f.keep && f.preview && !s.kept.img && make(&s.kept, VK_FORMAT_R8G8B8A8_UNORM)) {     // (the bytes the window got)
        barrier(cb, s.kept.img, VK_IMAGE_LAYOUT_UNDEFINED, G, T, 0, T, tw);
        s.f.vkCmdCopyImage(cb, s.pic.img, G, s.kept.img, G, 1, &c);
    } else if (f.keep && f.preview && s.kept.img) {
        barrier(cb, s.kept.img, G, G, T, tr, T, tw);
        s.f.vkCmdCopyImage(cb, s.pic.img, G, s.kept.img, G, 1, &c);
    }
    if (f.hold && s.kept.img) {
        barrier(cb, s.kept.img, G, G, T, tw, T, tr);
        barrier(cb, img, DST, DST, T, tw, T, tw);
        s.f.vkCmdCopyImage(cb, s.kept.img, G, img, DST, 1, &c);
    }
    return !f.save || read_back(cb, done);
}

bool can_save() { return !s.busy.load() && !s.buf; }

void presented()
{
    if (s.wait) s.wait--;
    if (s.buf && ++s.since >= QUIET && !s.busy.load()) buffer_drop();
    if (s.used) { s.used = false; s.idle = 0; }
    else if (s.sum.img && ++s.idle > IDLE) pictures_drop();
}

void shutdown()
{
    if (s.worker.joinable()) s.worker.join();
    if (s.dev) {
        pictures_drop();
        buffer_drop();
        if (s.pipe) s.f.vkDestroyPipeline(s.dev, s.pipe, nullptr);
        if (s.layout) s.f.vkDestroyPipelineLayout(s.dev, s.layout, nullptr);
        if (s.pool) s.f.vkDestroyDescriptorPool(s.dev, s.pool, nullptr);
        if (s.dsl) s.f.vkDestroyDescriptorSetLayout(s.dev, s.dsl, nullptr);
    }
    s.pipe = VK_NULL_HANDLE; s.layout = VK_NULL_HANDLE; s.pool = VK_NULL_HANDLE; s.dsl = VK_NULL_HANDLE; s.set = VK_NULL_HANDLE;
    s.dev = VK_NULL_HANDLE; s.w = s.h = 0; s.fmt = VK_FORMAT_UNDEFINED; s.can = false; s.wait = 0;
}

}  // namespace gt5photovk
