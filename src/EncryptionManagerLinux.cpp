#include "EncryptionManager.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#include <limits>
#include <memory>
#include <stdexcept>
namespace {
void check(int ok) { if (ok != 1) throw std::runtime_error("AES-GCM operation failed"); }
int sizeOf(std::size_t n) {
  if (n > static_cast<std::size_t>(std::numeric_limits<int>::max() - 16))
    throw std::runtime_error("Data is too large");
  return static_cast<int>(n);
}
using Context = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;
Context context() {
  Context ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
  if (!ctx) throw std::runtime_error("Cannot allocate AES context");
  return ctx;
}
}
EncryptionManager::Key EncryptionManager::generateKey() {
  Key key{};
  check(RAND_bytes(key.data(), sizeOf(key.size())));
  return key;
}
EncryptionResult EncryptionManager::encrypt(const std::vector<unsigned char>& plaintext, const Key& key) {
  const int length = sizeOf(plaintext.size());
  auto ctx = context();
  EncryptionResult result;
  result.nonce.resize(12); result.tag.resize(16); result.ciphertext.resize(plaintext.size()+16);
  check(RAND_bytes(result.nonce.data(), 12));
  check(EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr));
  check(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_IVLEN, 12, nullptr));
  check(EVP_EncryptInit_ex(ctx.get(), nullptr, nullptr, key.data(), result.nonce.data()));
  int n = 0, final = 0;
  if (length) check(EVP_EncryptUpdate(ctx.get(), result.ciphertext.data(), &n, plaintext.data(), length));
  check(EVP_EncryptFinal_ex(ctx.get(), result.ciphertext.data()+n, &final));
  check(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, 16, result.tag.data()));
  result.ciphertext.resize(n+final);
  return result;
}
std::vector<unsigned char> EncryptionManager::decrypt(const EncryptionResult& encrypted, const Key& key) {
  if (encrypted.nonce.size()!=12 || encrypted.tag.size()!=16) throw std::runtime_error("Invalid nonce or authentication tag");
  const int length = sizeOf(encrypted.ciphertext.size());
  auto ctx = context();
  std::vector<unsigned char> plaintext(encrypted.ciphertext.size()+16);
  check(EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr));
  check(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_IVLEN, 12, nullptr));
  check(EVP_DecryptInit_ex(ctx.get(), nullptr, nullptr, key.data(), encrypted.nonce.data()));
  int n=0, final=0;
  try {
    if (length) check(EVP_DecryptUpdate(ctx.get(), plaintext.data(), &n, encrypted.ciphertext.data(), length));
    check(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, 16, const_cast<unsigned char*>(encrypted.tag.data())));
    check(EVP_DecryptFinal_ex(ctx.get(), plaintext.data()+n, &final));
  } catch (...) { OPENSSL_cleanse(plaintext.data(), plaintext.size()); throw; }
  plaintext.resize(n+final);
  return plaintext;
}
