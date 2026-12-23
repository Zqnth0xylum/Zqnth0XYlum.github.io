/* ルービックキューブの状態管理 (WebAssembly)
 * ビルド: clang --target=wasm32 -O2 -nostdlib -Wl,--no-entry -o cube.wasm cube.c
 */
#define EXPORT(n) __attribute__((export_name(n)))
#define N 26

/* 1キューブ = 位置xyz (-1..1) + 3x3回転行列(行優先) */
static int state[N * 12];
static unsigned seed = 1;
static int last_axis = -1, last_layer = 0;

EXPORT("state") int *get_state(void) { return state; }

EXPORT("reset") void reset(void) {
  int i = 0;
  for (int x = -1; x <= 1; x++)
    for (int y = -1; y <= 1; y++)
      for (int z = -1; z <= 1; z++) {
        if (!x && !y && !z) continue;
        int *c = state + 12 * i++;
        c[0] = x; c[1] = y; c[2] = z;
        for (int k = 0; k < 9; k++) c[3 + k] = (k % 4 == 0);
      }
}

/* axis軸(0=x,1=y,2=z)の layer(-1..1) を dir(±1) 方向へ90度回転 */
EXPORT("rotate") void rotate(int axis, int layer, int dir) {
  int a = (axis + 1) % 3, b = (axis + 2) % 3;
  for (int i = 0; i < N; i++) {
    int *c = state + 12 * i;
    if (c[axis] != layer) continue;
    int p = c[a], q = c[b];
    c[a] = -dir * q; c[b] = dir * p;
    for (int col = 0; col < 3; col++) {
      int u = c[3 + a * 3 + col], v = c[3 + b * 3 + col];
      c[3 + a * 3 + col] = -dir * v;
      c[3 + b * 3 + col] = dir * u;
    }
  }
}

EXPORT("srand") void set_seed(unsigned s) { seed = s ? s : 1; }

static unsigned rnd(unsigned n) {
  seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
  return seed % n;
}

/* 崩し用の手を返す: axis*6 + (layer+1)*2 + (dir>0)。直前と同じ層は避ける */
EXPORT("randomMove") int random_move(void) {
  int axis, layer;
  do {
    axis = rnd(3);
    layer = rnd(2) ? 1 : -1;
  } while (axis == last_axis && layer == last_layer);
  last_axis = axis; last_layer = layer;
  return axis * 6 + (layer + 1) * 2 + rnd(2);
}

/* 全6面がそれぞれ1色なら1。色 = 初期状態でのステッカーの向き */
EXPORT("isSolved") int is_solved(void) {
  int face[6] = {-1, -1, -1, -1, -1, -1};
  int i = 0;
  for (int x = -1; x <= 1; x++)
    for (int y = -1; y <= 1; y++)
      for (int z = -1; z <= 1; z++) {
        if (!x && !y && !z) continue;
        int *c = state + 12 * i++;
        int home[3] = {x, y, z};
        for (int k = 0; k < 3; k++) {
          if (!home[k]) continue;
          int color = k * 2 + (home[k] > 0);
          for (int r = 0; r < 3; r++) {
            int v = c[3 + r * 3 + k] * home[k];
            if (!v) continue;
            int f = r * 2 + (v > 0);
            if (face[f] >= 0 && face[f] != color) return 0;
            face[f] = color;
          }
        }
      }
  return 1;
}
