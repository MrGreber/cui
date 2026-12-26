#include <utils.h>
#include <debugger.h>

#if defined(WINDOWS)
#include <windows.h>
#elif defined(LINUX)
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

byte* map_file(const char* path, u64* size) {
    if (!path || !size) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter '%s'.", !path ? "path" : "size");
        return NULL;
    }
    
#if defined(WINDOWS)
    HANDLE file_handle = CreateFileA(
        path, 
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (file_handle == INVALID_HANDLE_VALUE) {
        u32 error_code = GetLastError();
        void* error_msg;
        if (FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            error_code, 
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), 
            (char*)&error_msg,
            0, NULL) == 0) {
            logError(ERR_FILE_OPEN, "Failed to map file %s.", path);
            return NULL;
        }

        logError(ERR_FILE_OPEN, "Failed to open file %s with error %s.", path, error_msg);
        LocalFree(error_msg);
        return NULL;
    }

    LARGE_INTEGER _size;
    if (!GetFileSizeEx(file_handle, &_size)) {
        CloseHandle(file_handle);

        u32 error_code = GetLastError();
        void* error_msg;
        if (FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            error_code, 
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), 
            (char*)&error_msg,
            0, NULL) == 0) {
            logError(ERR_FILE_OPEN, "Failed to map file %s.", path);
            return NULL;
        }

        logError(ERR_FILE_READ, "Failed to get file %s size with error %s.", path, error_msg);
        LocalFree(error_msg);
        return NULL;
    }
    
    HANDLE map_handle = CreateFileMappingA(file_handle, NULL, PAGE_READONLY, 0, 0, NULL);
    if (!map_handle) {
        CloseHandle(file_handle);

        u32 error_code = GetLastError();
        void* error_msg;
        if (FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            error_code, 
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), 
            (char*)&error_msg,
            0, NULL) == 0) {
            logError(ERR_FILE_OPEN, "Failed to map file %s.", path);
            return NULL;
        }

        logError(ERR_FILE_READ, "Failed to map file %s with error %s.", path, error_msg);
        LocalFree(error_msg);
        return NULL;
    }

    byte* ptr = MapViewOfFile(map_handle, FILE_MAP_READ, 0, 0, 0);
    if (!ptr) {
        CloseHandle(map_handle);
        CloseHandle(file_handle);
        
        u32 error_code = GetLastError();
        void* error_msg;
        if (FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            error_code, 
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), 
            (char*)&error_msg,
            0, NULL) == 0) {
            logError(ERR_FILE_OPEN, "Failed to map file %s.", path);
            return NULL;
        }

        logError(ERR_FILE_READ, "Failed to read file %s with error %s.", path, error_msg);
        LocalFree(error_msg);
        return NULL;
    }

    *size = (u64)_size.QuadPart;
    CloseHandle(map_handle);
    CloseHandle(file_handle);
#else
    int file_desc = open(path, O_RDONLY);
    if (file_desc == -1) {
        logError(ERR_FILE_OPEN, "Failed to open file %s with error %s.", path, strerror(errno));
        return NULL;
    }w

    struct stat _size;
    if (fstat(file_desc, &_size) == -1) {
        close(file_desc);
        logError(ERR_FILE_READ, "Failed to get file %s size with error %s.", path, strerror(errorno));
        return NULL;
    }

    if (_size.st_size == 0) {
        close(file_desc);
        logWarn(ERR_FILE_READ, "%s is empty.", path);
        return NULL;
    }

    byte* ptr = mmap(NULL, (size_t)_size.st_size, PROT_READ, MAP_PRIVATE, file_desc, 0);
    if (ptr == MAP_FAILED) {
        close(file_desc);
        logError(ERR_FILE_READ, "Failed to read file %s with error %s.", path, strerror(errno));
        return NULL;
    }

    *size = (u64)_size.st_size;
    close(file_desc);
#endif

    return ptr;
}


#if defined(WINDOWS)
void unmap_file(void* addr) {
    UnmapViewOfFile(addr);
}
#else
void unmap_file(void* addr, u64 size) {
    munmap(addr, size);
}
#endif

static u64 mem_table[__MEMTAG_TAGS__] = { 0 };
static char* mem_table_labels[__MEMTAG_TAGS__] = {
    [MEMTAG_BYTE] = "byte",
    [MEMTAG_SHADER] = "shader",
    [MEMTAG_VERTEX_ARRAY] = "vertex array",
    [MEMTAG_VERTEX_ARRAY_ELEMENT] = "vertex array element"
};

typedef struct memory_header {
    u64 size;
    u32 flags;
    mem_tag_t tag;
} mem_hdr_t;

void* tag_malloc(u64 size, mem_tag_t tag, u32 flags) {
    if (!size || tag >= __MEMTAG_TAGS__) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter%s.", !size ? ", 'size' is 0" : ", 'tag' is invalid");
        return NULL;
    }

    void* addr = (flags & MEM_FLAG_IS_ZERO) ? calloc(1, size + sizeof(mem_hdr_t)) : malloc(size + sizeof(mem_hdr_t));
    if (!addr) {
        logError(ERR_HEAP_ALLOC, "Failed to allocate %d bytes for tag %s.", size, mem_table_labels[tag]);
        return NULL;
    }
    mem_table[tag] += size;

    mem_hdr_t hdr = {
        .size = size,
        .flags = flags,
        .tag = tag
    };
    memcpy(addr, &hdr, sizeof(mem_hdr_t));
    return (byte*)addr + sizeof(mem_hdr_t);
}

void* tag_realloc(void* addr, u64 size) {
    if (!addr || !size) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter%s.", !addr ? ", 'addr' is 0x0" : ", 'size' is 0");
        return NULL;
    }
    
    addr = (byte*)addr - sizeof(mem_hdr_t);

    mem_hdr_t hdr;
    memcpy(&hdr, addr, sizeof(mem_hdr_t));
    
    void* new_addr = realloc(addr, size);
    if (!new_addr) {
        logError(ERR_HEAP_REALLOC, "Failed to reallocate %d bytes for tag %s.", size, mem_table_labels[hdr.tag]);
        return NULL;
    }
    if (hdr.flags & MEM_FLAG_IS_ZERO) memset((byte*)new_addr + hdr.size, 0, size - hdr.size);
    mem_table[hdr.tag] += size >= hdr.size ? size - hdr.size : hdr.size - size;

    memcpy(new_addr, &size, sizeof(u64));
    return (byte*)new_addr + sizeof(mem_hdr_t);
}

void tag_free(void* addr) {
    if (!addr) {
        logWarn(ERR_INVALID_PARAM, "Invalid parameter 'addr' is 0x0.");
        return;
    }
    addr = (byte*)addr - sizeof(mem_hdr_t);

    mem_hdr_t hdr;
    memcpy(&hdr, addr, sizeof(mem_hdr_t));
    free(addr);
    
    mem_table[hdr.tag] -= hdr.size;
}
