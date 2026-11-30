/* Desktop-SaveStore: kanonischer Kern-Save in einer Slot-Datei. Das Schreiben
   nutzt eine Temp-Datei plus atomaren Ersatz; Fachregeln bleiben im Kern. */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include "save_store.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#define HOST_SAVE_MAX_BYTES (16u * 1024u * 1024u)

static char save_dir[HOST_SAVE_PATH_MAX] = "saves";
static simcore_result_t last_result = SIMCORE_OK;

void host_save_store_set_dir(const char *dir) {
    if (!dir || !*dir) return;
    snprintf(save_dir, sizeof(save_dir), "%s", dir);
}

const char *host_save_store_dir(void) {
    return save_dir;
}

static bool slot_valid(int slot) {
    return slot >= 1 && slot <= HOST_SAVE_SLOTS;
}

bool host_save_store_path(int slot, char *out, size_t cap) {
    if (!out || !cap || !slot_valid(slot)) return false;
    int written = snprintf(out, cap, "%s/slot-%d.sav", save_dir, slot);
    return written > 0 && (size_t)written < cap;
}

static bool make_dir(const char *path) {
#ifdef _WIN32
    if (_mkdir(path) == 0) return true;
#else
    if (mkdir(path, 0777) == 0) return true;
#endif
    return errno == EEXIST;
}

static bool file_exists(const char *path) {
    struct stat info;
    return stat(path, &info) == 0;
}

bool host_save_store_exists(int slot) {
    char path[HOST_SAVE_PATH_MAX];
    return host_save_store_path(slot, path, sizeof(path)) && file_exists(path);
}

static bool replace_file(const char *temp, const char *target) {
#ifdef _WIN32
    return MoveFileExA(temp, target, MOVEFILE_REPLACE_EXISTING
                       | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temp, target) == 0;
#endif
}

static bool sync_file(FILE *file) {
    if (fflush(file) != 0) return false;
#ifdef _WIN32
    return _commit(_fileno(file)) == 0;
#else
    return fsync(fileno(file)) == 0;
#endif
}

static void sync_directory(void) {
#ifndef _WIN32
    int fd = open(save_dir, O_RDONLY);
    if (fd < 0) return;
    (void)fsync(fd);
    close(fd);
#endif
}

static void set_notice(char *notice, size_t cap, const char *text) {
    if (notice && cap) snprintf(notice, cap, "%s", text);
}

bool host_save_store_save_with_abort(const simcore_world_t *world, int slot,
                                     bool abort_before_replace,
                                     char *notice, size_t notice_size) {
    last_result = SIMCORE_ERR_INVALID_ARG;
    if (!world || !slot_valid(slot)) {
        set_notice(notice, notice_size, "Ungueltiger Slot");
        return false;
    }
    char path[HOST_SAVE_PATH_MAX];
    char temp[HOST_SAVE_PATH_MAX + 5];
    if (!host_save_store_path(slot, path, sizeof(path))) return false;
    if (!make_dir(save_dir)) {
        set_notice(notice, notice_size, "Datenverzeichnis fehlt");
        return false;
    }
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    size_t size = 0;
    if (simcore_save_size(world, &size) != SIMCORE_OK
        || size == 0 || size > HOST_SAVE_MAX_BYTES) {
        set_notice(notice, notice_size, "Save-Groesse ungueltig");
        return false;
    }
    uint8_t *buffer = (uint8_t *)malloc(size);
    if (!buffer) {
        set_notice(notice, notice_size, "Speicher voll");
        return false;
    }
    bool ok = simcore_save(world, buffer, size) == SIMCORE_OK;
    FILE *file = ok ? fopen(temp, "wb") : NULL;
    if (!file) {
        free(buffer);
        set_notice(notice, notice_size, "Temp-Datei nicht schreibbar");
        return false;
    }
    ok = fwrite(buffer, 1, size, file) == size && sync_file(file);
    if (fclose(file) != 0) ok = false;
    free(buffer);
    if (!ok) {
        remove(temp);
        set_notice(notice, notice_size, "Schreiben fehlgeschlagen");
        return false;
    }
    if (abort_before_replace) {
        remove(temp);
        last_result = SIMCORE_ERR_INVALID_ARG;
        set_notice(notice, notice_size, "Abbruch vor Ersatz");
        return false;
    }
    if (!replace_file(temp, path)) {
        remove(temp);
        set_notice(notice, notice_size, "Atomarer Ersatz fehlgeschlagen");
        return false;
    }
    sync_directory();
    last_result = SIMCORE_OK;
    char text[64];
    snprintf(text, sizeof(text), "Slot %d gespeichert", slot);
    set_notice(notice, notice_size, text);
    return true;
}

bool host_save_store_save(const simcore_world_t *world, int slot,
                          char *notice, size_t notice_size) {
    return host_save_store_save_with_abort(world, slot, false, notice,
                                           notice_size);
}

bool host_save_store_load(simcore_world_t *world, int slot,
                          char *notice, size_t notice_size) {
    last_result = SIMCORE_ERR_INVALID_ARG;
    if (!world || !slot_valid(slot)) {
        set_notice(notice, notice_size, "Ungueltiger Slot");
        return false;
    }
    char path[HOST_SAVE_PATH_MAX];
    char text[64];
    if (!host_save_store_path(slot, path, sizeof(path))) return false;
    FILE *file = fopen(path, "rb");
    if (!file) {
        snprintf(text, sizeof(text), "Slot %d fehlt", slot);
        set_notice(notice, notice_size, text);
        return false;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        set_notice(notice, notice_size, "Slot nicht lesbar");
        return false;
    }
    long length = ftell(file);
    if (length <= 0 || (unsigned long)length > HOST_SAVE_MAX_BYTES
        || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        set_notice(notice, notice_size, "Save-Groesse ungueltig");
        return false;
    }
    uint8_t *buffer = (uint8_t *)malloc((size_t)length);
    if (!buffer) {
        fclose(file);
        set_notice(notice, notice_size, "Speicher voll");
        return false;
    }
    size_t read = fread(buffer, 1, (size_t)length, file);
    fclose(file);
    if (read != (size_t)length) {
        free(buffer);
        set_notice(notice, notice_size, "Slot nicht lesbar");
        return false;
    }
    last_result = simcore_load(world, buffer, (size_t)length);
    free(buffer);
    if (last_result != SIMCORE_OK) {
        snprintf(text, sizeof(text), "Slot %d beschaedigt", slot);
        set_notice(notice, notice_size, text);
        return false;
    }
    snprintf(text, sizeof(text), "Slot %d geladen", slot);
    set_notice(notice, notice_size, text);
    return true;
}

simcore_result_t host_save_store_last_result(void) {
    return last_result;
}
