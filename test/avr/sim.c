#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { C, Z, N, V, S, H, T, I };
enum { AT_OUT = 0x3E, AT_IN = 0x4A, AT_RAMPZ = 0x5B, AT_EIND = 0x5C, AT_SPL = 0x5D, AT_SPH = 0x5E };

static uint16_t flash[131072];
static uint8_t mem[65536], f[8];
static uint32_t pc;

static int word(int at) { return mem[at] | mem[at + 1] << 8; }
static void set_word(int at, int v) { mem[at] = (uint8_t)v, mem[at + 1] = (uint8_t)(v >> 8); }
static uint8_t load(int at) { return at == 0x5F ? (uint8_t)(f[0] | f[1] << 1 | f[2] << 2 | f[3] << 3 | f[4] << 4 | f[5] << 5 | f[6] << 6 | f[7] << 7) : mem[at]; }
static void store(int at, int v) {
  if (at == 0x5F)
    for (int i = 0; i < 8; i++) f[i] = v >> i & 1;
  else if (at == AT_OUT)
    putchar(v & 255);
  else
    mem[at] = (uint8_t)v;
}
static void push(int v) { mem[word(AT_SPL)] = (uint8_t)v, set_word(AT_SPL, word(AT_SPL) - 1); }
static int pop(void) { return set_word(AT_SPL, word(AT_SPL) + 1), mem[word(AT_SPL)]; }
static void call(uint32_t to) { push((int)pc), push((int)(pc >> 8)), push((int)(pc >> 16)), pc = to; }
static void back(void) { pc = (uint32_t)pop() << 16, pc |= (uint32_t)pop() << 8, pc |= (uint32_t)pop(); }
static uint8_t program(uint32_t at) { return (uint8_t)(flash[at >> 1 & 131071] >> (at & 1) * 8); }
static void sign(int r) { f[N] = r >> 7 & 1, f[S] = f[N] ^ f[V]; }
static void result(int r) { f[Z] = (r & 255) == 0, sign(r); }
static int plus(int a, int b, int carry) {
  int r = a + b + carry;
  f[C] = r >> 8 & 1, f[H] = (a ^ b ^ r) >> 4 & 1, f[V] = (~(a ^ b) & (a ^ r)) >> 7 & 1;
  return result(r), r & 255;
}
static int minus(int a, int b, int carry, int keep) {
  int r = a - b - carry, z = f[Z];
  f[C] = r < 0, f[H] = (a ^ b ^ r) >> 4 & 1, f[V] = ((a ^ b) & (a ^ r)) >> 7 & 1;
  result(r);
  if (keep) f[Z] &= z;
  return r & 255;
}
static int logic(int r) { return f[V] = 0, result(r), r; }
static int shifted(int r, int out) { return f[C] = (uint8_t)out, f[Z] = r == 0, f[N] = r >> 7 & 1, f[V] = f[N] ^ f[C], f[S] = f[N] ^ f[V], r; }
static void product(int v, int twice) { f[C] = v >> 15 & 1, v = v * (twice ? 2 : 1) & 0xFFFF, f[Z] = v == 0, set_word(0, v); }
static void skip(void) {
  int op = flash[pc++];
  if ((op & 0xFC0F) == 0x9000 || (op & 0xFE0C) == 0x940C) pc++;
}

static int step(void) {
  int op = flash[pc++ & 131071], d = op >> 4 & 31, r = (op & 15) | (op >> 5 & 16), k = (op & 15) | (op >> 4 & 0xF0);
  int hi = 16 + (op >> 4 & 15), io = 0x20 + ((op & 15) | (op >> 5 & 0x30)), low = 0x20 + (op >> 3 & 31), bit = op & 7;
  switch (op >> 12) {
    case 0:
      switch (op >> 8) {
        case 0: return op == 0;
        case 1: set_word((op >> 4 & 15) * 2, word((op & 15) * 2)); return 1;
        case 2: product((int8_t)mem[hi] * (int8_t)mem[16 + (op & 15)], 0); return 1;
        case 3: {
          int a = 16 + (op >> 4 & 7), b = 16 + bit, kind = op & 0x88;
          product((kind == 8 ? mem[a] : (int8_t)mem[a]) * (kind == 0x80 ? (int8_t)mem[b] : mem[b]), kind != 0);
          return 1;
        }
      }
      if (op < 0x0800) minus(mem[d], mem[r], f[C], 1);
      else if (op < 0x0C00) mem[d] = (uint8_t)minus(mem[d], mem[r], f[C], 1);
      else mem[d] = (uint8_t)plus(mem[d], mem[r], 0);
      return 1;
    case 1:
      if (op < 0x1400) { if (mem[d] == mem[r]) skip(); }
      else if (op < 0x1800) minus(mem[d], mem[r], 0, 0);
      else if (op < 0x1C00) mem[d] = (uint8_t)minus(mem[d], mem[r], 0, 0);
      else mem[d] = (uint8_t)plus(mem[d], mem[r], f[C]);
      return 1;
    case 2:
      if (op < 0x2400) mem[d] = (uint8_t)logic(mem[d] & mem[r]);
      else if (op < 0x2800) mem[d] = (uint8_t)logic(mem[d] ^ mem[r]);
      else if (op < 0x2C00) mem[d] = (uint8_t)logic(mem[d] | mem[r]);
      else mem[d] = mem[r];
      return 1;
    case 3: minus(mem[hi], k, 0, 0); return 1;
    case 4: mem[hi] = (uint8_t)minus(mem[hi], k, f[C], 1); return 1;
    case 5: mem[hi] = (uint8_t)minus(mem[hi], k, 0, 0); return 1;
    case 6: mem[hi] = (uint8_t)logic(mem[hi] | k); return 1;
    case 7: mem[hi] = (uint8_t)logic(mem[hi] & k); return 1;
    case 8:
    case 10: {
      int at = (word(op & 8 ? 28 : 30) + (bit | (op >> 7 & 0x18) | (op >> 8 & 0x20))) & 0xFFFF;
      if (op & 0x200) store(at, mem[d]);
      else mem[d] = load(at);
      return 1;
    }
    case 9: break;
    case 11:
      if (op & 0x800) store(io, mem[d]);
      else mem[d] = load(io);
      return 1;
    case 12: pc += (uint32_t)((int32_t)((uint32_t)op << 20) >> 20); return 1;
    case 13: call(pc + (uint32_t)((int32_t)((uint32_t)op << 20) >> 20)); return 1;
    case 14: mem[hi] = (uint8_t)k; return 1;
    default:
      if (op < 0xF800) {
        if (f[bit] == !(op & 0x400)) pc += (uint32_t)((int32_t)((uint32_t)op << 22) >> 25);
      } else if (op & 8) return 0;
      else if (op < 0xFA00) mem[d] = (uint8_t)((mem[d] & ~(1 << bit)) | f[T] << bit);
      else if (op < 0xFC00) f[T] = mem[d] >> bit & 1;
      else if ((mem[d] >> bit & 1) == (op >> 9 & 1)) skip();
      return 1;
  }
  switch (op >> 8 & 15) {
    case 0: case 1: case 2: case 3: {
      int writes = op & 0x200, mode = op & 15, at, p = mode < 4 ? 30 : mode < 12 ? 28 : 26;
      if (mode == 15) { if (writes) push(mem[d]); else mem[d] = (uint8_t)pop(); return 1; }
      if (!writes && mode >= 4 && mode <= 7) {
        uint32_t z = (uint32_t)word(30) | (mode > 5 ? (uint32_t)mem[AT_RAMPZ] << 16 : 0);
        mem[d] = program(z++);
        if (mode & 1) { set_word(30, (int)(z & 0xFFFF)); if (mode > 5) mem[AT_RAMPZ] = (uint8_t)(z >> 16); }
        return 1;
      }
      if (!mode) at = flash[pc++];
      else {
        int by = mode & 3;
        if (mode == 3 || mode == 4 || mode == 8 || mode == 11 || (mode < 12 && !by)) return 0;
        if (by == 2) set_word(p, word(p) - 1);
        at = word(p);
        if (by == 1) set_word(p, at + 1);
      }
      if (writes) store(at, mem[d]);
      else mem[d] = load(at);
      return 1;
    }
    case 4: case 5: {
      int v = mem[d];
      switch (op & 15) {
        case 0: mem[d] = (uint8_t)logic(~v & 255), f[C] = 1; return 1;
        case 1: mem[d] = (uint8_t)minus(0, v, 0, 0); return 1;
        case 2: mem[d] = (uint8_t)(v << 4 | v >> 4); return 1;
        case 3: f[V] = v == 0x7F, mem[d] = (uint8_t)(v + 1), result(v + 1); return 1;
        case 5: mem[d] = (uint8_t)shifted(v >> 1 | (v & 128), v & 1); return 1;
        case 6: mem[d] = (uint8_t)shifted(v >> 1, v & 1); return 1;
        case 7: mem[d] = (uint8_t)shifted(v >> 1 | f[C] << 7, v & 1); return 1;
        case 10: f[V] = v == 0x80, mem[d] = (uint8_t)(v - 1), result(v - 1); return 1;
        case 12: case 13: case 14: case 15: {
          uint32_t to = (uint32_t)((op >> 3 & 0x3E) | (op & 1)) << 16 | flash[pc];
          pc++;
          if (op & 2) call(to);
          else pc = to;
          return 1;
        }
        case 8:
          if (op < 0x9500) { f[op >> 4 & 7] = !(op & 0x80); return 1; }
          if (op == 0x9508 || op == 0x9518) { back(); return 1; }
          if (op == 0x95C8 || op == 0x95D8) { mem[0] = program((uint32_t)word(30) | (op == 0x95D8 ? (uint32_t)mem[AT_RAMPZ] << 16 : 0)); return 1; }
          if (op == 0x9598) { fflush(stdout), exit(0); }
          return op == 0x95A8;
        case 9: {
          uint32_t to = (uint32_t)word(30) | (op & 0x10 ? (uint32_t)mem[AT_EIND] << 16 : 0);
          if (op & 0x100) call(to);
          else pc = to;
          return 1;
        }
      }
      return 0;
    }
    case 6: case 7: {
      int at = 24 + (op >> 3 & 6), by = (op & 15) | (op >> 2 & 0x30), a = word(at), v = (op & 0x100 ? a - by : a + by) & 0xFFFF;
      f[V] = (op & 0x100 ? a & ~v : ~a & v) >> 15 & 1, f[C] = (op & 0x100 ? v & ~a : ~v & a) >> 15 & 1;
      f[Z] = v == 0, f[N] = v >> 15 & 1, f[S] = f[N] ^ f[V];
      set_word(at, v);
      return 1;
    }
    case 8: store(low, load(low) & ~(1 << bit)); return 1;
    case 9: if (!(load(low) >> bit & 1)) skip(); return 1;
    case 10: store(low, load(low) | 1 << bit); return 1;
    case 11: if (load(low) >> bit & 1) skip(); return 1;
    default: product(mem[d] * mem[r], 0); return 1;
  }
}

int main(int argc, char **argv) {
  FILE *file = argc > 1 ? fopen(argv[1], "rb") : NULL;
  uint8_t pair[2];
  if (!file) return fprintf(stderr, "usage: sim PROGRAM.bin INPUT\n"), 2;
  for (int i = 0; i < 131072 && fread(pair, 1, 2, file) == 2; i++) flash[i] = (uint16_t)(pair[0] | pair[1] << 8);
  fclose(file);
  mem[AT_IN] = (uint8_t)(argc > 2 ? atoi(argv[2]) : 0);
  while (step()) {}
  fflush(stdout);
  fprintf(stderr, "stopped on instruction %04x at %05x\n", flash[pc - 1], (pc - 1) * 2);
  return 1;
}
