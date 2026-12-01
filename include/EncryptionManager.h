
#pragma once

#include <array>

class EncryptionManager {
 public:
  std::array<unsigned char, 32> generateKey();
};
