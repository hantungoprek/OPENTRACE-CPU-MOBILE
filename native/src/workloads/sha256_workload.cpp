#include "benchmark/workloads/sha256_workload.hpp"

#include <algorithm>
#include <cstring>
#include <new>

namespace opentrace {

namespace {

volatile std::uint8_t g_sha_sink = 0;

constexpr std::array<std::uint32_t, 64> kRoundConstants = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU,
    0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U, 0xd807aa98U, 0x12835b01U,
    0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U,
    0xc19bf174U, 0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU, 0x983e5152U,
    0xa831c66dU, 0xb00327c8U, 0xbf597fc7U, 0xc6e00bf3U, 0xd5a79147U,
    0x06ca6351U, 0x14292967U, 0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU,
    0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U, 0xd192e819U,
    0xd6990624U, 0xf40e3585U, 0x106aa070U, 0x19a4c116U, 0x1e376c08U,
    0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU,
    0x682e6ff3U, 0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U};

inline std::uint32_t rotr(std::uint32_t x, std::uint32_t n) noexcept {
  return (x >> n) | (x << (32U - n));
}

inline std::uint32_t load_be32(const std::uint8_t* p) noexcept {
  return (static_cast<std::uint32_t>(p[0]) << 24U) |
         (static_cast<std::uint32_t>(p[1]) << 16U) |
         (static_cast<std::uint32_t>(p[2]) << 8U) |
         static_cast<std::uint32_t>(p[3]);
}

inline void store_be32(std::uint8_t* p, std::uint32_t v) noexcept {
  p[0] = static_cast<std::uint8_t>((v >> 24U) & 0xFFU);
  p[1] = static_cast<std::uint8_t>((v >> 16U) & 0xFFU);
  p[2] = static_cast<std::uint8_t>((v >> 8U) & 0xFFU);
  p[3] = static_cast<std::uint8_t>(v & 0xFFU);
}

void compress_block(std::array<std::uint32_t, 8>& state,
                    const std::uint8_t block[64]) noexcept {
  std::uint32_t w[64];
  for (std::size_t i = 0; i < 16; ++i) {
    w[i] = load_be32(block + i * 4U);
  }
  for (std::size_t i = 16; i < 64; ++i) {
    const std::uint32_t s0 =
        rotr(w[i - 15], 7U) ^ rotr(w[i - 15], 18U) ^ (w[i - 15] >> 3U);
    const std::uint32_t s1 =
        rotr(w[i - 2], 17U) ^ rotr(w[i - 2], 19U) ^ (w[i - 2] >> 10U);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }

  std::uint32_t a = state[0];
  std::uint32_t b = state[1];
  std::uint32_t c = state[2];
  std::uint32_t d = state[3];
  std::uint32_t e = state[4];
  std::uint32_t f = state[5];
  std::uint32_t g = state[6];
  std::uint32_t h = state[7];

  for (std::size_t i = 0; i < 64; ++i) {
    const std::uint32_t S1 = rotr(e, 6U) ^ rotr(e, 11U) ^ rotr(e, 25U);
    const std::uint32_t ch = (e & f) ^ ((~e) & g);
    const std::uint32_t temp1 = h + S1 + ch + kRoundConstants[i] + w[i];
    const std::uint32_t S0 = rotr(a, 2U) ^ rotr(a, 13U) ^ rotr(a, 22U);
    const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
    const std::uint32_t temp2 = S0 + maj;

    h = g;
    g = f;
    f = e;
    e = d + temp1;
    d = c;
    c = b;
    b = a;
    a = temp1 + temp2;
  }

  state[0] += a;
  state[1] += b;
  state[2] += c;
  state[3] += d;
  state[4] += e;
  state[5] += f;
  state[6] += g;
  state[7] += h;
}

bool verify_known_vectors(std::string& error_out) {
  struct KnownVector {
    const char* input;
    const char* expected_hex;
  };
  constexpr KnownVector kVectors[] = {
      {"",
       "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
      {"abc",
       "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
      {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
       "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
  };

  for (const auto& vec : kVectors) {
    const auto* ptr = reinterpret_cast<const std::uint8_t*>(vec.input);
    const std::size_t len = std::strlen(vec.input);
    const auto digest = Sha256Workload::hash_bytes(ptr, len);
    const std::string actual = Sha256Workload::to_hex(digest);
    if (actual != vec.expected_hex) {
      error_out = "SHA-256 known vector mismatch for input.";
      return false;
    }
  }
  return true;
}

}  // namespace

Sha256Workload::Sha256Workload(std::size_t buffer_bytes) noexcept
    : buffer_bytes_(buffer_bytes) {}

Sha256Workload::Digest Sha256Workload::hash_bytes(
    const std::uint8_t* data,
    std::size_t len,
    CancellationToken* token,
    bool* cancelled_out) {
  if (cancelled_out != nullptr) {
    *cancelled_out = false;
  }

  std::array<std::uint32_t, 8> state = {
      0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
      0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U};

  std::size_t offset = 0;
  std::size_t blocks_since_check = 0;
  while (offset + 64U <= len) {
    compress_block(state, data + offset);
    offset += 64U;
    ++blocks_since_check;
    if (token != nullptr && blocks_since_check >= 1024U) {
      blocks_since_check = 0;
      if (token->is_stop_requested()) {
        if (cancelled_out != nullptr) {
          *cancelled_out = true;
        }
        return Digest{};
      }
    }
  }

  std::uint8_t tail[128] = {0};
  const std::size_t rem = len - offset;
  if (rem > 0 && data != nullptr) {
    std::memcpy(tail, data + offset, rem);
  }
  tail[rem] = 0x80U;

  const std::size_t total_tail_blocks = (rem + 1U + 8U <= 64U) ? 1U : 2U;
  const std::size_t len_offset = total_tail_blocks * 64U - 8U;
  const std::uint64_t bit_len = static_cast<std::uint64_t>(len) * 8ULL;
  for (std::size_t i = 0; i < 8; ++i) {
    tail[len_offset + i] =
        static_cast<std::uint8_t>((bit_len >> (56U - i * 8U)) & 0xFFU);
  }

  compress_block(state, tail);
  if (total_tail_blocks == 2U) {
    compress_block(state, tail + 64);
  }

  Digest digest{};
  for (std::size_t i = 0; i < 8; ++i) {
    store_be32(digest.data() + i * 4U, state[i]);
  }
  return digest;
}

std::string Sha256Workload::to_hex(const Digest& digest) {
  static constexpr char kHex[] = "0123456789abcdef";
  std::string out;
  out.resize(digest.size() * 2U);
  for (std::size_t i = 0; i < digest.size(); ++i) {
    out[i * 2U] = kHex[(digest[i] >> 4U) & 0x0FU];
    out[i * 2U + 1U] = kHex[digest[i] & 0x0FU];
  }
  return out;
}

bool Sha256Workload::prepare(std::uint32_t worker_count,
                             std::string& error_out) {
  cleanup();
  if (worker_count == 0 || buffer_bytes_ == 0) {
    error_out = "Invalid SHA-256 configuration.";
    return false;
  }

  try {
    worker_buffers_.resize(worker_count);
    worker_digests_.resize(worker_count);
    for (std::uint32_t w = 0; w < worker_count; ++w) {
      auto& buf = worker_buffers_[w];
      buf.resize(buffer_bytes_);
      for (std::size_t i = 0; i < buffer_bytes_; ++i) {
        buf[i] = static_cast<std::uint8_t>((i * 131U + 17U) & 0xFFU);
      }
    }
  } catch (const std::bad_alloc&) {
    cleanup();
    error_out = "Failed to allocate SHA-256 input buffers.";
    return false;
  }

  return true;
}

bool Sha256Workload::warmup(CancellationToken& token,
                            std::string& /*error_out*/) {
  constexpr std::size_t kWarmupSize = 16384U;
  std::vector<std::uint8_t> buf(kWarmupSize, 0x5AU);
  bool cancelled = false;
  const auto digest = hash_bytes(buf.data(), buf.size(), &token, &cancelled);
  g_sha_sink = digest[0];
  return !cancelled && !token.is_stop_requested();
}

bool Sha256Workload::run_worker(std::uint32_t worker_index,
                                CancellationToken& token,
                                WorkerRunOutput& output,
                                std::string& error_out) {
  if (worker_index >= worker_buffers_.size()) {
    error_out = "Worker index out of range for SHA-256.";
    return false;
  }

  const auto& buf = worker_buffers_[worker_index];
  bool cancelled = false;
  const Digest digest = hash_bytes(buf.data(), buf.size(), &token, &cancelled);
  if (cancelled || token.is_stop_requested()) {
    return false;
  }

  worker_digests_[worker_index] = digest;
  g_sha_sink = digest[0];

  output.worker_index = worker_index;
  output.operations_count = static_cast<std::uint64_t>(buf.size());
  std::uint64_t head = 0;
  std::memcpy(&head, digest.data(), sizeof(head));
  output.checksum = head;
  return true;
}

bool Sha256Workload::validate(const std::vector<WorkerRunOutput>& outputs,
                              std::string& digest_or_checksum_out,
                              std::string& error_out) {
  if (!verify_known_vectors(error_out)) {
    return false;
  }
  if (outputs.size() != worker_digests_.size() || worker_digests_.empty()) {
    error_out = "SHA-256 worker output count mismatch.";
    return false;
  }

  const Digest& expected = worker_digests_[0];
  for (std::size_t i = 1; i < worker_digests_.size(); ++i) {
    if (worker_digests_[i] != expected) {
      error_out = "SHA-256 worker digests diverged across identical buffers.";
      return false;
    }
  }

  digest_or_checksum_out = to_hex(expected);
  return true;
}

void Sha256Workload::cleanup() noexcept {
  worker_buffers_.clear();
  worker_buffers_.shrink_to_fit();
  worker_digests_.clear();
  worker_digests_.shrink_to_fit();
}

}  // namespace opentrace
