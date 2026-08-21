#ifndef FLASH_STORE_H
#define FLASH_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    FLASH_STORE_OK = 0,
    FLASH_STORE_ERROR_ARGUMENT,
    FLASH_STORE_ERROR_WRITE,
    FLASH_STORE_ERROR_NO_VALID_DATA,
    FLASH_STORE_WARN_REPAIR_FAILED
} FlashStore_Status;

typedef struct {
    bool (*read)(void *context, uint32_t address, uint8_t *output, size_t length);
    bool (*erase)(void *context, uint32_t address, size_t length);
    bool (*program)(void *context, uint32_t address, const uint8_t *data, size_t length);
    void *context;
} FlashStore_IO;

typedef struct {
    const FlashStore_IO *io;
    uint32_t             page_a_address;
    uint32_t             page_b_address;
    size_t               page_size;
} FlashStore_Config;

/* ---- address helpers --------------------------------------------------
 *
 * FlashStore reasons in bytes, but real flash lives in sectors.  These
 * macros keep the A/B layout in sector units so the pair is easy to read
 * and hard to miscompute.  All expand to constant expressions, so they
 * work in static/global initializers and inside _Static_assert.
 *
 * Common back-to-back layout (B starts right after A):
 *
 *   #define FLASH_BASE   0x08000000u
 *   #define SECTOR_SIZE  0x800u        // 2KB erase sector
 *   #define A_SECTOR     8             // A = sectors 8..11
 *   #define SECTORS      4             // logical page = 4 sectors
 *
 *   FlashStore_Config cfg = {
 *       .io             = &io,
 *       .page_a_address = FLASH_STORE_SECTOR_ADDR(FLASH_BASE, SECTOR_SIZE, A_SECTOR),
 *       .page_b_address = FLASH_STORE_SECTOR_ADDR(FLASH_BASE, SECTOR_SIZE, A_SECTOR + SECTORS),
 *       .page_size      = FLASH_STORE_PAGE_SIZE(SECTORS, SECTOR_SIZE),
 *   };
 *
 * The A and B regions must not share any physical erase sector — that
 * invariant cannot be checked by ConfigCheck (it does not know the sector
 * map), so keep it visible in sector units as above.
 */
#define FLASH_STORE_SECTOR_ADDR(flash_base, sector_size, sector_index) \
    ((uint32_t)(flash_base) + (uint32_t)(sector_index) * (uint32_t)(sector_size))

#define FLASH_STORE_PAGE_SIZE(sector_count, sector_size) \
    ((size_t)(sector_count) * (size_t)(sector_size))

#define FLASH_STORE_PAGE_B(page_a_address, page_size) \
    ((uint32_t)(page_a_address) + (uint32_t)(page_size))

FlashStore_Status FlashStore_ConfigCheck(const FlashStore_Config *config);
FlashStore_Status FlashStore_Save(const FlashStore_Config *config,
                                  const uint8_t *data, size_t size);
FlashStore_Status FlashStore_Load(const FlashStore_Config *config,
                                  uint8_t *data, size_t size);
size_t FlashStore_MaxDataSize(const FlashStore_Config *config);

#endif
