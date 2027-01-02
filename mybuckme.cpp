// My BuckMe 2B: raises one story-tier cap so checking totals $2,000,000,000 in Chapter 4.
// Also tries to raise the $20,000 pocket limit. Game 1.0.2.1 only. Addresses and table layout learned from p0nx77's Unlimited BuckMe Capacity.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vise.h>

namespace {
constexpr uintptr_t kCatalog = 0x0ABB75A0;
constexpr uint32_t kCash = 0x7C407083, kSlot = 0x006854CF;
constexpr int64_t kPocketVanilla = 20000;
constexpr int64_t kVanilla = 15000;                                  // Chapter 1 slot
constexpr int64_t kNew = 2000000000LL - 2000000LL + kVanilla;        // other tiers add the rest

const vise_host_api_v1* host;
vise_handle_t tick;
uintptr_t image;
bool done;

vise_str_view_t view(const char* s) { return {s, strlen(s)}; }
void say(const char* s) { host->log(host->ctx, VISE_LOG_INFO, view(s)); }

template <class T> bool read(uintptr_t a, T& v) {
    SIZE_T n = 0;
    return a >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), (const void*)a, &v, sizeof v, &n) && n == sizeof v;
}

void VISE_CALL onTick(void*, double) {
    if (done) return;
    uintptr_t cat = 0, rows = 0, limits = 0;
    uint16_t count = 0, size = 0;
    if (!read(image + kCatalog, cat) || !read(cat + 0x58, rows) || !read(cat + 0x60, count)) return;
    for (uint16_t i = 0; i < count; ++i) {
        uintptr_t row = rows + i * 0x68;
        uint32_t id = 0;
        if (!read(row, id) || id != kCash) continue;
        if (!read(row + 0x48, limits) || (limits & 7) || !read(row + 0x50, size) || size != 24) return;
        // Verify the bank entry before touching either cap on either image.
        uintptr_t bankEntry = 0;
        for (int j = 0; j < size; ++j) {
            uintptr_t e = limits + j * 16;
            uint32_t slot = 0;
            if (!read(e + 8, slot)) return;
            if (slot != kSlot) continue;
            if (bankEntry) {
                say("MyBuckMe: duplicate bank slot. Limits unchanged.");
                done = true;
                return;
            }
            bankEntry = e;
        }
        if (!bankEntry) return;
        int64_t bankCap = 0;
        if (!read(bankEntry, bankCap)) return;
        if (bankCap != kVanilla && bankCap != kNew) {
            done = true;
            say("MyBuckMe: unexpected bank cap. Limits unchanged.");
            return;
        }
        MEMORY_BASIC_INFORMATION page{};
        if (!VirtualQuery((void*)limits, &page, sizeof page) ||
            page.State != MEM_COMMIT || page.Protect != PAGE_READWRITE ||
            (uintptr_t)page.BaseAddress + page.RegionSize - limits < size * 16u) return;
        done = true;
        uintptr_t pocket[24];
        int pockets = 0;
        bool bank = false;
        for (int j = 0; j < size; ++j) {
            uintptr_t e = limits + j * 16;
            int64_t cap = 0;
            uint32_t slot = 0;
            if (!read(e, cap) || !read(e + 8, slot)) continue;
            char line[96];
            snprintf(line, sizeof line, "MyBuckMe: entry %d slot %08X cap %lld", j, slot, (long long)cap);
            say(line);
            if (e == bankEntry && slot == kSlot && cap == kVanilla)
                bank = InterlockedCompareExchange64((volatile LONG64*)e, kNew, kVanilla) == kVanilla;
            else if (slot != kSlot && cap == kPocketVanilla)
                pocket[pockets++] = e;
        }
        say(bank ? "MyBuckMe: BuckMe limit raised." : "MyBuckMe: BuckMe limit NOT changed.");
        if (pockets == 1 || pockets == 2) {  // share 2B so the total cannot overflow
            int ok = 0;
            for (int k = 0; k < pockets; ++k)
                ok += InterlockedCompareExchange64((volatile LONG64*)pocket[k], 2000000000LL / pockets,
                                                   kPocketVanilla) == kPocketVanilla;
            say(ok == pockets ? "MyBuckMe: pocket limit raised." : "MyBuckMe: pocket limit write failed.");
        } else {
            say("MyBuckMe: no clear $20,000 pocket entry. Pocket unchanged, send vise.log.");
        }
        return;
    }
}
}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* h, vise_plugin_info_v1* info) {
    if (!h || !info || h->abi_major != VISE_ABI_MAJOR || h->abi_minor < 2 ||
        h->size < offsetof(vise_host_api_v1, target_image) + sizeof(h->target_image)) return VISE_ERR_ABI_MISMATCH;
    vise_target_image_info_v1 img{};
    img.size = sizeof img;
    if (h->target_image(h->ctx, &img) != VISE_OK || !img.base_address ||
        (img.image_size != 0x0B06D000 && img.image_size != 0x0B073000) ||
        img.coff_timestamp != 0x6AF783D4) return VISE_ERR_NOT_SUPPORTED;
    host = h;
    image = img.base_address;
    if (img.image_size == 0x0B073000)
        say("MyBuckMe: VODKA Continued 1.0.2.1 alternate image detected.");
    done = false;
    auto r = h->register_tick(h->ctx, onTick, nullptr, &tick);
    if (r != VISE_OK) return r;
    *info = {sizeof(*info), VISE_ABI_MAJOR, 2, view("My BuckMe 2B"), view("0.2.0"), view("me")};
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* h) {
    if (h == host) h->unregister_tick(h->ctx, tick);
}
