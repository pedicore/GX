
#include "EncryptionManager.h"

#include <windows.h>
#include <bcrypt.h>

#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
void checkStatus(NTSTATUS status, const char *message) {
  if (!BCRYPT_SUCCESS(status)) {
    throw std::runtime_error(message);
  }
}

ULONG checkedSize(std::size_t size) {
  if (size > std::numeric_limits<ULONG>::max()) {
    throw std::runtime_error("Data is too large");
  }

  return static_cast<ULONG>(size);
}

struct AlgorithmHandle {
  BCRYPT_ALG_HANDLE handle = nullptr;

  ~AlgorithmHandle() {
    if (handle)
      BCryptCloseAlgorithmProvider(handle, 0);
  }

  AlgorithmHandle(const AlgorithmHandle &) = delete;
  AlgorithmHandle &operator=(const AlgorithmHandle &) = delete;

  AlgorithmHandle() = default;
};

struct KeyHandle {
  BCRYPT_KEY_HANDLE handle = nullptr;

  ~KeyHandle() {
    if (handle)
      BCryptDestroyKey(handle);
  }

  KeyHandle(const KeyHandle &) = delete;
  KeyHandle &operator=(const KeyHandle &) = delete;

  KeyHandle() = default;
};

class AesGcmContext {
public:
  explicit AesGcmContext(const EncryptionManager::Key &key) {
    checkStatus(BCryptOpenAlgorithmProvider(&algorithm.handle,
                                            BCRYPT_AES_ALGORITHM, nullptr, 0),
                "Cannot open AES provider");

    checkStatus(
        BCryptSetProperty(algorithm.handle, BCRYPT_CHAINING_MODE,
                          reinterpret_cast<PUCHAR>(
                              const_cast<wchar_t *>(BCRYPT_CHAIN_MODE_GCM)),
                          static_cast<ULONG>(sizeof(BCRYPT_CHAIN_MODE_GCM)), 0),
        "Cannot enable GCM");

    checkStatus(BCryptGenerateSymmetricKey(
                    algorithm.handle, &aesKey.handle, nullptr, 0,
                    const_cast<PUCHAR>(key.data()), checkedSize(key.size()), 0),
                "Cannot create AES key");
  }

  BCRYPT_KEY_HANDLE getKey() const { return aesKey.handle; }

private:
  AlgorithmHandle algorithm;
  KeyHandle aesKey;
};
} // namespace

EncryptionManager::Key EncryptionManager::generateKey() {
  Key key{};

  checkStatus(BCryptGenRandom(nullptr, key.data(), checkedSize(key.size()),
                              BCRYPT_USE_SYSTEM_PREFERRED_RNG),
              "Cannot generate encryption key");

  return key;
}

EncryptionResult
EncryptionManager::encrypt(const std::vector<unsigned char> &plaintext,
                           const Key &key) {
  AesGcmContext context(key);

  EncryptionResult result;

  result.nonce.resize(12);
  result.tag.resize(16);
  result.ciphertext.resize(plaintext.size());

  checkStatus(BCryptGenRandom(nullptr, result.nonce.data(),
                              checkedSize(result.nonce.size()),
                              BCRYPT_USE_SYSTEM_PREFERRED_RNG),
              "Cannot generate nonce");

  BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO authInfo;
  BCRYPT_INIT_AUTH_MODE_INFO(authInfo);

  authInfo.pbNonce = result.nonce.data();
  authInfo.cbNonce = checkedSize(result.nonce.size());

  authInfo.pbTag = result.tag.data();
  authInfo.cbTag = checkedSize(result.tag.size());

  ULONG bytesWritten = 0;

  checkStatus(
      BCryptEncrypt(context.getKey(), const_cast<PUCHAR>(plaintext.data()),
                    checkedSize(plaintext.size()), &authInfo, nullptr, 0,
                    result.ciphertext.data(),
                    checkedSize(result.ciphertext.size()), &bytesWritten, 0),
      "AES-GCM encryption failed");

  result.ciphertext.resize(bytesWritten);

  return result;
}

std::vector<unsigned char>
EncryptionManager::decrypt(const EncryptionResult &encrypted, const Key &key) {
  if (encrypted.nonce.size() != 12 || encrypted.tag.size() != 16) {
    throw std::runtime_error("Invalid nonce or authentication tag");
  }

  AesGcmContext context(key);

  std::vector<unsigned char> plaintext(encrypted.ciphertext.size());

  BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO authInfo;
  BCRYPT_INIT_AUTH_MODE_INFO(authInfo);

  authInfo.pbNonce = const_cast<PUCHAR>(encrypted.nonce.data());
  authInfo.cbNonce = checkedSize(encrypted.nonce.size());

  authInfo.pbTag = const_cast<PUCHAR>(encrypted.tag.data());
  authInfo.cbTag = checkedSize(encrypted.tag.size());

  ULONG bytesWritten = 0;

  NTSTATUS status = BCryptDecrypt(
      context.getKey(), const_cast<PUCHAR>(encrypted.ciphertext.data()),
      checkedSize(encrypted.ciphertext.size()), &authInfo, nullptr, 0,
      plaintext.data(), checkedSize(plaintext.size()), &bytesWritten, 0);

  checkStatus(status, "AES-GCM decryption or authentication failed");

  plaintext.resize(bytesWritten);

  return plaintext;
}
