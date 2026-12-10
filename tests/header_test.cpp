
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>

struct GXFileHeader {
  char magic[4];
  std::uint8_t version;
  std::array<std::uint8_t, 12> nonce;
};

int main() {
  // 1. Create a test header
  GXFileHeader header{{'G', 'X', '0', '1'}, 1, {}};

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
  file.write(reinterpret_cast<const char *>(header.nonce.data()),
             header.nonce.size());

  if (!file) {
    std::cerr << "Error writing GX header!\n";
    return 1;
  }

  file.close();

  if (!file) {
    std::cerr << "Error closing GX file!\n";
    return 1;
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

  return 0;
}
