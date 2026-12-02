
#include "EncryptionManager.h"

#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>

int main() {
  try {
    std::string message = "Hello GX! AES-256-GCM Test";

    std::vector<unsigned char> original(message.begin(), message.end());

    auto key = EncryptionManager::generateKey();

    auto encrypted = EncryptionManager::encrypt(original, key);

    auto recovered = EncryptionManager::decrypt(encrypted, key);

    if (original != recovered) {
      throw std::runtime_error("Recovered data does not match");
    }

    std::cout << "[PASS] Encryption and decryption\n";

    std::cout << "Key size: " << key.size() << "\n";
    std::cout << "Nonce size: " << encrypted.nonce.size() << "\n";
    std::cout << "Tag size: " << encrypted.tag.size() << "\n";

    // Test 2: Wrong key
    bool wrongKeyRejected = false;
    auto wrongKey = EncryptionManager::generateKey();

    try {
      EncryptionManager::decrypt(encrypted, wrongKey);
    } catch (const std::exception &) {
      wrongKeyRejected = true;
    }

    if (!wrongKeyRejected)
      throw std::runtime_error("Wrong key was accepted");

    std::cout << "[PASS] Wrong key rejected\n";

    // Test 3: Modified ciphertext
    bool tamperingRejected = false;
    auto modified = encrypted;

    if (!modified.ciphertext.empty()) {
      modified.ciphertext[0] ^= 0x01;

      try {
        EncryptionManager::decrypt(modified, key);
      } catch (const std::exception &) {
        tamperingRejected = true;
      }

      if (!tamperingRejected)
        throw std::runtime_error("Modified ciphertext was accepted");

      std::cout << "[PASS] Tampering rejected\n";
    }

    // Test 4: Modified authentication tag
    bool tagRejected = false;
    auto modifiedTag = encrypted;
    modifiedTag.tag[0] ^= 0x01;

    try {
      EncryptionManager::decrypt(modifiedTag, key);
    } catch (const std::exception &) {
      tagRejected = true;
    }

    if (!tagRejected)
      throw std::runtime_error("Modified tag was accepted");

    std::cout << "[PASS] Invalid tag rejected\n";

    // Test 5: Two encryptions use different nonces
    auto second = EncryptionManager::encrypt(original, key);

    if (encrypted.nonce == second.nonce)
      throw std::runtime_error("Nonce collision detected");

    std::cout << "[PASS] Different nonces generated\n";

    std::cout << "\nAll GX encryption tests passed!\n";

    return 0;
  } catch (const std::exception &error) {
    std::cerr << "[FAIL] " << error.what() << "\n";
    return 1;
  }
}
