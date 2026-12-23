#include "smb_physics/smb_physics.h"

#include <string.h>

static uint32_t crc32(const uint8_t *data, size_t size) {
  uint32_t crc = 0xffffffff;
  for (size_t i = 0; i < size; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) crc = crc >> 1 ^ (crc & 1 ? 0xedb88320 : 0);
  }
  return ~crc;
}

bool smb_rom_load(smb_rom *rom, const void *data, size_t size) {
  const uint8_t *bytes = data;
  size_t header = size >= 4 && !memcmp(bytes, "NES\x1a", 4) ? 16 : 0;
  if (size < header + sizeof *rom) return false;
  bytes += header;
  if (crc32(bytes, sizeof rom->prg) != 0x5cf548d3) return false;
  if (crc32(bytes + sizeof rom->prg, sizeof rom->chr) != 0x867b51ad) return false;
  memcpy(rom->prg, bytes, sizeof rom->prg);
  memcpy(rom->chr, bytes + sizeof rom->prg, sizeof rom->chr);
  return true;
}
