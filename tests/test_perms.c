#include "greatest.h"
#include "rss_ipc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

/* Daemons run with umask(0), so the modes asked for are the modes created. */

static unsigned shm_mode(const char *shm_name)
{
    int fd = shm_open(shm_name, O_RDONLY, 0);
    struct stat st;
    unsigned mode = 07777;
    if (fd >= 0 && fstat(fd, &st) == 0)
        mode = st.st_mode & 07777;
    if (fd >= 0)
        close(fd);
    return mode;
}

TEST ctrl_socket_is_owner_only(void)
{
    const char *path = "/tmp/rss_test_perm.sock";
    mode_t old = umask(0);
    rss_ctrl_t *c = rss_ctrl_listen(path);
    umask(old);
    ASSERT(c);
    struct stat st;
    ASSERT_EQ(0, stat(path, &st));
    rss_ctrl_destroy(c);
    ASSERT_EQ_FMT(0600u, (unsigned)(st.st_mode & 07777), "%o");
    PASS();
}

TEST ring_shm_is_owner_only(void)
{
    mode_t old = umask(0);
    rss_ring_t *r = rss_ring_create("t_perm_ring", 8, 4096);
    umask(old);
    ASSERT(r);
    unsigned mode = shm_mode(RSS_RING_SHM_PREFIX "t_perm_ring");
    rss_ring_destroy(r);
    ASSERT_EQ_FMT(0600u, mode, "%o");
    PASS();
}

/* A segment left by an older build in the same boot is reused, not recreated */
TEST ring_reused_shm_is_tightened(void)
{
    mode_t old = umask(0);
    int fd = shm_open(RSS_RING_SHM_PREFIX "t_perm_old", O_CREAT | O_RDWR, 0666);
    ASSERT(fd >= 0);
    close(fd);
    rss_ring_t *r = rss_ring_create("t_perm_old", 8, 4096);
    umask(old);
    ASSERT(r);
    unsigned mode = shm_mode(RSS_RING_SHM_PREFIX "t_perm_old");
    rss_ring_destroy(r);
    ASSERT_EQ_FMT(0600u, mode, "%o");
    PASS();
}

TEST osd_shm_is_owner_only(void)
{
    mode_t old = umask(0);
    rss_osd_shm_t *o = rss_osd_create("t_perm_osd", 16, 16);
    umask(old);
    ASSERT(o);
    unsigned mode = shm_mode("/rss_osd_t_perm_osd");
    rss_osd_destroy(o);
    ASSERT_EQ_FMT(0600u, mode, "%o");
    PASS();
}

TEST osd_reused_shm_is_tightened(void)
{
    mode_t old = umask(0);
    int fd = shm_open("/rss_osd_t_perm_oldosd", O_CREAT | O_RDWR, 0666);
    ASSERT(fd >= 0);
    close(fd);
    rss_osd_shm_t *o = rss_osd_create("t_perm_oldosd", 16, 16);
    umask(old);
    ASSERT(o);
    unsigned mode = shm_mode("/rss_osd_t_perm_oldosd");
    rss_osd_destroy(o);
    ASSERT_EQ_FMT(0600u, mode, "%o");
    PASS();
}

SUITE(perms_suite)
{
    RUN_TEST(ctrl_socket_is_owner_only);
    RUN_TEST(ring_shm_is_owner_only);
    RUN_TEST(ring_reused_shm_is_tightened);
    RUN_TEST(osd_shm_is_owner_only);
    RUN_TEST(osd_reused_shm_is_tightened);
}
