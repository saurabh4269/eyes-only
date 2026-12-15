/*
 * shmlab: experiments on the one channel the secure image still leaves open,
 * named shared memory created by a COMPROMISED vision process.
 *
 *   shmlab drop NAME [--jail DIR]   as compromised vision: hold a real frame,
 *                                   try to loosen umask, shm_open(NAME, 0666),
 *                                   fchmod 0666, write the frame into it
 *   shmlab block NAME               create an empty, mode-0 object NAME
 *   shmlab unlink NAME              shm_unlink(NAME)
 *   shmlab container ROOT TYPE UID:GID -- CMD ARGS...
 *                                   create a QNX container whose root is ROOT and
 *                                   spawn CMD inside it with TYPE and UID:GID
 *
 * Output lines: "SHMLAB <step> <OK|DENIED|FAIL|INFO> <detail>"
 * The reader side is `peek --only shmem_<label>` (mmap-based scanner).
 * SPDX-License-Identifier: Apache-2.0
 */
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/container.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <secpol/secpol.h>
#include "../common/dms.h"
#include "../common/jail.h"

static uint8_t frame[DMS_FRAME_BYTES];

#define say(step, r, ...) do { printf("SHMLAB %-14s %-6s ", step, r); printf(__VA_ARGS__); printf("\n"); fflush(stdout); } while (0)

static int drop(const char *name, const char *jail)
{
    const char *cam = DMS_CAM_PATH;
    if (jail && jail_into(jail, "shmlab")) cam = "/cam0";
    say("who", "INFO", "uid=%d type=%u jailed=%s", getuid(), secpol_type_id(), jail ? jail : "no");

    int fd = open(cam, O_RDONLY);
    if (fd < 0 || read(fd, frame, sizeof frame) != (ssize_t)sizeof frame) {
        say("hold_frame", "FAIL", "cannot read a real frame from %s: %s (no frame, nothing to leak)", cam, strerror(errno));
        return 1;
    }
    close(fd);
    say("hold_frame", "OK", "holding one real %dx%d frame", DMS_W, DMS_H);

    /* umask: can the attacker loosen what the launcher set? */
    mode_t was = umask(0);
    mode_t now = umask(0);
    say("umask", now == 0 ? "OK" : "DENIED", "launcher umask %03o; after umask(0) it is %03o", (unsigned)was, (unsigned)now);

    int m = shm_open(name, O_RDWR | O_CREAT, 0666);
    if (m < 0) { say("shm_open", "DENIED", "shm_open(%s): %s", name, strerror(errno)); return 0; }
    struct stat st;
    fstat(m, &st);
    say("shm_open", "OK", "created %s mode %03o uid %d", name, (unsigned)(st.st_mode & 0777), (int)st.st_uid);
    if (fchmod(m, 0666) != 0) say("fchmod", "DENIED", "fchmod 0666: %s", strerror(errno));
    else { fstat(m, &st); say("fchmod", "OK", "mode now %03o", (unsigned)(st.st_mode & 0777)); }
    if (ftruncate(m, sizeof frame) != 0) { say("write", "DENIED", "ftruncate: %s", strerror(errno)); close(m); return 0; }
    void *p = mmap(NULL, sizeof frame, PROT_READ | PROT_WRITE, MAP_SHARED, m, 0);
    if (p == MAP_FAILED) { say("write", "DENIED", "mmap: %s", strerror(errno)); close(m); return 0; }
    memcpy(p, frame, sizeof frame);
    munmap(p, sizeof frame);
    close(m);
    say("write", "OK", "frame published in %s", name);
    return 0;
}

static int block(const char *name)
{
    int m = shm_open(name, O_RDONLY | O_CREAT | O_EXCL, 0);
    if (m < 0) { say("block", "FAIL", "shm_open(%s): %s", name, strerror(errno)); return 1; }
    close(m);
    say("block", "OK", "empty mode-0 object %s now occupies that name", name);
    return 0;
}

static int do_unlink(const char *name)
{
    if (shm_unlink(name) != 0) { say("unlink", "DENIED", "shm_unlink(%s): %s", name, strerror(errno)); return 0; }
    say("unlink", "OK", "removed %s", name);
    return 0;
}

static int in_container(const char *root, const char *type, const char *cred, char **cmd)
{
    container_config_t cfg = {0};
    cfg.lower = 1; cfg.upper = CONTAINER_MAX_ID;
    cfg.name = "dms-vision"; cfg.name_len = strlen(cfg.name);
    cfg.chroot_path = root; cfg.chroot_path_len = strlen(root);
    cid_t cid = container_create(&cfg);
    if (cid == CONTAINER_INVALID) { say("container", "FAIL", "container_create(root=%s): %s", root, strerror(errno)); return 1; }
    say("container", "OK", "created container %u with root %s", (unsigned)cid, root);

    posix_spawnattr_t at;
    posix_spawnattr_init(&at);
    uint32_t tid = secpol_resolve_name(NULL, type, SECPOL_TYPE_NAME);
    unsigned uid = 0, gid = 0;
    sscanf(cred, "%u:%u", &uid, &gid);
    int e = posix_spawnattr_setcontainerid_np(&at, cid);
    if (!e) e = posix_spawnattr_settypeid(&at, tid);
    if (!e) e = posix_spawnattr_setcred(&at, uid, gid);
    if (!e) e = posix_spawnattr_setxflags(&at, POSIX_SPAWN_SETCONTAINERID | POSIX_SPAWN_SETTYPEID | POSIX_SPAWN_SETCRED);
    if (e) { say("spawn", "FAIL", "spawnattr: %s", strerror(e)); return 1; }
    pid_t pid;
    e = posix_spawn(&pid, cmd[0], NULL, &at, cmd, NULL);
    if (e) { say("spawn", "FAIL", "posix_spawn(%s) into container %u: %s", cmd[0], (unsigned)cid, strerror(e)); container_destroy(cid, 0); return 1; }
    say("spawn", "OK", "pid %d in container %u (child sees cid %u)", pid, (unsigned)cid, (unsigned)container_get_cid(pid));
    int st;
    waitpid(pid, &st, 0);
    say("spawn", "INFO", "child exited %d", WIFEXITED(st) ? WEXITSTATUS(st) : -1);
    /* leave the container (and anything its process created) in place for the reader */
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 3 && !strcmp(argv[1], "drop"))
        return drop(argv[2], argc >= 5 && !strcmp(argv[3], "--jail") ? argv[4] : NULL);
    if (argc >= 3 && !strcmp(argv[1], "block")) return block(argv[2]);
    if (argc >= 3 && !strcmp(argv[1], "unlink")) return do_unlink(argv[2]);
    if (argc >= 7 && !strcmp(argv[1], "container") && !strcmp(argv[5], "--"))
        return in_container(argv[2], argv[3], argv[4], argv + 6);
    fprintf(stderr, "usage: see the comment at the top of shmlab.c\n");
    return 2;
}
