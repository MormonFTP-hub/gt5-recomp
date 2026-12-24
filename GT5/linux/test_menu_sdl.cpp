// test_menu_sdl.cpp - the in-game menu as the Linux build has it, on a real Vulkan device, without the game: opened by F1
// and by the controller's Select + Start, driven by keys, the controller and the mouse, a setting changed and written to
// settings.sh, screenshots, the messages of the PS3's own system, "Quit the game?" on Esc and on the window's X. SDL's "dummy"
// video driver: there is no window to see.
//
//   test_menu_sdl [folder]      also writes what is on the screen as pictures (.ppm) there
//
// Built from src/menu/{gt5_menu,gt5_menu_ui,gt5_menu_vk,gt5_menu_sdl,gt5_menu_wlook,gt5_drift_ui,gt5_shot_file,gt5_shot_vk}.cpp, gt5_binds.c, Dear
// ImGui and the runtime's gt5_settings.c (linux/check_build.sh). On Windows with -DGT5_MENU_SDL.
#define SDL_MAIN_HANDLED
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "gt5_menu.h"
#include "gt5_menu_vk.h"
#include "gt5_settings.h"
#include "ps3_ask.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#include "stb_image.h"

// ---- what the pages ask the rest of the game for -------------------------------------------------------
#define YES(n) extern "C" int n(void) { return 1; }
#define NO(n)  extern "C" int n(void) { return 0; }
#include "test_menu_stubs.h"

static int s_bad;
static void check(bool ok, const char* what) { printf("[%s] %s\n", ok ? "PASS" : "FAIL", what); if (!ok) s_bad = 1; }

// ---- a small Vulkan: a device, and images in the place of a swap chain's -------------------------------
#define FNS(X) X(vkCreateInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateImage) \
    X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkBindImageMemory) X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) \
    X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) \
    X(vkEndCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdClearColorImage) X(vkCmdCopyImageToBuffer) X(vkQueueSubmit) \
    X(vkQueueWaitIdle) X(vkDeviceWaitIdle)
#define X(n) static PFN_##n n;
FNS(X)
#undef X
static PFN_vkGetInstanceProcAddr gipa;
static VkInstance inst; static VkPhysicalDevice phys; static VkDevice dev; static VkQueue queue; static uint32_t family;
static const uint32_t W = 1280, H = 800;           // a Steam Deck's screen
static VkImage img[3]; static VkBuffer buf; static void* map; static VkCommandBuffer cb;
#define VK(x) do { const VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("%s: %d\n", #x, (int)r_); exit(3); } } while (0)

static uint32_t mem_type(uint32_t bits, VkMemoryPropertyFlags f)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1u) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
    return 0;
}
static void vulkan_start()
{
    if (SDL_Vulkan_LoadLibrary(nullptr) == 0) gipa = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
    if (!gipa) {                                   // the dummy video driver has no Vulkan of its own
#ifdef _WIN32
        void* l = SDL_LoadObject("vulkan-1.dll");
#else
        void* l = SDL_LoadObject("libvulkan.so.1");
#endif
        gipa = l ? (PFN_vkGetInstanceProcAddr)SDL_LoadFunction(l, "vkGetInstanceProcAddr") : nullptr;
    }
    if (!gipa) { printf("no Vulkan here\n"); exit(3); }
    vkCreateInstance = (PFN_vkCreateInstance)gipa(nullptr, "vkCreateInstance");
    VkApplicationInfo ai = {}; ai.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; ai.apiVersion = VK_API_VERSION_1_0;
    VkInstanceCreateInfo ci = {}; ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; ci.pApplicationInfo = &ai;
    const char* const surface = "VK_KHR_surface"; const char* const chain = "VK_KHR_swapchain";   // Dear ImGui's file asks for their functions
    ci.enabledExtensionCount = 1; ci.ppEnabledExtensionNames = &surface;
    VK(vkCreateInstance(&ci, nullptr, &inst));
#define X(n) n = (PFN_##n)gipa(inst, #n);
    FNS(X)
#undef X
    uint32_t n = 1;
    vkEnumeratePhysicalDevices(inst, &n, &phys);
    if (!n) { printf("no Vulkan device\n"); exit(3); }
    VkQueueFamilyProperties q[8]; n = 8;
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &n, q);
    while (family < n && !(q[family].queueFlags & VK_QUEUE_GRAPHICS_BIT)) family++;
    const float one = 1.0f;
    VkDeviceQueueCreateInfo qi = {}; qi.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO; qi.queueFamilyIndex = family; qi.queueCount = 1; qi.pQueuePriorities = &one;
    VkDeviceCreateInfo di = {}; di.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi;
    di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &chain;
    VK(vkCreateDevice(phys, &di, nullptr, &dev));
    vkGetDeviceQueue(dev, family, 0, &queue);
    for (VkImage& im : img) {
        VkImageCreateInfo ii = {}; ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = { W, H, 1 }; ii.mipLevels = ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        VK(vkCreateImage(dev, &ii, nullptr, &im));
        VkMemoryRequirements mr; vkGetImageMemoryRequirements(dev, im, &mr);
        VkMemoryAllocateInfo ma = {}; ma.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ma.allocationSize = mr.size; ma.memoryTypeIndex = mem_type(mr.memoryTypeBits, 0);
        VkDeviceMemory m; VK(vkAllocateMemory(dev, &ma, nullptr, &m)); VK(vkBindImageMemory(dev, im, m, 0));
    }
    VkBufferCreateInfo bi = {}; bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size = W * H * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VK(vkCreateBuffer(dev, &bi, nullptr, &buf));
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, buf, &mr);
    VkMemoryAllocateInfo ma = {}; ma.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ma.allocationSize = mr.size;
    ma.memoryTypeIndex = mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory m; VK(vkAllocateMemory(dev, &ma, nullptr, &m)); VK(vkBindBufferMemory(dev, buf, m, 0)); VK(vkMapMemory(dev, m, 0, VK_WHOLE_SIZE, 0, &map));
    VkCommandPoolCreateInfo pi = {}; pi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; pi.queueFamilyIndex = family; pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VkCommandPool pool; VK(vkCreateCommandPool(dev, &pi, nullptr, &pool));
    VkCommandBufferAllocateInfo ca = {}; ca.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO; ca.commandPool = pool; ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount = 1;
    VK(vkAllocateCommandBuffers(dev, &ca, &cb));
}
static void to(VkImage im, VkImageLayout a, VkImageLayout b)
{
    VkImageMemoryBarrier mb = {}; mb.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
    mb.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT; mb.oldLayout = a; mb.newLayout = b;
    mb.srcQueueFamilyIndex = mb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; mb.image = im; mb.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &mb);
}

// ---- the game's picture, as the renderer presents it ---------------------------------------------------
static SDL_Window* win;
static std::string dir;
static gt5_menu_pad pad = { 1, 0, 128, 128, 128, 128, 0, 0, 0 };
static bool quit;
static int left_over;                              // events the menu didn't take, last time round
// One picture: the events, the menu, the "frame" (one blue), the menu over it. How many pixels aren't the frame's.
static unsigned picture(const char* save = nullptr)
{
    static uint32_t turn;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (gt5_menu_sdl_event(&e)) continue;
        if (e.type == SDL_KEYDOWN || e.type == SDL_MOUSEBUTTONDOWN) left_over++;
        if (e.type == SDL_QUIT) quit = true;
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE && !gt5_menu_sdl_ask_quit()) quit = true;   // rsx_vulkan_backend.c vk_esc_quits
    }
    gt5_menu_feed_pad(&pad);
    gt5_menu_vk_frame();
    const uint32_t i = turn++ % 3u;
    VkCommandBufferBeginInfo bi = {}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK(vkBeginCommandBuffer(cb, &bi));
    to(img[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkClearColorValue c = { { 51 / 255.0f, 77 / 255.0f, 128 / 255.0f, 1.0f } }; const VkImageSubresourceRange all = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdClearColorImage(cb, img[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &c, 1, &all);
    const VkImageLayout shown = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    const int over = gt5_menu_vk_composite(cb, i, 0);
    to(img[i], over ? shown : VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.imageExtent = { W, H, 1 };
    vkCmdCopyImageToBuffer(cb, img[i], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &r);
    VK(vkEndCommandBuffer(cb));
    VkSubmitInfo si = {}; si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO; si.commandBufferCount = 1; si.pCommandBuffers = &cb;
    VK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE)); VK(vkQueueWaitIdle(queue));
    const unsigned char* p = (const unsigned char*)map;
    unsigned n = 0;
    for (uint32_t k = 0; k < W * H; k++) n += memcmp(p + k * 4u, p, 3) != 0 || p[k * 4u] != 51;
    if (save && !dir.empty()) {
        FILE* f = fopen((dir + "/" + save + ".ppm").c_str(), "wb");
        if (f) { fprintf(f, "P6\n%u %u\n255\n", W, H); for (uint32_t k = 0; k < W * H; k++) fwrite(p + k * 4u, 1, 3, f); fclose(f); }
    }
    return n;
}
static unsigned wait_ms(int ms, const char* save = nullptr)
{
    const Uint32 end = SDL_GetTicks() + (Uint32)ms;
    unsigned n = 0;
    do { n = picture(); SDL_Delay(8); } while (!SDL_TICKS_PASSED(SDL_GetTicks(), end));
    return save ? picture(save) : n;
}
static void key(SDL_Scancode sc)
{
    for (int up = 0; up < 2; up++) {
        SDL_Event e; memset(&e, 0, sizeof e);
        e.type = up ? SDL_KEYUP : SDL_KEYDOWN; e.key.windowID = SDL_GetWindowID(win); e.key.state = up ? SDL_RELEASED : SDL_PRESSED;
        e.key.keysym.scancode = sc; e.key.keysym.sym = SDL_GetKeyFromScancode(sc);
        SDL_PushEvent(&e);
        picture(); picture();
    }
}
static void press(unsigned buttons, int ms = 60) { pad.buttons = (unsigned short)buttons; wait_ms(ms); pad.buttons = 0; wait_ms(60); }
static void window_event(Uint8 what)
{
    SDL_Event e; memset(&e, 0, sizeof e);
    e.type = SDL_WINDOWEVENT; e.window.windowID = SDL_GetWindowID(win); e.window.event = what;
    SDL_PushEvent(&e);
}
static void mouse(int x, int y, bool click)
{
    SDL_Event e; memset(&e, 0, sizeof e);
    e.type = SDL_MOUSEMOTION; e.motion.windowID = SDL_GetWindowID(win); e.motion.x = x; e.motion.y = y;
    SDL_PushEvent(&e); picture(); picture();
    for (int up = 0; click && up < 2; up++) {
        memset(&e, 0, sizeof e);
        e.type = up ? SDL_MOUSEBUTTONUP : SDL_MOUSEBUTTONDOWN; e.button.windowID = SDL_GetWindowID(win); e.button.button = SDL_BUTTON_LEFT; e.button.x = x; e.button.y = y;
        SDL_PushEvent(&e); picture(); picture();
    }
}
// The PNG a screenshot made: size and colour of the picture's corner and its middle, unpacked by the test itself (stb_image).
static std::vector<std::string> shots()
{
    std::vector<std::string> v;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator("test_shots", ec)) v.push_back(e.path().string());
    std::sort(v.begin(), v.end());
    return v;
}
static bool is_the_game(const std::string& f)
{
    int w = 0, h = 0, n = 0;
    unsigned char* p = stbi_load(f.c_str(), &w, &h, &n, 3);
    bool ok = p && w == (int)W && h == (int)H;
    for (uint32_t k = 0; ok && k < W * H; k++) ok = p[k * 3u] == 51 && p[k * 3u + 1u] == 77 && p[k * 3u + 2u] == 128;
    if (!ok) printf("%s: %d x %d, first pixel %d %d %d\n", f.c_str(), w, h, p ? p[0] : -1, p ? p[1] : -1, p ? p[2] : -1);
    stbi_image_free(p);
    return ok;
}
static std::string value(const char* k) { char b[256]; gt5_setting_stored(k, b, sizeof b); return b; }
static std::string file()
{
    std::string s; char b[4096]; size_t n;
    FILE* f = fopen("test_menu.sh", "rb");
    while (f && (n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
    if (f) fclose(f);
    return s;
}

int main(int argc, char** argv)
{
    enum { SELECT = 1, START = 1 << 3, UP = 1 << 4, RIGHT = 1 << 5, DOWN = 1 << 6, LEFT = 1 << 7, CIRCLE = 1 << 13, CROSS = 1 << 14 };
    if (argc > 1) dir = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { printf("SDL: %s\n", SDL_GetError()); return 3; }
    win = SDL_CreateWindow("test", 0, 0, (int)W, (int)H, SDL_WINDOW_HIDDEN);
    if (!win) { printf("SDL window: %s\n", SDL_GetError()); return 3; }
    FILE* f = fopen("test_menu.sh", "wb");
    fputs("# mine\nexport GT5_MENU_HINT=shown\nexport GT5_MENU_LANG=en\n", f);
    fclose(f);
    gt5_settings_init("test_menu.sh");
    gt5_setting_set("GT5_MENU_HINT", "shown"); gt5_setting_set("GT5_MENU_LANG", "en");      // (play.sh would have set them)
    vulkan_start();
    gt5_menu_vk_init_info mi = {};
    mi.hwnd = win; mi.instance = inst; mi.physical_device = phys; mi.device = dev; mi.queue = queue; mi.queue_family = family;
    mi.get_instance_proc_addr = gipa; mi.queue_lock = [](int) {}; mi.width = W; mi.height = H; mi.version = "test";
    check(gt5_menu_vk_init(&mi) == 1, "the menu starts");
    gt5_menu_vk_swapchain(VK_FORMAT_R8G8B8A8_UNORM, W, H, 3, img);
    gt5_setting_enable("LD_RES_TARGET", 1);
    gt5_setting_set_apply("LD_RES_TARGET", GT5_APPLY_LIVE);

    check(wait_ms(100) == 0, "closed: the picture is the game's, every pixel");
    check(!gt5_menu_input_captured(), "and the game has its input");

    key(SDL_SCANCODE_F1);
    check(gt5_menu_is_open() && wait_ms(200, "menu_display") > W * H / 4u, "F1 opens it over the picture");
    check(gt5_menu_input_captured() && g_gt5_menu_pause_want, "the game gets no input then, and holds still");
    left_over = 0;
    key(SDL_SCANCODE_DOWN); key(SDL_SCANCODE_UP);
    check(left_over == 0, "the keys are the menu's");
    key(SDL_SCANCODE_F1);
    check(!gt5_menu_is_open(), "F1 closes it");
    wait_ms(300);
    check(!gt5_menu_input_captured() && picture() == 0, "and the game has its input and its picture back");

    // the controller
    press(START);
    check(!gt5_menu_is_open(), "Start alone, or Select alone, is the game's");
    press(SELECT | START, 200);
    wait_ms(150);
    check(!gt5_menu_is_open(), "both for a fifth of a second: not opened by accident");
    press(SELECT | START, 700);
    check(gt5_menu_is_open(), "both held for half a second open it");
    gt5_menu_test_focus("LD_RES_TARGET");
    wait_ms(100);
    const std::string before = value("LD_RES_TARGET");
    press(RIGHT);
    const std::string after = value("LD_RES_TARGET");
    wait_ms(50, "menu_changed");
    printf("Resolution: \"%s\" -> \"%s\"\n", before.c_str(), after.c_str());
    check(before != after, "the controller changes Resolution");
    wait_ms(700);
    check(file() == "# mine\nexport GT5_MENU_HINT=shown\nexport GT5_MENU_LANG=en\nexport LD_RES_TARGET=" + after + "\n",
          "settings.sh has it half a second later, the other lines as they were");
    press(CIRCLE); press(CIRCLE);
    check(!gt5_menu_is_open(), "Circle goes back and closes it");
    wait_ms(300);

    for (int p = 0; p < GT5_PAGE_COUNT + 1; p++) {
        char name[32];
        gt5_menu_set_open(1);
        gt5_menu_test_goto(p, 0);
        snprintf(name, sizeof name, "menu_page%d", p);
        wait_ms(120, name);
    }
    gt5_setting_set("GT5_MENU_LANG", "de");
    gt5_menu_test_goto(0, 0);
    wait_ms(150, "menu_de");
    gt5_setting_set("GT5_MENU_LANG", "zh");
    wait_ms(250, "menu_zh");
    gt5_setting_set("GT5_MENU_LANG", "en");
    gt5_menu_test_info ti;
    check(gt5_menu_test_info_get(&ti) && ti.client_w == (int)W && ti.client_h == (int)H && ti.text_px >= 20.0f && ti.text_px <= 34.0f,
          "laid out for the window, the text a readable size");
    printf("text %.1f pixels high, menu %.0f x %.0f\n", ti.text_px, ti.panel[2] - ti.panel[0], ti.panel[3] - ti.panel[1]);

    // the mouse: the page list's second entry
    mouse((int)(ti.nav[1][0] + ti.nav[1][2]) / 2, (int)(ti.nav[1][1] + ti.nav[1][3]) / 2, true);
    wait_ms(60);
    check(gt5_menu_test_page() != 0, "a click in the page list goes there");
    gt5_menu_set_open(0);
    wait_ms(300);

    // messages of the PS3's system
    {
        int b = 99;
        const auto ask = [](int what, int buttons, const char* text, int on_no = 0, int no_cancel = 0) {
            ps3_ask q = {};
            q.what = what; q.buttons = buttons; q.number = what == PS3_ASK_NO_SPACE ? 34 : 0x80022A01u; q.on_no = on_no; q.no_cancel = no_cancel;
            snprintf(q.text, sizeof q.text, "%s", text);
            return ps3_ask_open(&q);
        };
        unsigned id = ask(PS3_ASK_TEXT, PS3_ASK_YESNO, "The system data is damaged. It has to be deleted before the game can start.\nDelete it?", 1, 1);
        press(CROSS);
        check(!ps3_ask_result(id, &b), "a button that was pressed just as it came up doesn't answer it");
        check(wait_ms(500, "ask_yesno") > 1000u && gt5_menu_input_captured(), "a question of the system is shown, and has the input");
        check(!g_gt5_menu_pause_want, "the game isn't made to pause for it");
        press(CIRCLE);
        check(!ps3_ask_result(id, &b) && wait_ms(60) > 1000u, "Circle doesn't close one that has to be answered");
        key(SDL_SCANCODE_F1);
        check(!gt5_menu_is_open(), "F1 doesn't open the menu over it");
        press(CROSS);
        check(ps3_ask_result(id, &b) && b == PS3_ASK_NO && wait_ms(300) == 0, "the cursor was on No: Cross says No, and it is gone");
        id = ask(PS3_ASK_TEXT, PS3_ASK_YESNO, "Use it?", 1); wait_ms(500);
        press(LEFT); press(CROSS);
        check(ps3_ask_result(id, &b) && b == PS3_ASK_YES, "Left and Cross say Yes");
        id = ask(PS3_ASK_TEXT, PS3_ASK_YESNO, "Use it?"); wait_ms(500);
        key(SDL_SCANCODE_RETURN);
        check(ps3_ask_result(id, &b) && b == PS3_ASK_YES, "the cursor on Yes: Enter says Yes");
        id = ask(PS3_ASK_TEXT, PS3_ASK_YESNO, "Use it?"); wait_ms(500);
        key(SDL_SCANCODE_ESCAPE);
        check(!quit && ps3_ask_result(id, &b) && b == PS3_ASK_ESCAPE, "Esc closes one that may be closed, and doesn't ask to quit");
        id = ask(PS3_ASK_ERROR, PS3_ASK_OK, ""); check(wait_ms(500, "ask_error") > 1000u, "an error code");
        for (int y = 380; y < 520 && !ps3_ask_result(id, &b); y += 8) { b = 99; mouse(640, y, true); }
        check(b == PS3_ASK_YES, "a click on OK");
        id = ask(PS3_ASK_NO_SPACE, PS3_ASK_OK, "", 0, 1); check(wait_ms(500, "ask_space") > 1000u, "no space on the drive");
        press(CROSS); check(ps3_ask_result(id, &b) && b == PS3_ASK_YES, "... OK");
        id = ask(PS3_ASK_SAVE, PS3_ASK_OK, ""); wait_ms(500, "ask_save");
        press(CIRCLE); check(ps3_ask_result(id, &b) && b == PS3_ASK_ESCAPE, "a save that failed");
        id = ask(PS3_ASK_TEXT, PS3_ASK_CLOSE, "Checking the data."); wait_ms(500, "ask_close");
        ps3_ask_close(id);
        check(wait_ms(300) == 0 && !gt5_menu_input_captured() && !ps3_ask_pending(), "the game takes one back: gone, and the input is the game's");
        id = ask(PS3_ASK_TEXT, PS3_ASK_LEAVE, "The data was deleted. Please start the game again.", 0, 1); wait_ms(500, "ask_leave");
        press(CIRCLE); check(!ps3_ask_result(id, &b), "the last message of a game that goes no further stays");
        press(CROSS); check(ps3_ask_result(id, &b), "... until its button is pressed");
        gt5_menu_set_open(1); wait_ms(300);
        id = ask(PS3_ASK_TEXT, PS3_ASK_OK, "Over the menu."); wait_ms(500, "ask_menu");
        press(CROSS);
        check(ps3_ask_result(id, &b) && gt5_menu_is_open(), "over the open menu, which is there again afterwards");
        gt5_menu_set_open(0); wait_ms(300);
        gt5_setting_set("GT5_MENU_LANG", "de");
        id = ask(PS3_ASK_BROKEN, PS3_ASK_OK, ""); wait_ms(500, "ask_german"); press(CROSS); ps3_ask_result(id, &b);
        id = ask(PS3_ASK_TEXT, PS3_ASK_LEAVE, "Ende."); wait_ms(500, "ask_leave_german"); press(CROSS); ps3_ask_result(id, &b);
        gt5_setting_set("GT5_MENU_LANG", "en"); wait_ms(300);
    }
    // the screenshot key: the picture without the menu and the notices
    std::filesystem::remove_all("test_shots");
    gt5_setting_set("GT5_SHOT_DIR", "test_shots");
    gt5_menu_vk_swapchain_usage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    key(SDL_SCANCODE_F8);
    check(wait_ms(300, "shot_no_driver") > 100u && shots().empty(), "F8 on a driver that can't: a word in the corner, no file");
    wait_ms(5000);
    gt5_menu_vk_swapchain_usage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    left_over = 0;
    key(SDL_SCANCODE_F8);
    const unsigned said = wait_ms(1200, "shot_said");
    check(left_over == 0 && shots().size() == 1u && is_the_game(shots()[0]), "F8 saves the picture as a PNG, every pixel the game's");
    check(said > 100u, "and a word in the corner says so");
    key(SDL_SCANCODE_F8); wait_ms(1200);
    check(shots().size() == 2u && is_the_game(shots()[0]) && is_the_game(shots()[1]), "again while that word is up: it isn't in the picture");
    key(SDL_SCANCODE_F8); key(SDL_SCANCODE_F8);
    check(wait_ms(1200) > 100u && shots().size() == 3u, "two presses within a few pictures: one more, and nothing is wrong");
    gt5_menu_set_open(1); wait_ms(200);
    key(SDL_SCANCODE_F8); wait_ms(1200);
    printf("with the menu open: %u files\n", (unsigned)shots().size());
    gt5_menu_set_open(0); wait_ms(300);
    const std::string blocked = "test_shots/file";
    if (FILE* b = fopen(blocked.c_str(), "wb")) fclose(b);
    gt5_setting_set("GT5_SHOT_DIR", blocked.c_str());
    key(SDL_SCANCODE_F8);
    check(wait_ms(1000, "shot_folder") > 100u, "a folder that can't be made: a word in the corner");
    wait_ms(5000);
    std::filesystem::remove_all("test_shots");

    // the window: F11 and Alt+Enter, the row, the size
    const auto full = [] { return (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP; };
    gt5_setting_set("GT5_LAUNCH_WINDOW", "windowed"); wait_ms(60);
    int w0 = 0, h0 = 0, w1 = 0, h1 = 0;
    SDL_GetWindowSize(win, &w0, &h0);
    left_over = 0;
    key(SDL_SCANCODE_F11); wait_ms(60);
    check(full() && value("GT5_LAUNCH_WINDOW") == "borderless" && left_over == 0, "F11: full screen, and the setting says so");
    key(SDL_SCANCODE_F11); wait_ms(60);
    SDL_GetWindowSize(win, &w1, &h1);
    check(!full() && value("GT5_LAUNCH_WINDOW") == "windowed" && w1 == w0 && h1 == h0, "F11 again: the window as it was");
    for (int up = 0; up < 2; up++) {
        SDL_Event e; memset(&e, 0, sizeof e);
        e.type = up ? SDL_KEYUP : SDL_KEYDOWN; e.key.windowID = SDL_GetWindowID(win); e.key.state = up ? SDL_RELEASED : SDL_PRESSED;
        e.key.keysym.scancode = SDL_SCANCODE_RETURN; e.key.keysym.sym = SDLK_RETURN; e.key.keysym.mod = KMOD_LALT;
        SDL_PushEvent(&e); picture(); picture();
    }
    wait_ms(60);
    check(full(), "Alt+Enter does the same");
    gt5_setting_set("GT5_LAUNCH_WINDOW", "windowed"); wait_ms(60);
    gt5_setting_set("PS3_WINDOW_SIZE", "1600x900"); wait_ms(60);
    SDL_GetWindowSize(win, &w1, &h1);
    check(!full() && w1 == 1600 && h1 == 900, "Window size counts at once");
    gt5_setting_set("PS3_WINDOW_SIZE", ""); SDL_SetWindowSize(win, w0, h0); wait_ms(60);

    // quitting
    key(SDL_SCANCODE_ESCAPE);
    check(!quit && wait_ms(100, "menu_quit") > 1000u, "Esc asks \"Quit the game?\"");
    press(CIRCLE);
    check(!quit && wait_ms(300) == 0, "No goes back to the game");
    window_event(SDL_WINDOWEVENT_CLOSE);
    SDL_Event q; memset(&q, 0, sizeof q); q.type = SDL_QUIT; SDL_PushEvent(&q);      // SDL's own, behind the last window's close
    picture();
    check(!quit && wait_ms(100) > 1000u, "the window's X asks too");
    press(LEFT); press(CROSS);
    wait_ms(60);
    check(quit, "Yes ends the game");
    quit = false;
    SDL_PushEvent(&q); picture();
    check(quit, "a signal (Ctrl+C) ends it without a question");

    vkDeviceWaitIdle(dev);
    gt5_menu_vk_shutdown();
    remove("test_menu.sh");
    printf("%s\n", s_bad ? "FAILED" : "ok");
    fflush(stdout);
    _Exit(s_bad);
}
