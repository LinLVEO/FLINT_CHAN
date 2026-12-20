#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include "stamp.h"

#define STAMP_MAX_SOURCES 512

typedef struct {
  uint32_t h[8];
  uint64_t total;
  uint8_t buf[64];
  size_t used;
} Sha256;

typedef struct {
  char path[1024];
  char sha256[65];
  unsigned long long bytes;
} StampSource;

static int g_enabled;
static int g_sidecar;
static StampSource g_sources[STAMP_MAX_SOURCES];
static int g_nsources;

//@fn 1 d81e82041338ae4b77a4c4bec35b3bff6b90f7010154110058a7991658a2df99 #01677
static uint32_t ror32(uint32_t x, unsigned n) {
  return (x >> n) | (x << (32 - n));
}

//@fn 1 17e70ab7ee3daa745405cfda085722209d3cb143a9e13aeac9fbdd3de3933c39 #01678
static void sha256_init(Sha256 *s) {
  s->h[0] = 0x6a09e667u;
  s->h[1] = 0xbb67ae85u;
  s->h[2] = 0x3c6ef372u;
  s->h[3] = 0xa54ff53au;
  s->h[4] = 0x510e527fu;
  s->h[5] = 0x9b05688cu;
  s->h[6] = 0x1f83d9abu;
  s->h[7] = 0x5be0cd19u;
  s->total = 0;
  s->used = 0;
}

//@fn 1 cd042f1eaedbfc97c589a434029ecee66a046c14c8efb83a2fb28216e4d7bc86 #01679
static void sha256_block(Sha256 *s, const uint8_t *p) {
  static const uint32_t k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
  };
  uint32_t w[64];
  uint32_t a, b, c, d, e, f, g, h;

  for (int i = 0; i < 16; i++) {
    w[i] = ((uint32_t)p[i * 4] << 24) | ((uint32_t)p[i * 4 + 1] << 16) |
           ((uint32_t)p[i * 4 + 2] << 8) | (uint32_t)p[i * 4 + 3];
  }
  for (int i = 16; i < 64; i++) {
    uint32_t s0 = ror32(w[i - 15], 7) ^ ror32(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = ror32(w[i - 2], 17) ^ ror32(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }

  a = s->h[0];
  b = s->h[1];
  c = s->h[2];
  d = s->h[3];
  e = s->h[4];
  f = s->h[5];
  g = s->h[6];
  h = s->h[7];

  for (int i = 0; i < 64; i++) {
    uint32_t S1 = ror32(e, 6) ^ ror32(e, 11) ^ ror32(e, 25);
    uint32_t ch = (e & f) ^ (~e & g);
    uint32_t t1 = h + S1 + ch + k[i] + w[i];
    uint32_t S0 = ror32(a, 2) ^ ror32(a, 13) ^ ror32(a, 22);
    uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
    uint32_t t2 = S0 + maj;

    h = g;
    g = f;
    f = e;
    e = d + t1;
    d = c;
    c = b;
    b = a;
    a = t1 + t2;
  }

  s->h[0] += a;
  s->h[1] += b;
  s->h[2] += c;
  s->h[3] += d;
  s->h[4] += e;
  s->h[5] += f;
  s->h[6] += g;
  s->h[7] += h;
  s->total += 512;
}

//@fn 1 357596af6e32fb5a2e666a74b171d3fd1f1d05e3007311ac7dde1212f62c3658 #01680
static void sha256_update(Sha256 *s, const void *data, size_t size) {
  const uint8_t *p = (const uint8_t *)data;
  while (size > 0) {
    size_t room = 64 - s->used;
    size_t n = size < room ? size : room;
    memcpy(s->buf + s->used, p, n);
    s->used += n;
    p += n;
    size -= n;
    if (s->used == 64) {
      sha256_block(s, s->buf);
      s->used = 0;
    }
  }
}

//@fn 1 9a98ea9d860994f7b37a4943a839abb15c9c5aeef727233dfa570e008cc14d1e #01681
static void sha256_final(Sha256 *s, uint8_t out[32]) {
  uint64_t bits = s->total + (uint64_t)s->used * 8;
  size_t i = s->used;

  s->buf[i++] = 0x80;
  if (i > 56) {
    while (i < 64) s->buf[i++] = 0;
    sha256_block(s, s->buf);
    i = 0;
  }
  while (i < 56) s->buf[i++] = 0;
  for (int j = 0; j < 8; j++) s->buf[56 + j] = (uint8_t)(bits >> (56 - 8 * j));
  sha256_block(s, s->buf);

  for (int j = 0; j < 8; j++) {
    out[j * 4] = (uint8_t)(s->h[j] >> 24);
    out[j * 4 + 1] = (uint8_t)(s->h[j] >> 16);
    out[j * 4 + 2] = (uint8_t)(s->h[j] >> 8);
    out[j * 4 + 3] = (uint8_t)s->h[j];
  }
}

//@fn 1 128b542dbca2bfb2a7fd84b3f0fca6ff67eb89ef40f9e695d3c58aa77fe28fe4 #01682
static void hash_hex(const void *data, size_t size, char out[65]) {
  static const char hex[] = "0123456789abcdef";
  Sha256 s;
  uint8_t digest[32];
  sha256_init(&s);
  sha256_update(&s, data, size);
  sha256_final(&s, digest);
  for (int i = 0; i < 32; i++) {
    out[i * 2] = hex[digest[i] >> 4];
    out[i * 2 + 1] = hex[digest[i] & 15];
  }
  out[64] = '\0';
}

//@fn 1 439fd108c2cc5e6dd8f4abc4b2936263bbb391050445b737742cd8bc60434010 #01683
static int hash_file(const char *path, char out[65]) {
  FILE *f = fopen(path, "rb");
  Sha256 s;
  uint8_t buf[16384];
  size_t n;
  uint8_t digest[32];
  static const char hex[] = "0123456789abcdef";

  if (!f) return 0;
  sha256_init(&s);
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) sha256_update(&s, buf, n);
  if (ferror(f)) {
    fclose(f);
    return 0;
  }
  fclose(f);
  sha256_final(&s, digest);
  for (int i = 0; i < 32; i++) {
    out[i * 2] = hex[digest[i] >> 4];
    out[i * 2 + 1] = hex[digest[i] & 15];
  }
  out[64] = '\0';
  return 1;
}

//@fn 1 a526f7f72596e6c7db9a94425d91cb8118a5fb4954ae900cf1882412c5512101 #01684
void stamp_set_enabled(int enabled) {
  g_enabled = enabled ? 1 : 0;
}

//@fn 1 32d0e8c4920fc15f3c47187b4bc66b4fa338956854e2c2b67a9f4fca40144362 #01707
void stamp_set_sidecar(int enabled) {
  g_sidecar = enabled ? 1 : 0;
}

//@fn 1 3b3ecaa9fe8f0784efab1df0b3828d6168281638e5e98b64f6fb522541106579 #01685
void stamp_record_source(const char *path, const void *data, size_t size) {
  StampSource *src;
  if (!g_enabled || g_nsources >= STAMP_MAX_SOURCES) return;
  if (!path) path = "";

  for (int i = 0; i < g_nsources; i++) {
    if (strcmp(g_sources[i].path, path) == 0) return;
  }

  src = &g_sources[g_nsources++];
  snprintf(src->path, sizeof(src->path), "%s", path);
  src->bytes = (unsigned long long)size;
  hash_hex(data, size, src->sha256);
}

//@fn 1 f245e7666ea5087c22d750a78369f5539babd9c5e032b90312bca7b357861d35 #01686
static char *to_utf8(const char *s) {
  int wn;
  wchar_t *w;
  int un;
  char *u;
  size_t len;

  if (!s) s = "";
  len = strlen(s) + 1;
  u = malloc(len);
  if (!u) return NULL;
  memcpy(u, s, len);
  if (!*s) return u;

  wn = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
  if (wn > 0) return u;

  wn = MultiByteToWideChar(CP_ACP, 0, s, -1, NULL, 0);
  if (wn <= 0) return u;
  w = malloc((size_t)wn * sizeof(wchar_t));
  if (!w) return u;
  if (!MultiByteToWideChar(CP_ACP, 0, s, -1, w, wn)) {
    free(w);
    return u;
  }
  un = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
  if (un > 0) {
    char *u2 = malloc((size_t)un);
    if (u2) {
      if (WideCharToMultiByte(CP_UTF8, 0, w, -1, u2, un, NULL, NULL)) {
        free(u);
        u = u2;
      } else {
        free(u2);
      }
    }
  }
  free(w);
  return u;
}

//@fn 1 6d923438d06e99356d06fc62d75ae63b31b5be338daa0e87e9612213d38e93fb #01687
static void json_string(FILE *f, const char *s) {
  char *u = to_utf8(s);
  const unsigned char *p = (const unsigned char *)(u ? u : "");
  fputc('"', f);
  for (; *p; p++) {
    switch (*p) {
      case '"': fputs("\\\"", f); break;
      case '\\': fputs("\\\\", f); break;
      case '\b': fputs("\\b", f); break;
      case '\f': fputs("\\f", f); break;
      case '\n': fputs("\\n", f); break;
      case '\r': fputs("\\r", f); break;
      case '\t': fputs("\\t", f); break;
      default:
        if (*p < 0x20) fprintf(f, "\\u%04x", (unsigned)*p);
        else fputc(*p, f);
    }
  }
  fputc('"', f);
  free(u);
}

//@fn 1 93f9fc92cb57df0c201c24c0c664959ba67e521dddaba86a2fb80b3790063711 #01688
static const char *base_name(const char *path) {
  const char *b = path;
  for (; *path; path++) {
    if (*path == '\\' || *path == '/') b = path + 1;
  }
  return b;
}

//@fn 1 bb8331d507fafd9ddb50ce426d5c3452324ea09d7f65368ed597441c8cabba26 #01689
static int hex_nibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0;
}

//@fn 1 09ea1a9d8d09cd050e86014d85e48d7970683247f687ee5c648ed645367358fc #01690
const unsigned char *stamp_blob(size_t *size) {
  static unsigned char blob[48];
  static int ready;
  char compiler_path[4096];
  char compiler_sha[65];
  DWORD n;

  if (size) *size = 0;
  if (!g_enabled) return NULL;
  if (!ready) {
    n = GetModuleFileNameA(NULL, compiler_path, (DWORD)sizeof(compiler_path));
    if (n == 0 || n >= sizeof(compiler_path)) return NULL;
    if (!hash_file(compiler_path, compiler_sha)) return NULL;
    memcpy(blob, "FLCSTMP1", 8);
    blob[8] = 1;
    blob[9] = 0;
    blob[10] = 0;
    blob[11] = 0;
    memset(blob + 12, 0, 4);
    for (int i = 0; i < 32; i++) {
      blob[16 + i] = (unsigned char)((hex_nibble(compiler_sha[i * 2]) << 4) |
                                     hex_nibble(compiler_sha[i * 2 + 1]));
    }
    ready = 1;
  }
  if (size) *size = sizeof(blob);
  return blob;
}

//@fn 1 8bb271e70009d5ac98ed54d750c9b71c51955ad16b4729c7cb82d07520cfc60e #01691
int stamp_write(const char *out_path, const void *artifact, size_t artifact_size, int argc, char **argv) {
  char sidecar[4096];
  char compiler_path[4096];
  char compiler_sha[65];
  char artifact_sha[65];
  DWORD n;
  FILE *f;
  int bad;

  snprintf(sidecar, sizeof(sidecar), "%s.stamp.json", out_path);
  if (!g_enabled || !g_sidecar) {
    remove(sidecar);
    return 1;
  }

  remove(sidecar);
  n = GetModuleFileNameA(NULL, compiler_path, (DWORD)sizeof(compiler_path));
  if (n == 0 || n >= sizeof(compiler_path)) return 0;
  if (!hash_file(compiler_path, compiler_sha)) return 0;
  hash_hex(artifact, artifact_size, artifact_sha);

  f = fopen(sidecar, "wb");
  if (!f) return 0;

  fprintf(f, "{\n");
  fprintf(f, "  \"schema\": \"flc-stamp/1\",\n");
  fprintf(f, "  \"compiler\": \"hlc\",\n");
  fprintf(f, "  \"target\": \"windows-x64\",\n");
  fprintf(f, "  \"compiler_sha256\": \"%s\",\n", compiler_sha);
  fputs("  \"artifact\": ", f);
  json_string(f, base_name(out_path));
  fprintf(f, ",\n  \"artifact_bytes\": %llu,\n", (unsigned long long)artifact_size);
  fprintf(f, "  \"artifact_sha256\": \"%s\",\n", artifact_sha);
  fputs("  \"args\": [", f);
  for (int i = 1; i < argc; i++) {
    if (i > 1) fputs(", ", f);
    json_string(f, argv[i]);
  }
  fputs("],\n", f);
  fputs("  \"sources\": [\n", f);
  for (int i = 0; i < g_nsources; i++) {
    fputs("    {\"path\": ", f);
    json_string(f, g_sources[i].path);
    fprintf(f, ", \"bytes\": %llu, \"sha256\": \"%s\"}%s\n",
            g_sources[i].bytes, g_sources[i].sha256, (i + 1 < g_nsources) ? "," : "");
  }
  fputs("  ]\n}\n", f);

  bad = ferror(f);
  if (fclose(f) != 0) bad = 1;
  return !bad;
}
