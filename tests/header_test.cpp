#include "EncryptionManager.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct GXFileHeader {
  char magic[4];
  std::uint8_t version;
};

int main(int argc, char *argv[]) {
  const bool tamperTag = argc == 2 && std::string(argv[1]) == "--tamper-tag";
  const bool tamperCiphertext =
      argc == 2 && std::string(argv[1]) == "--tamper-ciphertext";
  const bool tamperFile = tamperTag || tamperCiphertext;
  if (argc > 1 && !tamperFile) {
    std::cerr << "Usage: gx_header_test [--tamper-tag|--tamper-ciphertext]\n";
    return 1;
  }

  // 1. Create a test header
  GXFileHeader header{{'G', 'X', '0', '1'}, 1};

  const std::string message = "Hello GX";
  const std::vector<unsigned char> original(message.begin(), message.end());
  const auto key = EncryptionManager::generateKey();
  const auto encrypted = EncryptionManager::encrypt(original, key);

  // 2. Open binary file for writing
  std::ofstream file("test.gx", std::ios::binary);

  if (!file) {
    std::cerr << "Cannot create GX file!\n";
    return 1;
  }

  // 3. Write Magic Bytes
  file.write(header.magic, 4);

  // 4. Write Version
  file.put(static_cast<char>(header.version));

  // 5. Write Nonce
  file.write(reinterpret_cast<const char *>(encrypted.nonce.data()),
             encrypted.nonce.size());

  file.write(reinterpret_cast<const char *>(encrypted.tag.data()),
             encrypted.tag.size());
  file.write(reinterpret_cast<const char *>(encrypted.ciphertext.data()),
             encrypted.ciphertext.size());

  if (!file) {
    std::cerr << "Error writing GX file!\n";
    return 1;
  }

  file.close();

  if (!file) {
    std::cerr << "Error closing GX file!\n";
    return 1;
  }

  if (tamperFile) {
    const std::streamoff offset = tamperTag ? 17 : 33;
    std::fstream tamper("test.gx",
                        std::ios::in | std::ios::out | std::ios::binary);
    if (!tamper) {
      std::cerr << "[FAIL] Cannot open test.gx for modification\n";
      return 1;
    }

    char targetByte{};
    tamper.seekg(offset);
    if (!tamper.get(targetByte)) {
      std::cerr << "[FAIL] Cannot read the byte to modify\n";
      return 1;
    }

    tamper.seekp(offset);
    tamper.put(
        static_cast<char>(static_cast<unsigned char>(targetByte) ^ 0x01));
    tamper.close();
    if (!tamper) {
      std::cerr << "[FAIL] Cannot write or close the modified file\n";
      return 1;
    }
  }

  // 6. Open binary file for reading
  std::ifstream input("test.gx", std::ios::binary);

  if (!input) {
    std::cerr << "Cannot open GX file!\n";
    return 1;
  }

  // 7. Read Magic Bytes
  char magic[4];

  input.read(magic, 4);

  if (!input) {
    std::cerr << "Invalid or incomplete GX header!\n";
    return 1;
  }

  // 8. Validate Magic Bytes
  if (std::memcmp(magic, "GX01", 4) != 0) {
    std::cerr << "Invalid GX magic!\n";
    return 1;
  }

  std::cout << "GX magic verified!\n";

  // 9. Read Version
  char versionByte;

  input.get(versionByte);

  if (!input) {
    std::cerr << "Cannot read GX version!\n";
    return 1;
  }

  // 10. Display Version
  auto version = static_cast<std::uint8_t>(versionByte);

  std::cout << "Version: " << static_cast<int>(version) << '\n';

  std::array<std::uint8_t, 12> readNonce{};

  input.read(reinterpret_cast<char *>(readNonce.data()), readNonce.size());

  if (!input) {
    std::cerr << "Error reading Nonce!\n";
    return 1;
  }

  std::cout << "Nonce read successfully!\n";

  std::array<std::uint8_t, 16> readTag{};
  input.read(reinterpret_cast<char *>(readTag.data()), readTag.size());
  if (!input) {
    std::cerr << "Error reading tag!\n";
    return 1;
  }
  std::cout << "Tag read successfully!\n";

  std::vector<unsigned char> readCiphertext;
  char byte{};
  while (input.get(byte)) {
    readCiphertext.push_back(static_cast<unsigned char>(byte));
  }
  if (input.bad() || !input.eof()) {
    std::cerr << "[FAIL] Error reading ciphertext\n";
    return 1;
  }
  std::cout << "Ciphertext bytes read: " << readCiphertext.size() << '\n';

  EncryptionResult fromFile;
  fromFile.nonce.assign(readNonce.begin(), readNonce.end());
  fromFile.tag.assign(readTag.begin(), readTag.end());
  fromFile.ciphertext = readCiphertext;

  std::vector<unsigned char> recovered;
  try {
    recovered = EncryptionManager::decrypt(fromFile, key);
  } catch (const std::runtime_error &error) {
    if (tamperFile) {
      std::cout << (tamperTag ? "[PASS] Modified tag rejected\n"
                              : "[PASS] Modified ciphertext rejected\n");
      return 0;
    }
    std::cerr << "[FAIL] Decryption failed: " << error.what() << '\n';
    return 1;
  }

  if (tamperFile) {
    std::cerr << "[FAIL] Modified file was accepted\n";
    return 1;
  }
  if (recovered != original) {
    std::cerr << "[FAIL] Recovered data does not match the original\n";
    return 1;
  }

  std::cout << "[PASS] File decrypted correctly\n";
  return 0;
}