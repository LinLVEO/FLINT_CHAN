                                                          
  
                          
                                                                               
                                                                                
                                                                                 
                                                                           
  
                                                     
                                                               
                                                            
                                                                                  
                                                                                       
  
                                                    
                                                                            
                                            
                                                          
                                                              
                                                                                           
                                                                                                
                                                                                    
                                                                                     
                                                                                                    
                                                                                        
                                                                                                         
                                                                      
                                                                                          
                                          
  
            
                                                                              
                                              
                                                                      
                                      
  
                                   
                                                                                      
                                                                                     
                                                                                   
                                                                                       
                                                                                      
                                                                                       
                                                                 
  
                                                                                       
                                                                                     
                                                                                     
                                                          
  
                                                           
   

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <io.h>
#include <fcntl.h>

#define MAX_BP      256
#define MAX_THREADS 64
#define MAX_LINE    65536

                                                                        
                                                                         
                                                                        
typedef struct { char *p; size_t len, cap; } SB;

static void sb_init(SB *b) { b->p = NULL; b->len = 0; b->cap = 0; }
static void sb_free(SB *b) { free(b->p); b->p = NULL; b->len = b->cap = 0; }

static void sb_grow(SB *b, size_t need) {
    if (b->len + need + 1 <= b->cap) return;
    size_t nc = b->cap ? b->cap : 256;
    while (nc < b->len + need + 1) nc *= 2;
    b->p = (char *)realloc(b->p, nc);
    if (!b->p) { fprintf(stderr, "dbgcore: out of memory\n"); exit(90); }
    b->cap = nc;
}
static void sb_putn(SB *b, const char *s, size_t n) {
    sb_grow(b, n); memcpy(b->p + b->len, s, n); b->len += n; b->p[b->len] = 0;
}
static void sb_puts(SB *b, const char *s) { sb_putn(b, s, strlen(s)); }
static void sb_putc(SB *b, char c) { sb_putn(b, &c, 1); }

static void sb_printf(SB *b, const char *fmt, ...) {
    char tmp[8192];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if ((size_t)n >= sizeof(tmp)) n = (int)sizeof(tmp) - 1;
    sb_putn(b, tmp, (size_t)n);
}

                                                                          
static void sb_jstr(SB *b, const char *s) {
    sb_putc(b, '"');
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned char c = *p;
        switch (c) {
        case '"':  sb_puts(b, "\\\""); break;
        case '\\': sb_puts(b, "\\\\"); break;
        case '\b': sb_puts(b, "\\b"); break;
        case '\f': sb_puts(b, "\\f"); break;
        case '\n': sb_puts(b, "\\n"); break;
        case '\r': sb_puts(b, "\\r"); break;
        case '\t': sb_puts(b, "\\t"); break;
        default:
            if (c < 0x20) sb_printf(b, "\\u%04x", (unsigned)c);
            else sb_putc(b, (char)c);
        }
    }
    sb_putc(b, '"');
}

static void emit_line(SB *b) {
    fwrite(b->p, 1, b->len, stdout);
    fputc('\n', stdout);
    fflush(stdout);
    sb_free(b);
}

                                                                        
                                                                          
                                                                        
static const char *j_ws(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}
static const char *j_skip_str(const char *p) {               
    p++;
    while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
    if (*p) p++;
    return p;
}
static const char *j_skip_val(const char *p) {
    p = j_ws(p);
    if (*p == '"') return j_skip_str(p);
    if (*p == '{' || *p == '[') {
        char open = *p, close = (open == '{') ? '}' : ']';
        int depth = 0;
        while (*p) {
            if (*p == '"') { p = j_skip_str(p); continue; }
            if (*p == open) depth++;
            else if (*p == close) { depth--; p++; if (!depth) return p; continue; }
            p++;
        }
        return p;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']') p++;
    return p;
}

                                                                   
static char *j_decode_str(const char *p, const char **endp) {
    if (*p != '"') return NULL;
    p++;
    size_t cap = strlen(p) + 1, len = 0;
    char *out = (char *)malloc(cap);
    while (*p && *p != '"') {
        unsigned int cp = 0;
        if (*p == '\\') {
            p++;
            switch (*p) {
            case 'n': cp = '\n'; p++; break;
            case 't': cp = '\t'; p++; break;
            case 'r': cp = '\r'; p++; break;
            case 'b': cp = '\b'; p++; break;
            case 'f': cp = '\f'; p++; break;
            case '"': cp = '"';  p++; break;
            case '\\': cp = '\\'; p++; break;
            case '/': cp = '/';  p++; break;
            case 'u': {
                unsigned int v = 0; int i;
                p++;
                for (i = 0; i < 4 && p[i]; i++) {
                    char h = p[i];
                    v <<= 4;
                    if (h >= '0' && h <= '9') v |= (unsigned)(h - '0');
                    else if (h >= 'a' && h <= 'f') v |= (unsigned)(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') v |= (unsigned)(h - 'A' + 10);
                }
                p += i;
                cp = v;
                break;
            }
            default: cp = (unsigned char)*p; p++; break;
            }
        } else {
            cp = (unsigned char)*p++;
        }
        if (len + 5 >= cap) { cap = cap * 2 + 8; out = (char *)realloc(out, cap); }
        if (cp < 0x80) out[len++] = (char)cp;
        else if (cp < 0x800) {
            out[len++] = (char)(0xC0 | (cp >> 6));
            out[len++] = (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out[len++] = (char)(0xE0 | (cp >> 12));
            out[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[len++] = (char)(0x80 | (cp & 0x3F));
        } else {
            out[len++] = (char)(0xF0 | (cp >> 18));
            out[len++] = (char)(0x80 | ((cp >> 12) & 0x3F));
            out[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[len++] = (char)(0x80 | (cp & 0x3F));
        }
    }
    out[len] = 0;
    if (endp) *endp = (*p == '"') ? p + 1 : p;
    return out;
}

                                                                                   
static const char *j_find(const char *json, const char *key) {
    const char *p = j_ws(json);
    if (*p != '{') return NULL;
    p++;
    for (;;) {
        p = j_ws(p);
        if (*p == '}' || !*p) return NULL;
        if (*p != '"') return NULL;
        const char *kend;
        char *k = j_decode_str(p, &kend);
        if (!k) return NULL;
        p = j_ws(kend);
        if (*p != ':') { free(k); return NULL; }
        p = j_ws(p + 1);
        if (strcmp(k, key) == 0) { free(k); return p; }
        free(k);
        p = j_skip_val(p);
        p = j_ws(p);
        if (*p == ',') p++;
    }
}

static char *j_str(const char *json, const char *key) {
    const char *v = j_find(json, key);
    if (!v || *v != '"') return NULL;
    return j_decode_str(v, NULL);
}

static int j_i64(const char *json, const char *key, unsigned long long *out) {
    const char *v = j_find(json, key);
    if (!v) return 0;
    v = j_ws(v);
    if (*v == '"') { v++; }
    char *end = NULL;
    unsigned long long n = strtoull(v, &end, 0);
    if (end == v) return 0;
    *out = n;
    return 1;
}

static int j_bool(const char *json, const char *key, int *out) {
    const char *v = j_find(json, key);
    if (!v) return 0;
    v = j_ws(v);
    if (!strncmp(v, "true", 4)) { *out = 1; return 1; }
    if (!strncmp(v, "false", 5)) { *out = 0; return 1; }
    if (*v == '1') { *out = 1; return 1; }
    if (*v == '0') { *out = 0; return 1; }
    return 0;
}

                                                                        
                                                                         
                                                                        
typedef struct {
    ULONG_PTR addr;
    unsigned char orig;                                      
    int used;
    int temp;                                                        
} BP;

typedef struct { DWORD tid; HANDLE h; } THREAD_ENT;

typedef enum { ST_IDLE = 0, ST_RUNNING = 1, ST_EXITED = 2 } State;

static BP        g_bps[MAX_BP];
static THREAD_ENT g_threads[MAX_THREADS];
static int       g_nthreads = 0;

static State     g_state = ST_IDLE;
static HANDLE    g_proc = NULL;
static HANDLE    g_job = NULL;
static DWORD     g_pid = 0;
static DWORD     g_mainTid = 0;
static ULONG_PTR g_imageBase = 0;
static int       g_stopOnEntry = 0;
static int       g_entryDone = 0;                                                  
static int       g_pauseRequested = 0;
static int       g_attach = 0;                                                      
static int       g_detached = 0;                                                  

                                                                          
static DWORD     g_lastPid = 0, g_lastTid = 0;
static DWORD     g_stopTid = 0;                                           
static ULONG_PTR g_stopAddr = 0;

                                          
static ULONG_PTR g_suspendedBp = 0;                                              
static int       g_afterStep = 0;                                                       
static int       g_tempArmed = 0;                                                  
static ULONG_PTR g_tempAddr = 0;

static char      g_inbuf[MAX_LINE * 4];
static size_t    g_inlen = 0;

                                                                        
                                                                         
                                                                        
static void out_err(unsigned long long id, const char *code, const char *msg) {
    SB b; sb_init(&b);
    sb_printf(&b, "{\"id\":%llu,\"ok\":false,\"code\":", id);
    sb_jstr(&b, code);
    sb_puts(&b, ",\"message\":");
    sb_jstr(&b, msg);
    sb_puts(&b, "}");
    emit_line(&b);
}

static void out_ok_prefix(SB *b, unsigned long long id) {
    sb_printf(b, "{\"id\":%llu,\"ok\":true", id);
}

static int read_mem(ULONG_PTR addr, void *buf, SIZE_T len) {
    SIZE_T got = 0;
    if (!g_proc) return 0;
    if (!ReadProcessMemory(g_proc, (LPCVOID)addr, buf, len, &got)) return 0;
    return got == len;
}

static int read_qword(ULONG_PTR addr, unsigned long long *out) {
    return read_mem(addr, out, 8);
}

static int write_code(ULONG_PTR addr, const unsigned char *data, SIZE_T len) {
    DWORD old = 0, tmp = 0;
    SIZE_T written = 0;
    if (!g_proc) return 0;
    if (!VirtualProtectEx(g_proc, (LPVOID)addr, len, PAGE_EXECUTE_READWRITE, &old)) return 0;
    BOOL ok = WriteProcessMemory(g_proc, (LPVOID)addr, data, len, &written);
    VirtualProtectEx(g_proc, (LPVOID)addr, len, old, &tmp);
    FlushInstructionCache(g_proc, (LPCVOID)addr, len);
    return ok && written == len;
}

static THREAD_ENT *th_find(DWORD tid) {
    for (int i = 0; i < g_nthreads; i++) if (g_threads[i].tid == tid) return &g_threads[i];
    return NULL;
}
static void th_add(DWORD tid, HANDLE h) {
    if (th_find(tid)) { CloseHandle(h); return; }
    if (g_nthreads >= MAX_THREADS) { CloseHandle(h); return; }
    g_threads[g_nthreads].tid = tid;
    g_threads[g_nthreads].h = h;
    g_nthreads++;
}
static void th_remove(DWORD tid) {
    for (int i = 0; i < g_nthreads; i++) {
        if (g_threads[i].tid == tid) {
            CloseHandle(g_threads[i].h);
            g_threads[i] = g_threads[g_nthreads - 1];
            g_nthreads--;
            return;
        }
    }
}
static HANDLE th_handle(DWORD tid) {
    THREAD_ENT *t = th_find(tid);
    if (t) return t->h;
    HANDLE h = OpenThread(THREAD_ALL_ACCESS, FALSE, tid);
    if (h) th_add(tid, h);
    return h;
}

static int get_ctx(DWORD tid, CONTEXT *c) {
    HANDLE h = th_handle(tid);
    if (!h) return 0;
    memset(c, 0, sizeof(*c));
    c->ContextFlags = CONTEXT_FULL;
    return GetThreadContext(h, c) ? 1 : 0;
}
static int set_ctx(DWORD tid, CONTEXT *c) {
    HANDLE h = th_handle(tid);
    if (!h) return 0;
    return SetThreadContext(h, c) ? 1 : 0;
}

static BP *bp_find(ULONG_PTR addr) {
    for (int i = 0; i < MAX_BP; i++)
        if (g_bps[i].used && g_bps[i].addr == addr) return &g_bps[i];
    return NULL;
}

                                                              
static int bp_install(ULONG_PTR addr, int temp) {
    BP *b = bp_find(addr);
    if (b) { b->temp = b->temp || temp; return 1; }
    unsigned char orig = 0;
    if (!read_mem(addr, &orig, 1)) return 0;
    unsigned char cc = 0xCC;
    if (!write_code(addr, &cc, 1)) return 0;
    for (int i = 0; i < MAX_BP; i++) {
        if (!g_bps[i].used) {
            g_bps[i].used = 1;
            g_bps[i].addr = addr;
            g_bps[i].orig = orig;
            g_bps[i].temp = temp;
            return 1;
        }
    }
    write_code(addr, &orig, 1);
    return 0;
}

                                                
static int bp_remove(ULONG_PTR addr) {
    BP *b = bp_find(addr);
    if (!b) return 0;
    int ok = write_code(addr, &b->orig, 1);
    b->used = 0;
    b->addr = 0;
    b->temp = 0;
    return ok;
}

                                                                           
static int bp_reinsert(ULONG_PTR addr) {
    BP *b = bp_find(addr);
    if (!b) return 0;
    unsigned char cc = 0xCC;
    return write_code(addr, &cc, 1);
}

                                                                        
                                                                         
                                                                        
static void emit_stopped(const char *reason, DWORD tid, ULONG_PTR addr, int withBp) {
    SB b; sb_init(&b);
    b.len = 0;
    sb_puts(&b, "{\"event\":\"stopped\",\"reason\":");
    sb_jstr(&b, reason);
    sb_printf(&b, ",\"threadId\":%lu,\"addr\":%llu,\"addrHex\":\"0x%llx\"",
              (unsigned long)tid, (unsigned long long)addr, (unsigned long long)addr);
    if (withBp) sb_printf(&b, ",\"bpAddr\":%llu", (unsigned long long)addr);
    sb_puts(&b, "}");
    emit_line(&b);

    g_state = ST_IDLE;
    g_stopTid = tid;
    g_stopAddr = addr;
    g_pauseRequested = 0;
}

static void ctx_continue(void) {
    ContinueDebugEvent(g_lastPid, g_lastTid, DBG_CONTINUE);
}

                                                                        
                                                                         
                                                                        
static void handle_exception(DEBUG_EVENT *de, int *stopped) {
    EXCEPTION_DEBUG_INFO *ei = &de->u.Exception;
    DWORD code = ei->ExceptionRecord.ExceptionCode;
    ULONG_PTR addr = (ULONG_PTR)ei->ExceptionRecord.ExceptionAddress;
    int firstChance = (ei->ExceptionRecord.ExceptionFlags & EXCEPTION_NONCONTINUABLE) == 0;

    if (code == EXCEPTION_BREAKPOINT) {
                                                                                   
                                                                                      
                                                                          
                                                                                  
        if (addr != 0) {
            ULONG_PTR hit = addr;
            BP *b = bp_find(hit);
            if (!b && addr > 0) { hit = addr - 1; b = bp_find(hit); }
            if (b) {
                int wasTemp = b->temp;
                                                                                  
                CONTEXT c;
                write_code(hit, &b->orig, 1);
                if (get_ctx(de->dwThreadId, &c)) {
                    c.Rip = (DWORD64)hit;
                    set_ctx(de->dwThreadId, &c);
                }
                if (wasTemp) {
                                                      
                    b->used = 0; b->addr = 0; b->temp = 0;
                    g_suspendedBp = 0;
                    g_tempArmed = 0;
                    *stopped = 1;
                    emit_stopped("step", de->dwThreadId, hit, 0);
                    return;
                }
                g_suspendedBp = hit;
                *stopped = 1;
                emit_stopped("breakpoint", de->dwThreadId, hit, 1);
                return;
            }
        }
        if (g_pauseRequested) {
            *stopped = 1;
            emit_stopped("pause", de->dwThreadId, addr, 0);
            return;
        }
        if (firstChance && !g_entryDone) {
                                                                                   
                                                                                      
            if (g_stopOnEntry) {
                g_entryDone = 1;
                *stopped = 1;
                emit_stopped("entry", de->dwThreadId, addr, 0);
                return;
            }
            ctx_continue();                                            
            return;
        }
                                                                        
        ctx_continue();
        return;
    }

    if (code == EXCEPTION_SINGLE_STEP) {
        CONTEXT c;
        if (g_suspendedBp) {
            ULONG_PTR off = g_suspendedBp;
            g_suspendedBp = 0;
            bp_reinsert(off);
            if (get_ctx(de->dwThreadId, &c)) {
                c.EFlags &= ~(DWORD)0x100;
                set_ctx(de->dwThreadId, &c);
            }
            if (g_afterStep) {
                g_afterStep = 0;
                *stopped = 1;
                emit_stopped("step", de->dwThreadId, off, 0);
                return;
            }
            ctx_continue();                                                       
            return;
        }
        if (get_ctx(de->dwThreadId, &c)) {
            c.EFlags &= ~(DWORD)0x100;
            set_ctx(de->dwThreadId, &c);
        }
        g_afterStep = 0;
        *stopped = 1;
        emit_stopped("step", de->dwThreadId, addr, 0);
        return;
    }

                                                                               
    {
        SB b; sb_init(&b);
        sb_puts(&b, "{\"event\":\"exception\",\"code\":");
        char hex[32];
        snprintf(hex, sizeof(hex), "0x%08lx", (unsigned long)code);
        sb_jstr(&b, hex);
        sb_printf(&b, ",\"addr\":%llu,\"firstChance\":%s}",
                  (unsigned long long)addr, firstChance ? "true" : "false");
        emit_line(&b);
    }
    ContinueDebugEvent(g_lastPid, g_lastTid, DBG_EXCEPTION_NOT_HANDLED);
    *stopped = 1;                                                               
    return;
}

static void handle_event(DEBUG_EVENT *de, int *stopped) {
    g_lastPid = de->dwProcessId;
    g_lastTid = de->dwThreadId;

    switch (de->dwDebugEventCode) {
    case CREATE_PROCESS_DEBUG_EVENT:
                                                                                    
                                                                                       
        if (de->u.CreateProcessInfo.hProcess) g_proc = de->u.CreateProcessInfo.hProcess;
        if (!g_proc) g_proc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, de->dwProcessId);
        g_pid = de->dwProcessId;
        g_mainTid = de->dwThreadId;
        g_imageBase = (ULONG_PTR)de->u.CreateProcessInfo.lpBaseOfImage;
        if (de->u.CreateProcessInfo.hThread) th_add(de->dwThreadId, de->u.CreateProcessInfo.hThread);
        if (de->u.CreateProcessInfo.hFile) CloseHandle(de->u.CreateProcessInfo.hFile);
        if (g_stopOnEntry && !g_attach) {
            g_entryDone = 1;
            *stopped = 1;
            emit_stopped("entry", de->dwThreadId, (ULONG_PTR)0, 0);
            return;
        }
        ctx_continue();
        return;

    case CREATE_THREAD_DEBUG_EVENT:
        th_add(de->dwThreadId, de->u.CreateThread.hThread);
        ctx_continue();
        return;

    case EXIT_THREAD_DEBUG_EVENT:
        th_remove(de->dwThreadId);
        ctx_continue();
        return;

    case LOAD_DLL_DEBUG_EVENT:
        if (de->u.LoadDll.hFile) CloseHandle(de->u.LoadDll.hFile);
        ctx_continue();
        return;

    case UNLOAD_DLL_DEBUG_EVENT:
        ctx_continue();
        return;

    case OUTPUT_DEBUG_STRING_EVENT:
        ctx_continue();
        return;

    case EXCEPTION_DEBUG_EVENT:
        handle_exception(de, stopped);
        return;

    case EXIT_PROCESS_DEBUG_EVENT: {
        SB b; sb_init(&b);
        sb_printf(&b, "{\"event\":\"exited\",\"exitCode\":%lu}",
                  (unsigned long)de->u.ExitProcess.dwExitCode);
        emit_line(&b);
        for (int i = 0; i < g_nthreads; i++) CloseHandle(g_threads[i].h);
        g_nthreads = 0;
        g_state = ST_EXITED;
        *stopped = 1;
        return;
    }
    default:
        ctx_continue();
        return;
    }
}

                                                                        
                                                                         
                                                                        
static void cmd_launch(unsigned long long id, const char *line) {
    char *exe = j_str(line, "exe");
    if (!exe) { out_err(id, "E-ARG", "launch needs exe"); return; }

    char *args = j_str(line, "args");
    char *cwd  = j_str(line, "cwd");
    char *outPath = j_str(line, "outPath");
    char *errPath = j_str(line, "errPath");
    int stopOnEntry = 1;
    j_bool(line, "stopOnEntry", &stopOnEntry);

                                                                                
    wchar_t *envBlock = NULL;
    const char *envObj = j_find(line, "env");
    if (envObj && *j_ws(envObj) == '{') {
        const char *p = j_ws(envObj) + 1;
        SB eb; sb_init(&eb);
        int count = 0;
        for (;;) {
            p = j_ws(p);
            if (*p == '}' || !*p) break;
            if (*p != '"') break;
            const char *kend;
            char *k = j_decode_str(p, &kend);
            p = j_ws(kend);
            if (*p != ':') { free(k); break; }
            p = j_ws(p + 1);
            char *v = NULL;
            if (*p == '"') v = j_decode_str(p, NULL);
            if (!v) v = strdup("");
            p = j_skip_val(p);
            p = j_ws(p);
            if (*p == ',') p++;
            if (k && *k) {
                sb_puts(&eb, k);
                sb_putc(&eb, '=');
                sb_puts(&eb, v);
                sb_putc(&eb, 0);
                count++;
            }
            free(k); free(v);
            if (count > 4096) break;
        }
        sb_putc(&eb, 0);
        if (count > 0) {
            int wlen = MultiByteToWideChar(CP_UTF8, 0, eb.p, (int)(eb.len + 1), NULL, 0);
            envBlock = (wchar_t *)malloc((size_t)wlen * sizeof(wchar_t) + sizeof(wchar_t));
            MultiByteToWideChar(CP_UTF8, 0, eb.p, (int)(eb.len + 1), envBlock, wlen);
                                                     
            envBlock[wlen] = 0;
        }
        sb_free(&eb);
    }

                            
    wchar_t exeW[32768], cwdW[32768];
    MultiByteToWideChar(CP_UTF8, 0, exe, -1, exeW, 32768);
    if (cwd) MultiByteToWideChar(CP_UTF8, 0, cwd, -1, cwdW, 32768);

                                  
    wchar_t cmd[32768];
    if (args && *args) {
        wchar_t argsW[16384];
        MultiByteToWideChar(CP_UTF8, 0, args, -1, argsW, 16384);
        _snwprintf(cmd, 32767, L"\"%ls\" %ls", exeW, argsW);
    } else {
        _snwprintf(cmd, 32767, L"\"%ls\"", exeW);
    }
    cmd[32767] = 0;

                                                                             
                                                                     
    SECURITY_ATTRIBUTES sa;
    memset(&sa, 0, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    HANDLE hOut = INVALID_HANDLE_VALUE, hErr = INVALID_HANDLE_VALUE, hNul = INVALID_HANDLE_VALUE;
    wchar_t outW[32768], errW[32768];
    if (outPath) MultiByteToWideChar(CP_UTF8, 0, outPath, -1, outW, 32768);
    if (errPath) MultiByteToWideChar(CP_UTF8, 0, errPath, -1, errW, 32768);
    if (outPath) hOut = CreateFileW(outW, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (errPath) hErr = CreateFileW(errW, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    hNul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                       &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    STARTUPINFOW si;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = (hOut != INVALID_HANDLE_VALUE) ? hOut : GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError  = (hErr != INVALID_HANDLE_VALUE) ? hErr : si.hStdOutput;
    si.hStdInput  = (hNul != INVALID_HANDLE_VALUE) ? hNul : GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof(pi));

    DWORD flags = CREATE_NO_WINDOW | DEBUG_ONLY_THIS_PROCESS;
    if (envBlock) flags |= CREATE_UNICODE_ENVIRONMENT;

    BOOL ok = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, flags,
                             envBlock, cwd ? cwdW : NULL, &si, &pi);
    DWORD err = GetLastError();

    if (hOut != INVALID_HANDLE_VALUE) CloseHandle(hOut);
    if (hErr != INVALID_HANDLE_VALUE) CloseHandle(hErr);
    if (hNul != INVALID_HANDLE_VALUE) CloseHandle(hNul);
    if (envBlock) free(envBlock);

    if (!ok) {
        char msg[512];
        snprintf(msg, sizeof(msg), "CreateProcessW failed, GetLastError=%lu", (unsigned long)err);
        out_err(id, "E-LAUNCH", msg);
        free(exe); free(args); free(cwd); free(outPath); free(errPath);
        return;
    }

    g_proc = pi.hProcess;                                                                   
    g_pid = pi.dwProcessId;
    if (pi.hThread) CloseHandle(pi.hThread);

                                                                                 
    g_job = CreateJobObjectW(NULL, NULL);
    if (g_job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION jl;
        memset(&jl, 0, sizeof(jl));
        jl.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &jl, sizeof(jl));
        AssignProcessToJobObject(g_job, g_proc);
    }

    g_stopOnEntry = stopOnEntry;
    g_state = ST_RUNNING;

    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_printf(&b, ",\"pid\":%lu", (unsigned long)pi.dwProcessId);
    if (outPath) { sb_puts(&b, ",\"outPath\":"); sb_jstr(&b, outPath); }
    if (errPath) { sb_puts(&b, ",\"errPath\":"); sb_jstr(&b, errPath); }
    sb_puts(&b, "}");
    emit_line(&b);

    free(exe); free(args); free(cwd); free(outPath); free(errPath);
}

                                                                        
                                                                         
                                                                        
static int process_exe_path(DWORD pid, char *out, size_t cap) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    wchar_t w[32768];
    DWORD n = (DWORD)(sizeof(w) / sizeof(w[0]));
    int got = 0;
    if (!h) return 0;
    if (QueryFullProcessImageNameW(h, 0, w, &n)) {
        int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)cap, NULL, NULL);
        got = len > 0 ? 1 : 0;
    }
    CloseHandle(h);
    return got;
}

static void cmd_attach(unsigned long long id, const char *line) {
    unsigned long long pid = 0;
    if (!j_i64(line, "pid", &pid) || pid == 0 || pid > 0xFFFFFFFFULL) {
        out_err(id, "E-ARG", "attach needs a nonzero 32-bit pid");
        return;
    }
    if (g_proc || g_state == ST_RUNNING) {
        out_err(id, "E-BUSY", "this kernel already owns a target");
        return;
    }

                                                                                 
                                                        
    DebugSetProcessKillOnExit(FALSE);

    if (!DebugActiveProcess((DWORD)pid)) {
        char msg[256];
        snprintf(msg, sizeof(msg), "DebugActiveProcess(%lu) failed, GetLastError=%lu",
                 (unsigned long)pid, (unsigned long)GetLastError());
        out_err(id, "E-ATTACH", msg);
        return;
    }

    g_attach = 1;
    g_stopOnEntry = 0;
    g_entryDone = 1;
    g_detached = 0;
    g_pid = (DWORD)pid;
    g_proc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, (DWORD)pid);
    if (!g_proc) g_proc = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ |
                                      PROCESS_VM_WRITE | PROCESS_VM_OPERATION,
                                      FALSE, (DWORD)pid);
    g_state = ST_RUNNING;

    char exe[32768];
    exe[0] = 0;
    process_exe_path((DWORD)pid, exe, sizeof(exe));

    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_printf(&b, ",\"pid\":%lu,\"mode\":\"attach\"", (unsigned long)pid);
    if (exe[0]) { sb_puts(&b, ",\"exe\":"); sb_jstr(&b, exe); }
    sb_puts(&b, "}");
    emit_line(&b);

                                                                                
                                                                                   
    g_pauseRequested = 1;
    if (!g_proc || !DebugBreakProcess(g_proc)) {
        g_pauseRequested = 0;
                                                                         
    }
}

static void cmd_break(unsigned long long id, const char *line, const char *cmd) {
    unsigned long long addr = 0;
    if (!j_i64(line, "addr", &addr)) { out_err(id, "E-ARG", "needs addr"); return; }
    if (g_state != ST_IDLE) { out_err(id, "E-NOT-STOPPED", "target is not stopped"); return; }
    if (!g_proc) { out_err(id, "E-NO-PROCESS", "no process"); return; }

    if (!strcmp(cmd, "break")) {
        BP *ex = bp_find((ULONG_PTR)addr);
        unsigned char prev = ex ? ex->orig : 0;
        if (!ex) {
            if (!read_mem((ULONG_PTR)addr, &prev, 1)) {
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "ReadProcessMemory failed at 0x%llx (GetLastError=%lu); "
                         "the address must be readable in the target -- check the module base",
                         (unsigned long long)addr, (unsigned long)GetLastError());
                out_err(id, "E-READ", msg);
                return;
            }
            if (!bp_install((ULONG_PTR)addr, 0)) {
                out_err(id, "E-WRITE", "could not write 0xCC (VirtualProtectEx/WriteProcessMemory failed)");
                return;
            }
        }
        SB b; sb_init(&b);
        out_ok_prefix(&b, id);
        sb_printf(&b, ",\"addr\":%llu,\"prev\":%u}", (unsigned long long)addr, (unsigned)prev);
        emit_line(&b);
        return;
    }

                 
    if (!bp_find((ULONG_PTR)addr)) { out_err(id, "E-NO-BP", "no breakpoint at that address"); return; }
    if (!bp_remove((ULONG_PTR)addr)) {
        out_err(id, "E-WRITE", "could not restore the original byte");
        return;
    }
    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_puts(&b, "}");
    emit_line(&b);
}

static void cmd_resume(unsigned long long id, const char *line) {
    char *mode = j_str(line, "mode");
    unsigned long long tempAddr = 0;
    int hasTemp = j_i64(line, "tempAddr", &tempAddr);
    if (!mode) { out_err(id, "E-ARG", "needs mode"); return; }
    if (g_state != ST_IDLE) { out_err(id, "E-NOT-STOPPED", "target is not stopped"); free(mode); return; }
    if (!g_proc) { out_err(id, "E-NO-PROCESS", "no process"); free(mode); return; }

    CONTEXT c;
    int haveCtx = get_ctx(g_stopTid, &c);

                                                            
    if (hasTemp) {
        if (!bp_install((ULONG_PTR)tempAddr, 1)) {
            out_err(id, "E-WRITE", "could not arm the step breakpoint");
            free(mode);
            return;
        }
        g_tempArmed = 1;
        g_tempAddr = (ULONG_PTR)tempAddr;
    }

                                                                              
    {
        SB b; sb_init(&b);
        out_ok_prefix(&b, id);
        sb_puts(&b, "}");
        emit_line(&b);
    }

    g_afterStep = (!strcmp(mode, "stepIn")) ? 1 : 0;
    g_state = ST_RUNNING;

    if (g_suspendedBp) {
                                                                                 
                                                                                     
        if (haveCtx) {
            c.EFlags |= 0x100;
            set_ctx(g_stopTid, &c);
        }
        ContinueDebugEvent(g_lastPid, g_lastTid, DBG_CONTINUE);
    } else if (!strcmp(mode, "stepIn") && haveCtx) {
        c.EFlags |= 0x100;
        set_ctx(g_stopTid, &c);
        ContinueDebugEvent(g_lastPid, g_lastTid, DBG_CONTINUE);
    } else {
        ContinueDebugEvent(g_lastPid, g_lastTid, DBG_CONTINUE);
    }
    free(mode);
}

static void cmd_pause(unsigned long long id) {
    if (g_state != ST_RUNNING || !g_proc) {
        out_err(id, "E-NOT-RUNNING", "target is not running");
        return;
    }
    g_pauseRequested = 1;
    if (!DebugBreakProcess(g_proc)) {
        g_pauseRequested = 0;
        out_err(id, "E-PAUSE", "DebugBreakProcess failed");
        return;
    }
    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_puts(&b, "}");
    emit_line(&b);
}

static void cmd_terminate(unsigned long long id) {
                                                                              
                                                                         
    if (g_attach) {
        int restored = 0;
        for (int i = 0; i < MAX_BP; i++) {
            if (!g_bps[i].used) continue;
            if (write_code(g_bps[i].addr, &g_bps[i].orig, 1)) restored++;
            g_bps[i].used = 0;
            g_bps[i].addr = 0;
            g_bps[i].temp = 0;
        }
        g_suspendedBp = 0;
        g_afterStep = 0;
        g_tempArmed = 0;
        if (g_state == ST_IDLE && g_lastPid) {
            g_state = ST_RUNNING;
            ContinueDebugEvent(g_lastPid, g_lastTid, DBG_CONTINUE);
            Sleep(30);
        }
        BOOL ok = g_detached ? TRUE : DebugActiveProcessStop(g_pid);
        g_detached = ok ? 1 : 0;

        SB b; sb_init(&b);
        out_ok_prefix(&b, id);
        sb_printf(&b, ",\"mode\":\"attach\",\"detached\":%s,\"killed\":false,\"restored\":%d}",
                  ok ? "true" : "false", restored);
        emit_line(&b);

        if (ok) {
                                                                                     
                                                                               
            g_state = ST_EXITED;
            Sleep(50);
            exit(0);
        }
        return;
    }

    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_printf(&b, ",\"mode\":\"launch\",\"killed\":%s}", g_proc ? "true" : "false");
    emit_line(&b);

    if (!g_proc) return;
    if (g_job) {
        TerminateJobObject(g_job, 1);
    } else {
        TerminateProcess(g_proc, 1);
    }
                                                                 
    if (g_state == ST_IDLE) ContinueDebugEvent(g_lastPid, g_lastTid, DBG_CONTINUE);
    g_state = ST_RUNNING;
}

static void cmd_regs(unsigned long long id) {
    if (g_state != ST_IDLE) { out_err(id, "E-NOT-STOPPED", "target is not stopped"); return; }
    CONTEXT c;
    if (!get_ctx(g_stopTid, &c)) { out_err(id, "E-CTX", "GetThreadContext failed"); return; }
    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_printf(&b,
        ",\"regs\":{\"rax\":%llu,\"rbx\":%llu,\"rcx\":%llu,\"rdx\":%llu,"
        "\"rsi\":%llu,\"rdi\":%llu,\"rbp\":%llu,\"rsp\":%llu,"
        "\"r8\":%llu,\"r9\":%llu,\"r10\":%llu,\"r11\":%llu,"
        "\"r12\":%llu,\"r13\":%llu,\"r14\":%llu,\"r15\":%llu,"
        "\"rip\":%llu,\"eflags\":%llu}}",
        (unsigned long long)c.Rax, (unsigned long long)c.Rbx,
        (unsigned long long)c.Rcx, (unsigned long long)c.Rdx,
        (unsigned long long)c.Rsi, (unsigned long long)c.Rdi,
        (unsigned long long)c.Rbp, (unsigned long long)c.Rsp,
        (unsigned long long)c.R8,  (unsigned long long)c.R9,
        (unsigned long long)c.R10, (unsigned long long)c.R11,
        (unsigned long long)c.R12, (unsigned long long)c.R13,
        (unsigned long long)c.R14, (unsigned long long)c.R15,
        (unsigned long long)c.Rip, (unsigned long long)c.EFlags);
    emit_line(&b);
}

static void cmd_stack(unsigned long long id, const char *line) {
    unsigned long long max = 64;
    j_i64(line, "max", &max);
    if (max == 0 || max > 64) max = 64;
    if (g_state != ST_IDLE) { out_err(id, "E-NOT-STOPPED", "target is not stopped"); return; }
    CONTEXT c;
    if (!get_ctx(g_stopTid, &c)) { out_err(id, "E-CTX", "GetThreadContext failed"); return; }

    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_puts(&b, ",\"frames\":[");
    sb_printf(&b, "{\"rip\":%llu,\"rbp\":%llu}",
              (unsigned long long)c.Rip, (unsigned long long)c.Rbp);

    int truncated = 0;
    const char *why = "";
    unsigned long long count = 1;
    unsigned long long cur = c.Rbp;

    for (;;) {
        if (count >= max) { truncated = 1; why = "frame-limit"; break; }
        if (cur == 0) { break; }                                                 
        if (cur & 7) { truncated = 1; why = "rbp-unaligned"; break; }
        unsigned long long next = 0, ret = 0;
        if (!read_qword((ULONG_PTR)cur, &next)) { truncated = 1; why = "read [rbp] failed"; break; }
        if (!read_qword((ULONG_PTR)(cur + 8), &ret)) { truncated = 1; why = "read [rbp+8] failed"; break; }
        if (ret == 0) { truncated = 1; why = "return address is null"; break; }
        if (next != 0 && next <= cur) { truncated = 1; why = "rbp chain is not increasing"; break; }
        if (next > 0x7FFFFFFF0000ULL) { truncated = 1; why = "next rbp out of range"; break; }
        sb_printf(&b, ",{\"rip\":%llu,\"rbp\":%llu}",
                  (unsigned long long)ret, (unsigned long long)next);
        count++;
        cur = next;
        if (next == 0) break;                                                                     
    }
    sb_printf(&b, "],\"truncated\":%s,\"reason\":", truncated ? "true" : "false");
    sb_jstr(&b, why);
    sb_puts(&b, "}");
    emit_line(&b);
}

static void cmd_readmem(unsigned long long id, const char *line) {
    unsigned long long addr = 0, len = 0;
    if (!j_i64(line, "addr", &addr) || !j_i64(line, "len", &len)) {
        out_err(id, "E-ARG", "needs addr and len");
        return;
    }
    if (len == 0 || len > 65536) { out_err(id, "E-ARG", "len must be 1..65536"); return; }
    if (!g_proc) { out_err(id, "E-NO-PROCESS", "no process"); return; }
    unsigned char *buf = (unsigned char *)malloc((size_t)len);
    if (!buf) { out_err(id, "E-MEM", "out of memory"); return; }
    if (!read_mem((ULONG_PTR)addr, buf, (SIZE_T)len)) {
        free(buf);
        out_err(id, "E-READ", "ReadProcessMemory failed (address not readable in the target)");
        return;
    }
    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_puts(&b, ",\"bytes\":\"");
    static const char *H = "0123456789abcdef";
    for (unsigned long long i = 0; i < len; i++) {
        sb_putc(&b, H[buf[i] >> 4]);
        sb_putc(&b, H[buf[i] & 15]);
    }
    sb_puts(&b, "\"}");
    emit_line(&b);
    free(buf);
}

                                                                            
                                                                               
static void cmd_info(unsigned long long id) {
    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_printf(&b, ",\"pid\":%lu,\"base\":%llu,\"baseHex\":\"0x%llx\",\"mainTid\":%lu,"
                  "\"stopped\":%s,\"stopTid\":%lu,\"mode\":\"%s\"}",
              (unsigned long)g_pid, (unsigned long long)g_imageBase,
              (unsigned long long)g_imageBase, (unsigned long)g_mainTid,
              g_state == ST_IDLE ? "true" : "false", (unsigned long)g_stopTid,
              g_attach ? "attach" : "launch");
    emit_line(&b);
}

static void cmd_threads(unsigned long long id) {
    SB b; sb_init(&b);
    out_ok_prefix(&b, id);
    sb_puts(&b, ",\"threads\":[");
    for (int i = 0; i < g_nthreads; i++) {
        if (i) sb_puts(&b, ",");
        sb_printf(&b, "{\"threadId\":%lu}", (unsigned long)g_threads[i].tid);
    }
    sb_puts(&b, "],\"current\":");
    sb_printf(&b, "%lu}", (unsigned long)(g_state == ST_IDLE ? g_stopTid : g_mainTid));
    emit_line(&b);
}

                                                                        
                                                                         
                                                                        
static int pump_stdin(void) {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(h, NULL, 0, NULL, &avail, NULL)) return -1;
        if (avail == 0) return 0;
        DWORD room = (DWORD)(sizeof(g_inbuf) - 1 - g_inlen);
        if (room == 0) return 0;
        if (avail > room) avail = room;
        DWORD got = 0;
        if (!ReadFile(h, g_inbuf + g_inlen, avail, &got, NULL)) return -1;
        if (got == 0) return 0;
        g_inlen += got;
        g_inbuf[g_inlen] = 0;
    }
}

static char *take_line(void) {
    if (g_inlen == 0) return NULL;
    char *nl = (char *)memchr(g_inbuf, '\n', g_inlen);
    if (!nl) return NULL;
    size_t n = (size_t)(nl - g_inbuf);
    char *line = (char *)malloc(n + 1);
    memcpy(line, g_inbuf, n);
    line[n] = 0;
    memmove(g_inbuf, nl + 1, g_inlen - n - 1);
    g_inlen -= n + 1;
    g_inbuf[g_inlen] = 0;
    if (n && line[n - 1] == '\r') line[n - 1] = 0;
    return line;
}

static void handle_cmd(char *line) {
    unsigned long long id = 0;
    j_i64(line, "id", &id);
    char *cmd = j_str(line, "cmd");
    if (!cmd) { out_err(id, "E-ARG", "missing cmd"); return; }

    if (!strcmp(cmd, "launch"))         { cmd_launch(id, line); }
    else if (!strcmp(cmd, "attach"))    { cmd_attach(id, line); }
    else if (!strcmp(cmd, "break"))     { cmd_break(id, line, cmd); }
    else if (!strcmp(cmd, "unbreak"))   { cmd_break(id, line, cmd); }
    else if (!strcmp(cmd, "resume"))    { cmd_resume(id, line); }
    else if (!strcmp(cmd, "pause"))     { cmd_pause(id); }
    else if (!strcmp(cmd, "terminate")) { cmd_terminate(id); }
    else if (!strcmp(cmd, "regs"))      { cmd_regs(id); }
    else if (!strcmp(cmd, "stack"))     { cmd_stack(id, line); }
    else if (!strcmp(cmd, "readmem"))   { cmd_readmem(id, line); }
    else if (!strcmp(cmd, "threads"))   { cmd_threads(id); }
    else if (!strcmp(cmd, "info"))      { cmd_info(id); }
    else if (!strcmp(cmd, "ping")) {
        SB b; sb_init(&b); out_ok_prefix(&b, id); sb_puts(&b, ",\"pong\":true}"); emit_line(&b);
    }
    else if (!strcmp(cmd, "shutdown")) {
        SB b; sb_init(&b); out_ok_prefix(&b, id); sb_puts(&b, "}"); emit_line(&b);
        free(cmd);
        exit(0);
    }
    else { out_err(id, "E-UNKNOWN", "unknown cmd"); }
    free(cmd);
}

int main(void) {
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    setvbuf(stdout, NULL, _IONBF, 0);

    for (;;) {
        pump_stdin();
        char *line;
        while ((line = take_line()) != NULL) {
            handle_cmd(line);
            free(line);
        }

        if (g_state != ST_RUNNING) {
            Sleep(10);
            continue;
        }

        DEBUG_EVENT de;
        if (!WaitForDebugEvent(&de, 20)) continue;
        int stopped = 0;
        handle_event(&de, &stopped);
        if (stopped && g_state == ST_EXITED) {
                                                               
            Sleep(50);
            exit(0);
        }
    }
    return 0;
}

