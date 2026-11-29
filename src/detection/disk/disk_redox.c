#include "disk.h"

#include "common/debug.h"
#include "common/io.h"
#include "common/strutil.h"

#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <sys/statvfs.h>

static bool addDisk(
    FFDiskOptions* options,
    FFlist* disks,
    const char* path,
    const char* mountFrom,
    const char* filesystem
) {
    if (options->hideFolders.length && ffDiskMatchesFolderPatterns(&options->hideFolders, path, FF_DISK_FOLDER_SEPARATOR)) {
        return false;
    }

    if (options->hideFS.length && ffStrbufSeparatedContainS(&options->hideFS, filesystem, ':')) {
        return false;
    }

    struct statvfs fs;
    if (statvfs(path, &fs) != 0) {
        FF_DEBUG("statvfs(%s) failed: %s", path, strerror(errno));
        return false;
    }

    FFDisk* disk = FF_LIST_ADD(FFDisk, *disks);
    ffStrbufInitS(&disk->mountFrom, mountFrom);
    ffStrbufInitS(&disk->mountpoint, path);
    ffStrbufInitS(&disk->filesystem, filesystem);
    ffStrbufInit(&disk->name);

    disk->type = FF_DISK_VOLUME_TYPE_REGULAR_BIT;
    disk->createTime = 0;
    disk->filesTotal = 0;
    disk->filesUsed = 0;

    uint64_t blockSize = fs.f_frsize ? (uint64_t) fs.f_frsize : (uint64_t) fs.f_bsize;
    disk->bytesTotal = (uint64_t) fs.f_blocks * blockSize;
    disk->bytesFree = (uint64_t) (options->calcType == FF_DISK_CALC_TYPE_FREE ? fs.f_bfree : fs.f_bavail) * blockSize;

    return true;
}

static void detectRequestedFolders(FFDiskOptions* options, FFlist* disks) {
    const char* path = options->folders.chars;

    while (*path) {
        const char* separator = strchr(path, FF_DISK_FOLDER_SEPARATOR);
        uint32_t length = separator ? (uint32_t) (separator - path) : (uint32_t) strlen(path);

        if (length > 0) {
            FF_STRBUF_AUTO_DESTROY folder = ffStrbufCreate();
            ffStrbufSetNS(&folder, length, path);
            addDisk(options, disks, folder.chars, folder.chars, "unknown");
        }

        if (!separator) {
            break;
        }
        path = separator + 1;
    }
}

const char* ffDetectDisksImpl(FFDiskOptions* options, FFlist* disks) {
    if (options->folders.length > 0) {
        detectRequestedFolders(options, disks);
        return nullptr;
    }

    // Redox exposes registered schemes through the root scheme at /scheme.
    // Probe each scheme with POSIX statvfs; schemes without filesystem statistics
    // are ignored. The memory scheme reports RAM statistics, not a disk volume.
    FF_AUTO_CLOSE_DIR DIR* schemes = opendir("/scheme");
    if (schemes == nullptr) {
        FF_DEBUG("opendir(\"/scheme\") failed: %s", strerror(errno));
        return "opendir(\"/scheme\") failed";
    }

    struct dirent* entry;
    while ((entry = readdir(schemes)) != nullptr) {
        if (entry->d_name[0] == '.' || ffStrEquals(entry->d_name, "memory")) {
            continue;
        }

        FF_STRBUF_AUTO_DESTROY path = ffStrbufCreate();
        ffStrbufSetS(&path, "/scheme/");
        ffStrbufAppendS(&path, entry->d_name);

        FF_STRBUF_AUTO_DESTROY source = ffStrbufCreate();
        ffStrbufAppendF(&source, "scheme:%s", entry->d_name);

        addDisk(options, disks, path.chars, source.chars, entry->d_name);
    }

    return nullptr;
}
