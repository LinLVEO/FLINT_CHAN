                                                     
                            
"use strict";

                                            
function currentIndentOf(v, s) {
  const lineStart = v.lastIndexOf("\n", s - 1) + 1;
  let n = 0;
  for (let i = lineStart; i < s; i++) {
    if (v[i] === " ") n++;
    else if (v[i] === "\t") n += 2;
    else break;
  }
  return n;
}
function linePrefixOf(v, s) {
  const lineStart = v.lastIndexOf("\n", s - 1) + 1;
  return v.slice(lineStart, s);
}
function lineStartIdxOf(v, s) {
  return v.lastIndexOf("\n", s - 1) + 1;
}
function nextNonSpaceIdxOf(v, s) {
  let i = s;
  while (i < v.length && (v[i] === " " || v[i] === "\t" || v[i] === "\n")) i++;
  return i < v.length ? i : -1;
}
const indentStr = (n) => " ".repeat(Math.max(0, n));

                
function type(state, ch) {
  let { v, s } = state;
  const insert = (text, caretOffset) => {
    const pos = s + (caretOffset === undefined ? text.length : caretOffset);
    return { v: v.slice(0, s) + text + v.slice(s), s: pos };
  };

  if (ch === "\n") {
    const base = currentIndentOf(v, s);
    const prefix = linePrefixOf(v, s).replace(/\s+$/, "");
    let next = base;
    if (prefix.endsWith("{")) next = base + 2;
    else if (prefix.endsWith("}") || prefix.endsWith(")")) next = Math.max(0, base - 2);
    return insert("\n" + indentStr(next), 1 + next);
  }
          
  if (ch === ")" || ch === "]" || ch === "}") {
    const prefixTrim = linePrefixOf(v, s).trim();
    const j = nextNonSpaceIdxOf(v, s);
    if (j >= 0 && v[j] === ch) {
      if (ch === "}" && prefixTrim === "") {
        const ls = lineStartIdxOf(v, s);
        return { v: v.slice(0, ls) + v.slice(j), s: ls + 1 };                      
      }
      return { v, s: j + 1 };
    }
    return insert(ch, 1);
  }
          
  const OPEN_CLOSE = { "(": ")", "[": "]", "{": "}" };
  if (OPEN_CLOSE[ch]) {
    const close = OPEN_CLOSE[ch];
    if (ch === "{") {
      const base = currentIndentOf(v, s);
      const inner = indentStr(base + 2);
      return insert("{\n" + inner + "\n" + indentStr(base) + "}", 2 + inner.length);
    }
    return insert(ch + close, 1);
  }
  return insert(ch, 1);
}

let pass = 0, fail = 0;
function check(name, cond, extra = "") {
  if (cond) { pass++; console.log(`  ✅ ${name}`); }
  else { fail++; console.log(`  ❌ ${name} ${extra}`); }
}

                                     
{
  let st = { v: "", s: 0 };
  for (const c of "int main() ") st = type(st, c);
  st = type(st, "{");                                
  st = type(st, "\n");                                  
  const line2 = st.v.split("\n")[1];
  check("块展开后空行回车 = 2 空格缩进", line2 === "  ", JSON.stringify(line2));
}

                                             
{
  let st = { v: "", s: 0 };
  for (const c of "int main() ") st = type(st, c);
  st = type(st, "{");                         
  for (const c of "return 42;") st = type(st, c);           
  st = type(st, "\n");                  
  const lines = st.v.split("\n");
  check("内容行后回车新行 = 2 空格", lines[2] === "  ", JSON.stringify(lines[2]));
}

                              
{
  let st = { v: "", s: 0 };
  for (const c of "int main() ") st = type(st, c);
  st = type(st, "{");
  for (const c of "return 42;") st = type(st, c);
  st = type(st, "\n");                      
  st = type(st, "}");                               
  const text = st.v;
  check("收尾后无残留空行+重复}", text === "int main() {\n  return 42;\n}", text.replace(/\n/g, "\\n"));
}

                          
{
                                        
  let st = { v: "foo(", s: 4 };
  st = type(st, ")");
  check("输 ) 跳过自动补，无重复", st.v === "foo()", st.v);
}

                         
{
  let st = { v: "", s: 0 };
  for (const c of "int main() ") st = type(st, c);
  st = type(st, "{");                         
  for (const c of "for (int i = 0; i < 3; i = i + 1) ") st = type(st, c);
  st = type(st, "{");                              
  st = type(st, "\n");                        
  const lines = st.v.split("\n");
  check("嵌套 for 块内回车 = 4 空格", lines[2] === "    ", JSON.stringify(lines[2]));
}

console.log(`----\n通过 ${pass} / 失败 ${fail}`);
process.exit(fail > 0 ? 1 : 0);
