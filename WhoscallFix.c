// WhoscallFix: lets Whoscall start on iOS 16 with Encore Lite.
//
// Whoscall asks IdentityLookup's LiveCallerIDLookupManager (iOS 18) for the state of
// its Live Caller ID extension at launch. iOS 16 has no such type and Encore Lite 0.6.0
// leaves the imports NULL, so the first call jumps to address 0.
//
// This finds the import slots of the main program by symbol name and points them at
// small implementations (LiveCallerID.S) that answer "the extension is disabled".
// Nothing is hooked, so neither Substrate nor ElleKit is linked. No offsets are used.
#include <CoreFoundation/CoreFoundation.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach/mach.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef WHOSCALLFIX_VERSION
#define WHOSCALLFIX_VERSION "dev"
#endif

#define STATUS  "_$s14IdentityLookup04CallB15ExtensionStatusO"
#define MANAGER "_$s14IdentityLookup25LiveCallerIDLookupManagerC"

extern const char wf_status_accessor[], wf_status_equal[], wf_status_enabled[];
extern const char wf_manager_accessor[], wf_manager_shared[], wf_manager_status[], wf_async_unavailable[];
extern const char wf_status_descriptor[];

typedef struct { const char *name; const void *value; } Import;

// These six share one type layout, so they are replaced together or not at all.
static const Import kSync[] = {
    {STATUS "Ma", wf_status_accessor},                    // type metadata accessor
    {STATUS "2eeoiySbAC_ACtFZ", wf_status_equal},         // static ==
    {STATUS "7enabledyA2CmFWC", wf_status_enabled},       // tag of .enabled
    {MANAGER "Ma", wf_manager_accessor},                  // type metadata accessor
    {MANAGER "6sharedACvgZ", wf_manager_shared},          // static shared
    {MANAGER "6status26forExtensionWithIdentifierAA04CallbI6StatusOSS_tFTj", wf_manager_status},
};
// Async functions. Encore Lite gives these a stand-in already; only filled when still NULL.
static const Import kAsync[] = {
    {MANAGER "12openSettingsyyYaKFTjTu", wf_async_unavailable},
    {MANAGER "5reset26forExtensionWithIdentifierySS_tYaKFTjTu", wf_async_unavailable},
    {MANAGER "20refreshPIRParameters26forExtensionWithIdentifierySS_tYaKFTjTu", wf_async_unavailable},
    {MANAGER "23refreshExtensionContext03forH14WithIdentifierySS_tYaKFTjTu", wf_async_unavailable},
};
enum { kSyncCount = sizeof kSync / sizeof *kSync, kAsyncCount = sizeof kAsync / sizeof *kAsync };

// ---- Metadata of the status enum ----------------------------------------------------
// A Swift value witness table with the extra entries an enum has.
typedef struct {
    const void *functions[8];       // buffer copy, destroy, copies, takes, single payload tags
    size_t size, stride;
    uint32_t flags, extraInhabitants;
    const void *getEnumTag, *projectEnumData, *injectEnumTag;
} EnumWitnesses;
_Static_assert(offsetof(EnumWitnesses, size) == 0x40, "size");
_Static_assert(offsetof(EnumWitnesses, flags) == 0x50, "flags");
_Static_assert(offsetof(EnumWitnesses, injectEnumTag) == 0x68, "inject");

extern const char wf_int8_witnesses[] __asm__("_$sBi8_WV");    // Builtin.Int8, also one plain byte

static EnumWitnesses gWitnesses;
// Swift's metadata pointer addresses `kind`; the witness table pointer sits just before it.
struct { const EnumWitnesses *witnesses; uintptr_t kind; const void *descriptor; } wf_status_storage
    __attribute__((visibility("hidden"))) = {&gWitnesses, 0x201, wf_status_descriptor};

static uint32_t enumTag(const uint8_t *value, const void *type) { (void)type; return *value; }
static void projectEnumData(uint8_t *value, const void *type) { (void)value; (void)type; }
static void injectEnumTag(uint8_t *value, uint32_t tag, const void *type) { (void)type; *value = (uint8_t)tag; }

static void prepareWitnesses(void) {
    memcpy(&gWitnesses, wf_int8_witnesses, offsetof(EnumWitnesses, getEnumTag));
    gWitnesses.flags |= 0x00200000;                            // has enum witnesses
    gWitnesses.getEnumTag = (const void *)enumTag;
    gWitnesses.projectEnumData = (const void *)projectEnumData;
    gWitnesses.injectEnumTag = (const void *)injectEnumTag;
}

// Thrown by the async functions. An NSError is a valid Swift `any Error`; the caller owns it.
__attribute__((visibility("hidden"))) CFErrorRef wf_make_error(void) {
    const void *keys[] = {kCFErrorLocalizedDescriptionKey};
    const void *values[] = {CFSTR("Live Caller ID Lookup requires iOS 18 or later.")};
    return CFErrorCreateWithUserInfoKeysAndValues(NULL, CFSTR("com.h4x.whoscallfix"), 1, keys, values, 1);
}

// ---- Import slots -------------------------------------------------------------------
typedef struct {
    intptr_t slide;
    const struct nlist_64 *symbols; uint32_t symbolCount;
    const char *strings; uint32_t stringSize;
    const uint32_t *indirect; uint32_t indirectCount;
} Tables;

static bool readTables(const struct mach_header_64 *mh, Tables *t) {
    const struct segment_command_64 *linkedit = NULL; const struct symtab_command *symtab = NULL;
    const struct dysymtab_command *dysymtab = NULL; bool haveText = false;
    const struct load_command *lc = (const void *)(mh + 1);
    for (uint32_t i = 0; i < mh->ncmds; i++, lc = (const void *)((const char *)lc + lc->cmdsize)) {
        if (lc->cmd == LC_SEGMENT_64) {
            const struct segment_command_64 *seg = (const void *)lc;
            if (!strcmp(seg->segname, SEG_LINKEDIT)) linkedit = seg;
            if (!strcmp(seg->segname, SEG_TEXT)) { t->slide = (intptr_t)mh - (intptr_t)seg->vmaddr; haveText = true; }
        } else if (lc->cmd == LC_SYMTAB) symtab = (const void *)lc;
        else if (lc->cmd == LC_DYSYMTAB) dysymtab = (const void *)lc;
    }
    if (!haveText || !linkedit || !symtab || !dysymtab) return false;
    const char *base = (const char *)(linkedit->vmaddr + t->slide - linkedit->fileoff);
    t->symbols = (const void *)(base + symtab->symoff); t->symbolCount = symtab->nsyms;
    t->strings = base + symtab->stroff; t->stringSize = symtab->strsize;
    t->indirect = (const void *)(base + dysymtab->indirectsymoff); t->indirectCount = dysymtab->nindirectsyms;
    return true;
}

typedef void (*SlotVisitor)(const char *name, void **slot, void *context);

static void visitSlots(const struct mach_header_64 *mh, const Tables *t, SlotVisitor visit, void *context) {
    const struct load_command *lc = (const void *)(mh + 1);
    for (uint32_t i = 0; i < mh->ncmds; i++, lc = (const void *)((const char *)lc + lc->cmdsize)) {
        if (lc->cmd != LC_SEGMENT_64) continue;
        const struct segment_command_64 *seg = (const void *)lc;
        const struct section_64 *sect = (const void *)(seg + 1);
        for (uint32_t s = 0; s < seg->nsects; s++, sect++) {
            uint32_t type = sect->flags & SECTION_TYPE;
            if (type != S_NON_LAZY_SYMBOL_POINTERS && type != S_LAZY_SYMBOL_POINTERS) continue;
            void **slots = (void **)(sect->addr + t->slide);
            for (uint64_t n = 0; n < sect->size / sizeof(void *); n++) {
                if (sect->reserved1 + n >= t->indirectCount) break;
                uint32_t index = t->indirect[sect->reserved1 + n];
                if (index & (INDIRECT_SYMBOL_LOCAL | INDIRECT_SYMBOL_ABS) || index >= t->symbolCount) continue;
                uint32_t at = t->symbols[index].n_un.n_strx;
                if (at < t->stringSize) visit(t->strings + at, &slots[n], context);
            }
        }
    }
}

static bool writeSlot(void **slot, const void *value) {
    // An unpatched program has these pages read-only; they are made private and writable first.
    if (vm_protect(mach_task_self(), (vm_address_t)slot, sizeof *slot, false,
                   VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY) != KERN_SUCCESS) return false;
    *slot = (void *)value;
    return true;
}

typedef struct { void **sync[kSyncCount], **async[kAsyncCount]; } Found;

static void collect(const char *name, void **slot, void *context) {
    Found *found = context;
    if (strncmp(name, "_$s14IdentityLookup", 19)) return;
    for (int i = 0; i < kSyncCount; i++) if (!strcmp(name, kSync[i].name)) found->sync[i] = slot;
    for (int i = 0; i < kAsyncCount; i++) if (!strcmp(name, kAsync[i].name)) found->async[i] = slot;
}

// ---- Log: <data container>/Library/WhoscallFix.log, previous launch in WhoscallFix-prev.log
static int openLog(void) {
    const char *home = getenv("HOME"); char path[1024], previous[1024];
    if (!home || snprintf(path, sizeof path, "%s/Library/WhoscallFix.log", home) >= (int)sizeof path) return -1;
    if (snprintf(previous, sizeof previous, "%s/Library/WhoscallFix-prev.log", home) < (int)sizeof previous) rename(path, previous);
    return open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0644);
}

static void logMissing(const char *name, void **slot, void *context) {
    if (!*slot) dprintf(*(int *)context, "still missing: %s\n", name);
}

__attribute__((constructor)) static void whoscallFix(void) {
    CFBundleRef bundle = CFBundleGetMainBundle();
    CFStringRef identifier = bundle ? CFBundleGetIdentifier(bundle) : NULL;
    if (!identifier || !CFEqual(identifier, CFSTR("gogolook.whoscall"))) return;
    // Installed as a tweak and injected with TrollFools: run only once.
    if (getenv("WHOSCALLFIX_LOADED")) return;
    setenv("WHOSCALLFIX_LOADED", "1", 1);
    const struct mach_header_64 *mh = NULL;
    for (uint32_t i = 0; i < _dyld_image_count(); i++) {
        const struct mach_header *h = _dyld_get_image_header(i);
        if (h && h->magic == MH_MAGIC_64 && h->filetype == MH_EXECUTE) { mh = (const void *)h; break; }
    }
    Tables tables = {0};
    int log = openLog();
    if (log >= 0) dprintf(log, "WhoscallFix " WHOSCALLFIX_VERSION " loaded\n");
    if (!mh || !readTables(mh, &tables)) {
        if (log >= 0) { dprintf(log, "no usable symbol table, nothing changed\n"); close(log); }
        return;
    }
    Found found = {0};
    visitSlots(mh, &tables, collect, &found);

    int present = 0, missing = 0, filled = 0, failed = 0;
    for (int i = 0; i < kSyncCount; i++) if (found.sync[i]) { present++; missing += !*found.sync[i]; }
    if (missing) {
        prepareWitnesses();
        for (int i = 0; i < kSyncCount; i++)
            if (found.sync[i]) { if (writeSlot(found.sync[i], kSync[i].value)) filled++; else failed++; }
    }
    for (int i = 0; i < kAsyncCount; i++)
        if (found.async[i] && !*found.async[i]) { if (writeSlot(found.async[i], kAsync[i].value)) filled++; else failed++; }

    if (log >= 0) {
        dprintf(log, "LiveCallerIDLookup: %d imports, %d were NULL, %d slots filled, %d failed\n", present, missing, filled, failed);
        visitSlots(mh, &tables, logMissing, &log);             // where to look if it still crashes
        close(log);
    }
}
