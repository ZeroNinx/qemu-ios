/* A NAND program reached through CDMA MMIO must keep the BQL through both
 * the old-page read and the write. Ordinary pages may still release it.
 *
 * SLICE include/qemu/mem-reentrancy.h file
 * SLICE hw/arm/nand-image.c fn nand_disk_enable_unlocked_io nand_disk_pio_maybe_unlocked
 * VARIANT -DUNLOCKED=1
 * VARIANT -DUNLOCKED=0
 */
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct NANDDisk {
    const struct MemReentrancyGuard *io_guard;
} NANDDisk;

static bool current_cpu = true, locked = true;
static unsigned drops;
static int io_result;
static bool expected_lock;

static bool bql_locked(void)
{
    return locked;
}

static void bql_unlock(void)
{
    assert(locked);
    locked = false;
    drops++;
}

static void bql_lock(void)
{
    assert(!locked);
    locked = true;
}

static int nand_disk_pio(int fd, void *buf, uint32_t len, uint64_t offset, bool write)
{
    assert(locked == expected_lock);
    return io_result;
}

#include "slice.h"

static void check_page(NANDDisk *disk, bool release)
{
    bool before = locked;
    expected_lock = before && !(release && UNLOCKED);
    for (int write = 0; write <= 1; write++) {
        for (int fail = 0; fail <= 1; fail++) {
            unsigned old = drops;
            io_result = fail ? -EIO : 0;
            assert(nand_disk_pio_maybe_unlocked(disk, 0, NULL, 1, 0, write) == io_result);
            assert(locked == before);
            assert(drops == old + (release && UNLOCKED));
        }
    }
}

int main(void)
{
    NANDDisk disk = { 0 }, other = { 0 };
    MemReentrancyGuard guard = { 0 };

    setenv("LT_NAND_IO_UNLOCKED", UNLOCKED ? "on" : "off", 1);
    nand_disk_enable_unlocked_io(&disk, &guard);
    check_page(&other, false);
    check_page(&disk, true);
    guard.engaged_in_io = true;
    check_page(&disk, false);
    assert(guard.engaged_in_io);
    guard.engaged_in_io = false;
    check_page(&disk, true);
    current_cpu = false;
    check_page(&disk, false);
    current_cpu = true;
    locked = false;
    check_page(&disk, false);
    return 0;
}
