
#pragma once

#include <array>
#include <vector>

struct EncryptionResult {
  std::vector<unsigned char> ciphertext;
  std::vector<unsigned char> nonce;
  std::vector<unsigned char> tag;
};

class EncryptionManager {
public:
  using Key = std::array<unsigned char, 32>;

  static Key generateKey();

  static EncryptionResult encrypt(const std::vector<unsigned char> &plaintext,
                                  const Key &key);

  static std::vector<unsigned char> decrypt(const EncryptionResult &encrypted,
                                            const Key &key);
};
