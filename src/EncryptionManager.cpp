
#include <windows.h>
#include <ntstatus.h>
#include <bcrypt.h>

#include "EncryptionManager.h"
#include <stdexcept>

std::array<unsigned char, 32> EncryptionManager::generateKey() {
  std::array<unsigned char, 32> key{};

  NTSTATUS status =
      BCryptGenRandom(nullptr, key.data(), static_cast<ULONG>(key.size()),
                      BCRYPT_USE_SYSTEM_PREFERRED_RNG);

  if (!BCRYPT_SUCCESS(status)) {
    throw std::runtime_error("Failed to generate encryption key");
  }

  return key;
}
