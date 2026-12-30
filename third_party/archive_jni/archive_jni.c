#include <jni.h>
#include <android/log.h>
#include <archive.h>
#include <archive_entry.h>

#include <stdatomic.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define LOG_TAG "NFSPS_ARCHIVE"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static int is_game_root_dir(const char *seg) {
    static const char *const k_dirs[] = {
        "SOUND", "LANGUAGES", "MOVIES", "GLOBAL", "FRONTEND",
        "CARS", "TRACKS", "NIS", "MEMCARD", "SAVE", NULL
    };
    for (int i = 0; k_dirs[i]; i++) {
        if (strcasecmp(seg, k_dirs[i]) == 0) return 1;
    }
    return 0;
}

static int sanitize_rel_path(const char *raw, int strip_wrapper, char *out, size_t cap) {
    if (!raw || !out || cap < 2) return 0;
    char tmp[PATH_MAX];
    size_t len = strlen(raw);
    if (len == 0 || len >= sizeof(tmp)) return 0;

    for (size_t i = 0; i < len; i++) {
        tmp[i] = (raw[i] == '\\') ? '/' : raw[i];
    }
    tmp[len] = '\0';

    /* Split and filter segments (blocks zip-slip '..' and leading '/'). */
    const char *segs[128];
    int nsegs = 0;
    char *p = tmp;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        char *start = p;
        while (*p && *p != '/') p++;
        if (*p) *p++ = '\0';
        if (strcmp(start, ".") == 0) continue;
        if (strcmp(start, "..") == 0) return -1; /* zip-slip */
        if (nsegs < 128) segs[nsegs++] = start;
    }
    if (nsegs == 0) return 0;

    int first = 0;
    if (strip_wrapper) {
        for (int i = 0; i < nsegs; i++) {
            if (is_game_root_dir(segs[i])) {
                first = i;
                break;
            }
        }
    }

    size_t pos = 0;
    for (int i = first; i < nsegs; i++) {
        size_t sl = strlen(segs[i]);
        if (pos + (pos ? 1 : 0) + sl + 1 >= cap) return -1;
        if (pos) out[pos++] = '/';
        memcpy(out + pos, segs[i], sl);
        pos += sl;
    }
    out[pos] = '\0';
    return (pos > 0) ? 1 : 0;
}

static int mkdir_p(const char *path) {
    char tmp[PATH_MAX];
    size_t len = strlen(path);
    if (len == 0 || len >= sizeof(tmp)) return -1;
    memcpy(tmp, path, len + 1);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0775) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0775) != 0 && errno != EEXIST) return -1;
    return 0;
}

static void mkdir_parent(const char *full_path) {
    char tmp[PATH_MAX];
    size_t len = strlen(full_path);
    if (len == 0 || len >= sizeof(tmp)) return;
    memcpy(tmp, full_path, len + 1);
    char *slash = strrchr(tmp, '/');
    if (slash && slash != tmp) {
        *slash = '\0';
        mkdir_p(tmp);
    }
}

/* Returns >= 0 (number of extracted files) on success, or negative error code on failure.
 * Writes human-readable error message into errOut (optional). */
JNIEXPORT jint JNICALL
Java_com_nfsps_online_launcher_MainActivity_nativeExtractArchive(
        JNIEnv *env, jclass cls, jint fd, jstring jDestDir, jboolean stripWrapper, jobjectArray errOut) {
    (void)cls;
    const char *dest_dir = (*env)->GetStringUTFChars(env, jDestDir, NULL);
    if (!dest_dir) return -1;

    char err_msg[256] = {0};
    struct archive *a = archive_read_new();
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);

    if (lseek(fd, 0, SEEK_SET) < 0) {
        /* ignore if non-seekable */
    }
    int r = archive_read_open_fd(a, fd, 65536);
    if (r != ARCHIVE_OK) {
        snprintf(err_msg, sizeof err_msg, "open_fd: %s", archive_error_string(a) ? archive_error_string(a) : "failed");
        LOGE("%s", err_msg);
        archive_read_free(a);
        (*env)->ReleaseStringUTFChars(env, jDestDir, dest_dir);
        if (errOut && (*env)->GetArrayLength(env, errOut) > 0) {
            (*env)->SetObjectArrayElement(env, errOut, 0, (*env)->NewStringUTF(env, err_msg));
        }
        return -2;
    }

    mkdir_p(dest_dir);

    int extracted = 0;
    uint8_t buf[65536];
    struct archive_entry *entry = NULL;

    while ((r = archive_read_next_header(a, &entry)) == ARCHIVE_OK) {
        const char *raw_path = archive_entry_pathname_utf8(entry);
        if (!raw_path) raw_path = archive_entry_pathname(entry);

        char rel[PATH_MAX];
        int ok = sanitize_rel_path(raw_path, stripWrapper ? 1 : 0, rel, sizeof rel);
        if (ok < 0) {
            snprintf(err_msg, sizeof err_msg, "blocked unsafe path: %s", raw_path ? raw_path : "?");
            LOGE("%s", err_msg);
            r = ARCHIVE_FATAL;
            break;
        }
        if (ok == 0) {
            archive_read_data_skip(a);
            continue;
        }

        char full[PATH_MAX];
        int n = snprintf(full, sizeof full, "%s/%s", dest_dir, rel);
        if (n <= 0 || (size_t)n >= sizeof full) {
            snprintf(err_msg, sizeof err_msg, "path too long: %s", rel);
            r = ARCHIVE_FATAL;
            break;
        }

        mode_t ftype = archive_entry_filetype(entry);
        if (ftype == AE_IFDIR) {
            mkdir_p(full);
            continue;
        }
        if (ftype != AE_IFREG) {
            archive_read_data_skip(a);
            continue;
        }

        mkdir_parent(full);
        FILE *fp = fopen(full, "wb");
        if (!fp) {
            snprintf(err_msg, sizeof err_msg, "fopen(%s): errno=%d", rel, errno);
            LOGE("%s", err_msg);
            r = ARCHIVE_FATAL;
            break;
        }

        int write_err = 0;
        for (;;) {
            la_ssize_t nr = archive_read_data(a, buf, sizeof buf);
            if (nr == 0) break;
            if (nr < 0) {
                snprintf(err_msg, sizeof err_msg, "read_data(%s): %s",
                         rel, archive_error_string(a) ? archive_error_string(a) : "error");
                LOGE("%s", err_msg);
                write_err = 1;
                break;
            }
            if (fwrite(buf, 1, (size_t)nr, fp) != (size_t)nr) {
                snprintf(err_msg, sizeof err_msg, "fwrite(%s): errno=%d", rel, errno);
                LOGE("%s", err_msg);
                write_err = 1;
                break;
            }
        }
        fclose(fp);
        if (write_err) {
            r = ARCHIVE_FATAL;
            break;
        }
        extracted++;
    }

    if (r != ARCHIVE_EOF && r != ARCHIVE_OK && err_msg[0] == '\0') {
        snprintf(err_msg, sizeof err_msg, "archive error: %s",
                 archive_error_string(a) ? archive_error_string(a) : "unexpected end");
        LOGE("%s", err_msg);
    }

    archive_read_close(a);
    archive_read_free(a);
    (*env)->ReleaseStringUTFChars(env, jDestDir, dest_dir);

    if (r != ARCHIVE_EOF && r != ARCHIVE_OK) {
        if (errOut && (*env)->GetArrayLength(env, errOut) > 0) {
            (*env)->SetObjectArrayElement(env, errOut, 0, (*env)->NewStringUTF(env, err_msg));
        }
        return -3;
    }

    LOGI("Extracted %d files cleanly to %s", extracted, dest_dir);
    return extracted;
}

static _Atomic int64_t g_extract_bytes = 0;
static _Atomic int g_extract_files = 0;

typedef struct {
    int fd;
    int64_t base;
    int64_t len;
    int64_t pos;
    uint8_t buf[65536];
} SliceCtx;

static la_ssize_t slice_read(struct archive *a, void *client_data, const void **buff) {
    (void)a;
    SliceCtx *s = (SliceCtx *)client_data;
    int64_t rem = s->len - s->pos;
    if (rem <= 0) return 0;
    size_t want = (rem < (int64_t)sizeof(s->buf)) ? (size_t)rem : sizeof(s->buf);
    ssize_t nr = pread(s->fd, s->buf, want, (off_t)(s->base + s->pos));
    if (nr < 0) return -1;
    s->pos += nr;
    *buff = s->buf;
    return (la_ssize_t)nr;
}

static la_int64_t slice_skip(struct archive *a, void *client_data, la_int64_t request) {
    (void)a;
    SliceCtx *s = (SliceCtx *)client_data;
    int64_t rem = s->len - s->pos;
    if (request <= 0) return 0;
    int64_t take = (request < rem) ? request : rem;
    s->pos += take;
    return take;
}

static la_int64_t slice_seek(struct archive *a, void *client_data, la_int64_t offset, int whence) {
    (void)a;
    SliceCtx *s = (SliceCtx *)client_data;
    int64_t np = 0;
    if (whence == SEEK_SET) np = offset;
    else if (whence == SEEK_CUR) np = s->pos + offset;
    else if (whence == SEEK_END) np = s->len + offset;
    else return ARCHIVE_FATAL;
    if (np < 0 || np > s->len) return ARCHIVE_FATAL;
    s->pos = np;
    return np;
}

JNIEXPORT jlong JNICALL
Java_com_nfsps_online_launcher_MainActivity_nativeGetExtractBytes(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jlong)atomic_load(&g_extract_bytes);
}

JNIEXPORT jint JNICALL
Java_com_nfsps_online_launcher_MainActivity_nativeGetExtractFiles(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jint)atomic_load(&g_extract_files);
}

JNIEXPORT jint JNICALL
Java_com_nfsps_online_launcher_MainActivity_nativeExtractArchiveOffset(
        JNIEnv *env, jclass cls, jint fd, jlong offset, jlong length,
        jstring jDestDir, jboolean stripWrapper, jobjectArray errOut) {
    (void)cls;
    atomic_store(&g_extract_bytes, 0);
    atomic_store(&g_extract_files, 0);

    const char *dest_dir = (*env)->GetStringUTFChars(env, jDestDir, NULL);
    if (!dest_dir) return -1;

    char err_msg[256] = {0};
    SliceCtx sctx;
    memset(&sctx, 0, sizeof sctx);
    sctx.fd = fd;
    sctx.base = (int64_t)offset;
    sctx.len = (int64_t)length;
    sctx.pos = 0;

    struct archive *a = archive_read_new();
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    archive_read_set_seek_callback(a, slice_seek);

    int r = archive_read_open2(a, &sctx, NULL, slice_read, slice_skip, NULL);
    if (r != ARCHIVE_OK) {
        snprintf(err_msg, sizeof err_msg, "open_slice: %s",
                 archive_error_string(a) ? archive_error_string(a) : "failed");
        LOGE("%s", err_msg);
        archive_read_free(a);
        (*env)->ReleaseStringUTFChars(env, jDestDir, dest_dir);
        if (errOut && (*env)->GetArrayLength(env, errOut) > 0) {
            (*env)->SetObjectArrayElement(env, errOut, 0, (*env)->NewStringUTF(env, err_msg));
        }
        return -2;
    }

    mkdir_p(dest_dir);

    int extracted = 0;
    uint8_t buf[65536];
    struct archive_entry *entry = NULL;

    while ((r = archive_read_next_header(a, &entry)) == ARCHIVE_OK) {
        const char *raw_path = archive_entry_pathname_utf8(entry);
        if (!raw_path) raw_path = archive_entry_pathname(entry);

        char rel[PATH_MAX];
        int ok = sanitize_rel_path(raw_path, stripWrapper ? 1 : 0, rel, sizeof rel);
        if (ok < 0) {
            snprintf(err_msg, sizeof err_msg, "blocked unsafe path: %s", raw_path ? raw_path : "?");
            r = ARCHIVE_FATAL;
            break;
        }
        if (ok == 0) {
            archive_read_data_skip(a);
            continue;
        }

        char full[PATH_MAX];
        int n = snprintf(full, sizeof full, "%s/%s", dest_dir, rel);
        if (n <= 0 || (size_t)n >= sizeof full) {
            snprintf(err_msg, sizeof err_msg, "path too long: %s", rel);
            r = ARCHIVE_FATAL;
            break;
        }

        mode_t ftype = archive_entry_filetype(entry);
        if (ftype == AE_IFDIR) {
            mkdir_p(full);
            continue;
        }
        if (ftype != AE_IFREG) {
            archive_read_data_skip(a);
            continue;
        }

        mkdir_parent(full);
        FILE *fp = fopen(full, "wb");
        if (!fp) {
            snprintf(err_msg, sizeof err_msg, "fopen(%s): errno=%d", rel, errno);
            r = ARCHIVE_FATAL;
            break;
        }

        int write_err = 0;
        for (;;) {
            la_ssize_t nr = archive_read_data(a, buf, sizeof buf);
            if (nr == 0) break;
            if (nr < 0) {
                snprintf(err_msg, sizeof err_msg, "read_data(%s): %s",
                         rel, archive_error_string(a) ? archive_error_string(a) : "error");
                write_err = 1;
                break;
            }
            if (fwrite(buf, 1, (size_t)nr, fp) != (size_t)nr) {
                snprintf(err_msg, sizeof err_msg, "fwrite(%s): errno=%d", rel, errno);
                write_err = 1;
                break;
            }
            atomic_fetch_add(&g_extract_bytes, nr);
        }
        fclose(fp);
        if (write_err) {
            r = ARCHIVE_FATAL;
            break;
        }
        extracted++;
        atomic_store(&g_extract_files, extracted);
    }

    if (r != ARCHIVE_EOF && r != ARCHIVE_OK && err_msg[0] == '\0') {
        snprintf(err_msg, sizeof err_msg, "archive error: %s",
                 archive_error_string(a) ? archive_error_string(a) : "unexpected end");
    }

    archive_read_close(a);
    archive_read_free(a);
    (*env)->ReleaseStringUTFChars(env, jDestDir, dest_dir);

    if (r != ARCHIVE_EOF && r != ARCHIVE_OK) {
        if (errOut && (*env)->GetArrayLength(env, errOut) > 0) {
            (*env)->SetObjectArrayElement(env, errOut, 0, (*env)->NewStringUTF(env, err_msg));
        }
        return -3;
    }

    LOGI("Extracted %d files (%lld bytes) from slice to %s",
         extracted, (long long)atomic_load(&g_extract_bytes), dest_dir);
    return extracted;
}
