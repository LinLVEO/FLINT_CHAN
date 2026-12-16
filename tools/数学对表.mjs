                                                                                   
  
      
                                                                                    
                                                                                   
  
                                                             
                                                                            
  
                                    

const mode = (process.argv[2] || 'f147').toLowerCase();

                                                                      
const num = (v) => {
  if (v === 0) return '0.0';
  if (Number.isInteger(v) && Math.abs(v) < 1e15) return v.toFixed(1);
  return v.toExponential().replace('e+', 'e');
};
const f = (v) => (v < 0 ? '(0.0 - ' + num(-v) + ')' : num(v));

const cases = [];
const chk = (expr, want, tol) => cases.push(`  chk(${expr}, ${f(want)}, ${f(tol)});`);

if (mode === 'f147') {
  for (const x of [0.0, 1.0, -1.0, 0.5, 2.0, 10.0, -10.0, 0.001, 20.0, 100.0, -100.0, 700.0, -700.0, 1e-8, 3.5]) {
    chk(`fm_exp(${f(x)})`, Math.exp(x), Math.abs(Math.exp(x)) * 1e-15 + 1e-300);
  }
  for (const x of [1.0, 2.0, 10.0, 0.5, 0.1, 1e-8, 1e8, 12345.6789, 1000.0, Math.E, 3.0, 0.999]) {
    chk(`fm_log(${f(x)})`, Math.log(x), Math.abs(Math.log(x)) * 1e-15 + 1e-16);
  }
  for (const [a, b] of [[2, 10], [2, 0.5], [10, 3], [1.5, -2], [Math.E, Math.PI], [0.5, 0.5], [9, 3], [7, 0.3333333333333333], [1.0001, 1000]]) {
    chk(`fm_pow(${f(a)}, ${f(b)})`, Math.pow(a, b), Math.abs(Math.pow(a, b)) * 1e-15 + 1e-300);
  }
  for (const [y, x] of [[1, 1], [1, 0], [0, 1], [-1, 0], [1, -1], [-1, -1], [0.3, -0.7], [3, -4], [1e-8, 1], [0.0, -1.0], [2, 2], [-2, 2]]) {
    chk(`fm_atan2(${f(y)}, ${f(x)})`, Math.atan2(y, x), 1e-15);
  }
  for (const t of [0, 0.5, 1.0, -1.0, 100.0, 0.41421356237309503, -0.25, 2.5]) {
    chk(`fm_atan(${f(t)})`, Math.atan(t), 1e-15);
  }

  const total = cases.length;
  process.stdout.write(`// f147_exp_log.fl -- lib\\fmath_lib.fl 的 exp / log / pow / atan / atan2 精度判据（2026-12-13）
// 本文件由 \`node tools\\数学对表.mjs f147 > test\\facts\\f147_exp_log.fl\` 生成，别手改数字。
//
// WHY: f138 只钉住 sin/cos/sqrt。exp/log/pow/atan2 是 PROGRESS「下一步」第 1 项，
//   没有判据就等于没实现 —— 这里逐点对表，超差就 exit 1。
// 判据: exit 42 = ${total} 项全部落在容差内（相对 1e-15，见每行第 3 个参数）。
// ⚠️ 只在真 flint 端跑（boot 端没有 double，属既有双端缺口，同 f136 / f137 / f138）。

include "../../lib/fmath_lib.fl"

int g_fail = 0;
int g_n = 0;

int chk(double got, double want, double tol) {
  g_n = g_n + 1;
  double d = got - want;
  if (d < 0.0) { d = 0.0 - d; }
  if (d > tol) { g_fail = g_fail + 1; }
  return 0;
}

int main() {
${cases.join('\n')}

  if (g_n != ${total}) { return 1; }
  if (g_fail != 0) { return 1; }
  return 42;
}
`);
} else {
  let seed = 20261213;
  const rnd = () => { seed = (seed * 1103515245 + 12345) % 2147483648; return seed / 2147483648; };
  for (let i = 0; i < 120; i++) {
    const x = (rnd() * 2 - 1) * 700;
    chk(`fm_exp(${f(x)})`, Math.exp(x), Math.abs(Math.exp(x)) * 1e-14);
  }
  for (let i = 0; i < 120; i++) {
    const x = Math.pow(10, rnd() * 600 - 300);
    chk(`fm_log(${f(x)})`, Math.log(x), Math.abs(Math.log(x)) * 1e-14 + 1e-300);
  }
  for (let i = 0; i < 100; i++) {
    const a = 0.01 + rnd() * 100, b = rnd() * 20 - 10;
    chk(`fm_pow(${f(a)}, ${f(b)})`, Math.pow(a, b), Math.abs(Math.pow(a, b)) * 1e-13 + 1e-300);
  }
  for (let i = 0; i < 100; i++) {
    const y = (rnd() * 2 - 1) * 1e6, x = (rnd() * 2 - 1) * 1e6;
    if (x === 0 && y === 0) continue;
    chk(`fm_atan2(${f(y)}, ${f(x)})`, Math.atan2(y, x), 1e-14);
  }
  process.stdout.write(`// 随机对表（临时，不入库，可随时重建）
include "../lib/fmath_lib.fl"

int g_fail = 0;
int g_n = 0;

int chk(double got, double want, double tol) {
  g_n = g_n + 1;
  double d = got - want;
  if (d < 0.0) { d = 0.0 - d; }
  if (d > tol) { g_fail = g_fail + 1; }
  return 0;
}

int main() {
${cases.join('\n')}

  print(["rand n=", g_n, " fail=", g_fail]);
  if (g_fail != 0) { return 1; }
  return 42;
}
`);
}
console.error('mode=' + mode + ' cases=' + cases.length);
