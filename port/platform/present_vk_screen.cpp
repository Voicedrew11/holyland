// The screen shaders drawn with Vulkan (port/platform/present_vk_screen.hpp).
//
// Each shader is a full-screen triangle into the letterbox (shaders/fullscreen.vert), its fragment shader reading the
// picture's texels (texelFetch, so the sampler's filter is unused). Hyllian's has a first pass too: the picture filtered
// along each beam into an image the letterbox's width by the beams, half floats in linear light, which the second
// reads. Every pipeline is made when the presenter opens (they are small), so none is made in play.
#include "present_vk_screen.hpp"

#include <algorithm>
#include <array>
#include <cstdio>

#include "shaders/screen_spirv.h"

namespace {

#define SCREEN_DEVICE_FUNCTIONS(X)                                                                                     \
    X(vkCreateImage)                                                                                                   \
    X(vkDestroyImage)                                                                                                  \
    X(vkCreateImageView)                                                                                               \
    X(vkDestroyImageView)                                                                                              \
    X(vkCreateFramebuffer)                                                                                             \
    X(vkDestroyFramebuffer)                                                                                            \
    X(vkCreateRenderPass)                                                                                              \
    X(vkDestroyRenderPass)                                                                                             \
    X(vkCreateSampler)                                                                                                 \
    X(vkDestroySampler)                                                                                                \
    X(vkAllocateMemory)                                                                                                \
    X(vkFreeMemory)                                                                                                    \
    X(vkBindImageMemory)                                                                                               \
    X(vkGetImageMemoryRequirements)                                                                                    \
    X(vkCreateShaderModule)                                                                                            \
    X(vkDestroyShaderModule)                                                                                           \
    X(vkCreateDescriptorSetLayout)                                                                                     \
    X(vkDestroyDescriptorSetLayout)                                                                                    \
    X(vkCreateDescriptorPool)                                                                                          \
    X(vkDestroyDescriptorPool)                                                                                         \
    X(vkAllocateDescriptorSets)                                                                                        \
    X(vkUpdateDescriptorSets)                                                                                          \
    X(vkCreatePipelineLayout)                                                                                          \
    X(vkDestroyPipelineLayout)                                                                                         \
    X(vkCreateGraphicsPipelines)                                                                                       \
    X(vkDestroyPipeline)                                                                                               \
    X(vkCmdBeginRenderPass)                                                                                            \
    X(vkCmdEndRenderPass)                                                                                              \
    X(vkCmdBindPipeline)                                                                                               \
    X(vkCmdBindDescriptorSets)                                                                                         \
    X(vkCmdSetViewport)                                                                                                \
    X(vkCmdSetScissor)                                                                                                 \
    X(vkCmdPushConstants)                                                                                              \
    X(vkCmdDraw)

#define DECLARE(name) PFN_##name name = nullptr;
struct Functions {
    PFN_vkGetPhysicalDeviceMemoryProperties vkGetPhysicalDeviceMemoryProperties = nullptr;
    SCREEN_DEVICE_FUNCTIONS(DECLARE)
};
#undef DECLARE

const uint32_t MAX_SLOTS = 4;

// The first pass's lines: kept linear, with more precision than the window has
const VkFormat LINES_FORMAT = VK_FORMAT_R16G16B16A16_SFLOAT;

// A shader's fragment stages: the one into the window, and for a two-pass shader the one along the lines first
struct Stages {
    const uint32_t *window;
    size_t window_bytes;
    const uint32_t *lines;
    size_t lines_bytes;
};

// By PORT_SCREEN_ (Off has none)
const std::array<Stages, PORT_SCREEN_COUNT> STAGES = {{
    {nullptr, 0, nullptr, 0},
    {screen_scanlines_frag_spirv, sizeof(screen_scanlines_frag_spirv), nullptr, 0},
    {screen_crt_frag_spirv, sizeof(screen_crt_frag_spirv), nullptr, 0},
    {screen_crt_curved_frag_spirv, sizeof(screen_crt_curved_frag_spirv), nullptr, 0},
    {screen_hyllian_frag_spirv, sizeof(screen_hyllian_frag_spirv), screen_hyllian_lines_frag_spirv,
     sizeof(screen_hyllian_lines_frag_spirv)},
    {screen_retro_frag_spirv, sizeof(screen_retro_frag_spirv), nullptr, 0},
}};

// Hyllian's PHOSPHOR_LAYOUT for each PORT_CRT_MASK_
const std::array<float, PORT_CRT_MASK_COUNT> HYLLIAN_LAYOUTS = {0, 2, 4, 11, 14, 7, 10, 15};

// The push constants of shaders/screen.glsl
struct Constants {
    float rect[4];
    float grid[2];
    float rows_per_beam;
    float mask_layout;
    float curvature;
    float scanlines;
    float brightness;
    float retro_pixels;
    float retro_bits;
    float retro_dither;
    float retro_dither_amount;
    float retro_gray;
    float retro_tint;
    float retro_gamma;
    float retro_contrast;
    float retro_saturation;
    float retro_scanlines;
    float retro_curvature;
    float retro_vignette;
    float retro_brightness;
    float retro_vhs_chroma;
    float retro_vhs_wobble;
    float retro_vhs_noise;
    float retro_vhs_cut;
    float retro_vhs_slip;
    float retro_vhs_bars;
    float retro_time;
};
static_assert(sizeof(Constants) == 124, "screen.glsl's ScreenConstants");

// A slot's lines image (Hyllian's first pass), made again when the letterbox's width or the beams change
struct Lines {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    uint32_t width = 0, height = 0;
};

struct Slot {
    VkDescriptorSet picture_set = VK_NULL_HANDLE; // the picture
    VkDescriptorSet lines_set = VK_NULL_HANDLE;   // its lines image
    Lines lines;
};

struct Drawer {
    bool up = false;
    Functions vk;
    VkDevice device = VK_NULL_HANDLE;
    VkPhysicalDeviceMemoryProperties memory_types = {};
    uint32_t frames = 0;
    VkSampler sampler = VK_NULL_HANDLE;
    VkDescriptorSetLayout set_layout = VK_NULL_HANDLE;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkRenderPass lines_pass = VK_NULL_HANDLE;
    std::array<VkPipeline, PORT_SCREEN_COUNT> window_pipelines = {};
    std::array<VkPipeline, PORT_SCREEN_COUNT> lines_pipelines = {};
    Slot slots[MAX_SLOTS];
    bool failure_logged = false;
};
Drawer d;

int memory_type(uint32_t bits, VkMemoryPropertyFlags want) {
    for (uint32_t i = 0; i < d.memory_types.memoryTypeCount; i++) {
        if ((bits & (1u << i)) && (d.memory_types.memoryTypes[i].propertyFlags & want) == want) {
            return int(i);
        }
    }
    return -1;
}

void free_lines(Lines &l) {
    if (l.framebuffer != VK_NULL_HANDLE) {
        d.vk.vkDestroyFramebuffer(d.device, l.framebuffer, nullptr);
    }
    if (l.view != VK_NULL_HANDLE) {
        d.vk.vkDestroyImageView(d.device, l.view, nullptr);
    }
    if (l.image != VK_NULL_HANDLE) {
        d.vk.vkDestroyImage(d.device, l.image, nullptr);
    }
    if (l.memory != VK_NULL_HANDLE) {
        d.vk.vkFreeMemory(d.device, l.memory, nullptr);
    }
    l = Lines();
}

// The slot's lines image at width x height (its slot's earlier commands done: screen_vk_prepare's caller waited)
bool fit_lines(Slot &slot, uint32_t width, uint32_t height) {
    Lines &l = slot.lines;
    if (l.image != VK_NULL_HANDLE && l.width == width && l.height == height) {
        return true;
    }
    free_lines(l);
    VkImageCreateInfo info = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = LINES_FORMAT;
    info.extent = {width, height, 1};
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (d.vk.vkCreateImage(d.device, &info, nullptr, &l.image) != VK_SUCCESS) {
        l.image = VK_NULL_HANDLE;
        return false;
    }
    VkMemoryRequirements req;
    d.vk.vkGetImageMemoryRequirements(d.device, l.image, &req);
    int type = memory_type(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VkMemoryAllocateInfo alloc = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = uint32_t(type);
    if (type < 0 || d.vk.vkAllocateMemory(d.device, &alloc, nullptr, &l.memory) != VK_SUCCESS) {
        l.memory = VK_NULL_HANDLE;
        free_lines(l);
        return false;
    }
    if (d.vk.vkBindImageMemory(d.device, l.image, l.memory, 0) != VK_SUCCESS) {
        free_lines(l);
        return false;
    }
    VkImageViewCreateInfo view = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = l.image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = LINES_FORMAT;
    view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (d.vk.vkCreateImageView(d.device, &view, nullptr, &l.view) != VK_SUCCESS) {
        l.view = VK_NULL_HANDLE;
        free_lines(l);
        return false;
    }
    VkFramebufferCreateInfo fb = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fb.renderPass = d.lines_pass;
    fb.attachmentCount = 1;
    fb.pAttachments = &l.view;
    fb.width = width;
    fb.height = height;
    fb.layers = 1;
    if (d.vk.vkCreateFramebuffer(d.device, &fb, nullptr, &l.framebuffer) != VK_SUCCESS) {
        l.framebuffer = VK_NULL_HANDLE;
        free_lines(l);
        return false;
    }
    l.width = width;
    l.height = height;
    return true;
}

// The lines' pass: written whole (its old contents not kept), then read by the window's pass's fragment shader
bool make_lines_pass() {
    VkAttachmentDescription colour = {};
    colour.format = LINES_FORMAT;
    colour.samples = VK_SAMPLE_COUNT_1_BIT;
    colour.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colour.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colour.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colour.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colour.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkAttachmentReference ref = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &ref;
    VkSubpassDependency after = {};
    after.srcSubpass = 0;
    after.dstSubpass = VK_SUBPASS_EXTERNAL;
    after.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    after.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    after.dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    after.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    VkRenderPassCreateInfo info = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    info.attachmentCount = 1;
    info.pAttachments = &colour;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 1;
    info.pDependencies = &after;
    return d.vk.vkCreateRenderPass(d.device, &info, nullptr, &d.lines_pass) == VK_SUCCESS;
}

bool make_layouts(uint32_t frames) {
    VkSamplerCreateInfo sampler = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sampler.magFilter = sampler.minFilter = VK_FILTER_NEAREST; // (texelFetch: unused but for its being there)
    sampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sampler.addressModeU = sampler.addressModeV = sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkDescriptorSetLayoutBinding binding = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                            nullptr};
    VkDescriptorSetLayoutCreateInfo set_layout = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    set_layout.bindingCount = 1;
    set_layout.pBindings = &binding;
    const uint32_t sets = 2 * frames; // (each slot: the picture's and the lines')
    VkDescriptorPoolSize pool_size = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sets};
    VkDescriptorPoolCreateInfo pool = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pool.maxSets = sets;
    pool.poolSizeCount = 1;
    pool.pPoolSizes = &pool_size;
    if (d.vk.vkCreateSampler(d.device, &sampler, nullptr, &d.sampler) != VK_SUCCESS) {
        d.sampler = VK_NULL_HANDLE;
        return false;
    }
    if (d.vk.vkCreateDescriptorSetLayout(d.device, &set_layout, nullptr, &d.set_layout) != VK_SUCCESS) {
        d.set_layout = VK_NULL_HANDLE;
        return false;
    }
    if (d.vk.vkCreateDescriptorPool(d.device, &pool, nullptr, &d.pool) != VK_SUCCESS) {
        d.pool = VK_NULL_HANDLE;
        return false;
    }
    for (uint32_t i = 0; i < frames; i++) {
        VkDescriptorSetLayout layouts[2] = {d.set_layout, d.set_layout};
        VkDescriptorSet made[2] = {};
        VkDescriptorSetAllocateInfo alloc = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        alloc.descriptorPool = d.pool;
        alloc.descriptorSetCount = 2;
        alloc.pSetLayouts = layouts;
        if (d.vk.vkAllocateDescriptorSets(d.device, &alloc, made) != VK_SUCCESS) {
            return false;
        }
        d.slots[i].picture_set = made[0];
        d.slots[i].lines_set = made[1];
    }
    VkPushConstantRange push = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Constants)};
    VkPipelineLayoutCreateInfo layout = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layout.setLayoutCount = 1;
    layout.pSetLayouts = &d.set_layout;
    layout.pushConstantRangeCount = 1;
    layout.pPushConstantRanges = &push;
    if (d.vk.vkCreatePipelineLayout(d.device, &layout, nullptr, &d.layout) != VK_SUCCESS) {
        d.layout = VK_NULL_HANDLE;
        return false;
    }
    return true;
}

VkShaderModule make_shader(const uint32_t *code, size_t bytes) {
    VkShaderModuleCreateInfo info = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = bytes;
    info.pCode = code;
    VkShaderModule module = VK_NULL_HANDLE;
    return d.vk.vkCreateShaderModule(d.device, &info, nullptr, &module) == VK_SUCCESS ? module : VK_NULL_HANDLE;
}

// A full-screen triangle's pipeline with frag into pass (viewport and scissor set when drawn); null when it fails
VkPipeline make_pipeline(VkShaderModule vert, const uint32_t *frag_code, size_t frag_bytes, VkRenderPass pass) {
    VkShaderModule frag = make_shader(frag_code, frag_bytes);
    if (frag == VK_NULL_HANDLE) {
        return VK_NULL_HANDLE;
    }
    VkPipelineShaderStageCreateInfo stages[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                                                 {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo input = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo multisample = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState blend = {};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                           VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blending = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blending.attachmentCount = 1;
    blending.pAttachments = &blend;
    VkDynamicState dynamic_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = dynamic_states;
    VkGraphicsPipelineCreateInfo info = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &input;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &multisample;
    info.pColorBlendState = &blending;
    info.pDynamicState = &dynamic;
    info.layout = d.layout;
    info.renderPass = pass;
    info.subpass = 0;
    VkPipeline pipeline = VK_NULL_HANDLE;
    if (d.vk.vkCreateGraphicsPipelines(d.device, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline) != VK_SUCCESS) {
        pipeline = VK_NULL_HANDLE;
    }
    d.vk.vkDestroyShaderModule(d.device, frag, nullptr);
    return pipeline;
}

bool make_pipelines(VkRenderPass window_pass) {
    VkShaderModule vert = make_shader(fullscreen_vert_spirv, sizeof(fullscreen_vert_spirv));
    if (vert == VK_NULL_HANDLE) {
        return false;
    }
    bool made = true;
    for (size_t s = 0; s < STAGES.size() && made; s++) {
        const Stages &st = STAGES[s];
        if (st.window != nullptr) {
            d.window_pipelines[s] = make_pipeline(vert, st.window, st.window_bytes, window_pass);
            made = d.window_pipelines[s] != VK_NULL_HANDLE;
        }
        if (made && st.lines != nullptr) {
            d.lines_pipelines[s] = make_pipeline(vert, st.lines, st.lines_bytes, d.lines_pass);
            made = d.lines_pipelines[s] != VK_NULL_HANDLE;
        }
    }
    d.vk.vkDestroyShaderModule(d.device, vert, nullptr);
    return made;
}

void point_at(VkDescriptorSet set, VkImageView view, VkImageLayout layout) {
    VkDescriptorImageInfo image = {d.sampler, view, layout};
    VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.dstSet = set;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    d.vk.vkUpdateDescriptorSets(d.device, 1, &write, 0, nullptr);
}

Constants constants_for(const ScreenVkDraw &draw, float x, float y, float w, float h) {
    const bool known_mask = draw.mask >= 0 && draw.mask < PORT_CRT_MASK_COUNT;
    return {{x, y, w, h},
            {draw.grid.columns, draw.grid.lines},
            draw.grid.rows_per_beam,
            known_mask ? HYLLIAN_LAYOUTS[size_t(draw.mask)] : 0.0f,
            draw.curvature ? 1.0f : 0.0f,
            draw.scanlines,
            draw.brightness,
            draw.retro.pixels,
            draw.retro.bits,
            draw.retro.dither,
            draw.retro.dither_amount,
            draw.retro.gray,
            draw.retro.tint,
            draw.retro.gamma,
            draw.retro.contrast,
            draw.retro.saturation,
            draw.retro.scanlines,
            draw.retro.curvature,
            draw.retro.vignette,
            draw.retro.brightness,
            draw.retro.vhs_chroma,
            draw.retro.vhs_wobble,
            draw.retro.vhs_noise,
            draw.retro.vhs_cut,
            draw.retro.vhs_slip,
            draw.retro.vhs_bars,
            draw.retro.time};
}

// One full-screen triangle over the rectangle constants.rect of the pass begun, held to the scissor, from set
void draw_into(VkCommandBuffer cmd, VkPipeline pipeline, VkDescriptorSet set, const Constants &constants,
               const VkRect2D &scissor) {
    VkViewport viewport = {constants.rect[0], constants.rect[1], constants.rect[2], constants.rect[3], 0.0f, 1.0f};
    d.vk.vkCmdSetViewport(cmd, 0, 1, &viewport);
    d.vk.vkCmdSetScissor(cmd, 0, 1, &scissor);
    d.vk.vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    d.vk.vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, d.layout, 0, 1, &set, 0, nullptr);
    d.vk.vkCmdPushConstants(cmd, d.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(constants), &constants);
    d.vk.vkCmdDraw(cmd, 3, 1, 0, 0);
}

bool known_shader(int shader) {
    return shader > PORT_SCREEN_OFF && shader < PORT_SCREEN_COUNT;
}

void log_failure_once(const char *what) {
    if (!d.failure_logged) {
        d.failure_logged = true;
        std::fprintf(stderr, "[screen] %s: the picture is shown without the screen shader\n", what);
    }
}

} // namespace

bool screen_vk_open(const ScreenVkSetup &setup) {
    screen_vk_close();
    if (setup.frames == 0 || setup.frames > MAX_SLOTS) {
        return false;
    }
    d.device = setup.device;
    d.frames = setup.frames;
    auto get_device = PFN_vkGetDeviceProcAddr(setup.get_instance_proc_addr(setup.instance, "vkGetDeviceProcAddr"));
    d.vk.vkGetPhysicalDeviceMemoryProperties = PFN_vkGetPhysicalDeviceMemoryProperties(
        setup.get_instance_proc_addr(setup.instance, "vkGetPhysicalDeviceMemoryProperties"));
    bool loaded = get_device != nullptr && d.vk.vkGetPhysicalDeviceMemoryProperties != nullptr;
#define LOAD(name)                                                                                                     \
    if (loaded) {                                                                                                      \
        d.vk.name = PFN_##name(get_device(d.device, #name));                                                           \
        loaded = d.vk.name != nullptr;                                                                                 \
    }
    SCREEN_DEVICE_FUNCTIONS(LOAD)
#undef LOAD
    if (!loaded) {
        std::fprintf(stderr, "[screen] Vulkan's functions could not be loaded: no screen shaders\n");
        d = Drawer();
        return false;
    }
    d.vk.vkGetPhysicalDeviceMemoryProperties(setup.gpu, &d.memory_types);
    d.up = true; // (from here screen_vk_close frees what was made)
    if (!make_lines_pass() || !make_layouts(setup.frames) || !make_pipelines(setup.pass)) {
        std::fprintf(stderr, "[screen] the screen shaders' pipelines could not be made: no screen shaders\n");
        screen_vk_close();
        return false;
    }
    return true;
}

void screen_vk_close() {
    if (!d.up) {
        return;
    }
    for (Slot &slot : d.slots) {
        free_lines(slot.lines);
    }
    for (VkPipeline p : d.window_pipelines) {
        if (p != VK_NULL_HANDLE) {
            d.vk.vkDestroyPipeline(d.device, p, nullptr);
        }
    }
    for (VkPipeline p : d.lines_pipelines) {
        if (p != VK_NULL_HANDLE) {
            d.vk.vkDestroyPipeline(d.device, p, nullptr);
        }
    }
    if (d.layout != VK_NULL_HANDLE) {
        d.vk.vkDestroyPipelineLayout(d.device, d.layout, nullptr);
    }
    if (d.pool != VK_NULL_HANDLE) {
        d.vk.vkDestroyDescriptorPool(d.device, d.pool, nullptr); // (its sets with it)
    }
    if (d.set_layout != VK_NULL_HANDLE) {
        d.vk.vkDestroyDescriptorSetLayout(d.device, d.set_layout, nullptr);
    }
    if (d.sampler != VK_NULL_HANDLE) {
        d.vk.vkDestroySampler(d.device, d.sampler, nullptr);
    }
    if (d.lines_pass != VK_NULL_HANDLE) {
        d.vk.vkDestroyRenderPass(d.device, d.lines_pass, nullptr);
    }
    d = Drawer();
}

bool screen_vk_up() {
    return d.up;
}

bool screen_vk_prepare(VkCommandBuffer cmd, uint32_t slot_index, const ScreenVkDraw &draw) {
    if (!d.up || slot_index >= d.frames || !known_shader(draw.shader) || draw.picture == VK_NULL_HANDLE ||
        draw.w <= 0 || draw.h <= 0 || draw.grid.lines < 1 || draw.grid.columns < 1) {
        return false;
    }
    Slot &slot = d.slots[slot_index];
    point_at(slot.picture_set, draw.picture, VK_IMAGE_LAYOUT_GENERAL);
    const size_t s = size_t(draw.shader);
    if (STAGES[s].lines == nullptr) {
        return true;
    }
    const uint32_t width = uint32_t(draw.w), height = uint32_t(draw.grid.lines);
    if (!fit_lines(slot, width, height)) {
        log_failure_once("no image for Hyllian's lines");
        return false;
    }
    VkRenderPassBeginInfo pass = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = d.lines_pass;
    pass.framebuffer = slot.lines.framebuffer;
    pass.renderArea.extent = {width, height};
    d.vk.vkCmdBeginRenderPass(cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);
    const VkRect2D all = {{0, 0}, {width, height}};
    draw_into(cmd, d.lines_pipelines[s], slot.picture_set, constants_for(draw, 0, 0, float(width), float(height)), all);
    d.vk.vkCmdEndRenderPass(cmd);
    point_at(slot.lines_set, slot.lines.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    return true;
}

void screen_vk_draw(VkCommandBuffer cmd, uint32_t slot_index, const ScreenVkDraw &draw, uint32_t width,
                    uint32_t height) {
    if (!d.up || slot_index >= d.frames || !known_shader(draw.shader)) {
        return;
    }
    const Slot &slot = d.slots[slot_index];
    const size_t s = size_t(draw.shader);
    const int x0 = std::max(draw.x, 0), y0 = std::max(draw.y, 0);
    const int x1 = std::min(draw.x + draw.w, int(width)), y1 = std::min(draw.y + draw.h, int(height));
    const VkRect2D scissor = {{x0, y0}, {uint32_t(std::max(x1 - x0, 0)), uint32_t(std::max(y1 - y0, 0))}};
    const VkDescriptorSet set = STAGES[s].lines != nullptr ? slot.lines_set : slot.picture_set;
    draw_into(cmd, d.window_pipelines[s], set,
              constants_for(draw, float(draw.x), float(draw.y), float(draw.w), float(draw.h)), scissor);
}
