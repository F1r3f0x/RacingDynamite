"""Breakpoint-synchronized flight recorder and first-divergence trace diff tool."""
import argparse
from contextlib import contextmanager
import json
import math
import os
from pathlib import Path
import select
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_PREFIX = ROOT / 'build/play-wine'
DEFAULT_GAME_DIR = ROOT / 'build/play-original'
DEFAULT_CUE = ROOT.parent / 'instaladores/IGNITION.CUE'
DEFAULT_BPS = ['Game_ProcessFrame', 'Audio_CheckCDMediaPresent', 'Audio_InitCDTracks', 'Menu_Tick']

TRACER_C = r'''
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BPS 4
#define MAX_THREADS 64
#define MAX_SCALARS 32
#define MAX_RACERS 8

typedef struct ScalarSpec {
    char name[48];
    DWORD va;
    int kind; /* 0=i32, 1=u32, 2=f64, 3=ptr32 */
} ScalarSpec;

typedef struct ThreadEntry {
    DWORD tid;
    HANDLE handle;
} ThreadEntry;

static ThreadEntry g_threads[MAX_THREADS];
static int g_thread_count = 0;
static DWORD g_bp_vas[MAX_BPS];
static char g_bp_names[MAX_BPS][48];
static int g_bp_once[MAX_BPS];
static int g_bp_count = 0;
static int g_full_precision = 0;
static ScalarSpec g_scalars[MAX_SCALARS];
static int g_scalar_count = 0;
static DWORD g_surface_va = 0;
static DWORD g_racer_ptr_va = 0;
static DWORD g_phys_ptr_va = 0;
static DWORD g_cam_ptr_va = 0;
static DWORD g_ai_ptr_va = 0;
static DWORD g_num_racers_va = 0;
static DWORD g_pixels_site, g_pixels_va, g_width_va, g_height_va;
static FILE *g_pixels_file;
static DWORD g_vertices_site, g_vertices_va, g_camera_va;
static FILE *g_vertices_file;
static DWORD g_ai_site, g_ai_active_va;
static DWORD g_finish_site, g_finish_camera_va;

static void add_thread(DWORD tid, HANDLE handle) {
    if (g_thread_count < MAX_THREADS) {
        g_threads[g_thread_count].tid = tid;
        g_threads[g_thread_count].handle = handle;
        g_thread_count++;
    }
}

static HANDLE find_thread(DWORD tid) {
    int i;
    for (i = 0; i < g_thread_count; ++i) {
        if (g_threads[i].tid == tid) return g_threads[i].handle;
    }
    return NULL;
}

static void remove_thread(DWORD tid) {
    int i;
    for (i = 0; i < g_thread_count; ++i) {
        if (g_threads[i].tid == tid) {
            g_threads[i] = g_threads[g_thread_count - 1];
            g_thread_count--;
            return;
        }
    }
}

static void apply_hwbp(HANDLE th) {
    CONTEXT ctx;
    int i;
    DWORD dr7 = 0;
    memset(&ctx, 0, sizeof(ctx));
    ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    if (!GetThreadContext(th, &ctx)) return;
    ctx.Dr0 = 0; ctx.Dr1 = 0; ctx.Dr2 = 0; ctx.Dr3 = 0;
    for (i = 0; i < g_bp_count; ++i) {
        if (i == 0) ctx.Dr0 = g_bp_vas[i];
        else if (i == 1) ctx.Dr1 = g_bp_vas[i];
        else if (i == 2) ctx.Dr2 = g_bp_vas[i];
        else if (i == 3) ctx.Dr3 = g_bp_vas[i];
        dr7 |= (1u << (i * 2));
    }
    ctx.Dr6 = 0;
    ctx.Dr7 = dr7;
    SetThreadContext(th, &ctx);
}

static void apply_all_threads(void) {
    int i;
    for (i = 0; i < g_thread_count; ++i) apply_hwbp(g_threads[i].handle);
}

static int read_mem(HANDLE proc, DWORD va, void *out, DWORD sz) {
    DWORD got = 0;
    return ReadProcessMemory(proc, (LPCVOID)va, out, sz, &got) && got == sz;
}

static void dump_pixels(FILE *fp, HANDLE proc)
{
    static unsigned char bytes[800 * 600];
    DWORD width, height, size;
    long offset;
    if (!read_mem(proc, g_width_va, &width, 4) || !read_mem(proc, g_height_va, &height, 4) ||
        !width || width > 800 || !height || height > 600) return;
    size = width * height;
    if (!read_mem(proc, g_pixels_va, bytes, size)) return;
    offset = ftell(g_pixels_file);
    if (offset < 0 || fwrite(bytes, 1, size, g_pixels_file) != size) return;
    fprintf(fp, ",\"pixels\":{\"offset\":%ld,\"width\":%lu,\"height\":%lu}", offset, width, height);
}

static void dump_vertices(FILE *fp, HANDLE proc)
{
    static DWORD points[20000 * 3];
    DWORD camera, storage, count, size;
    long offset;
    if (!read_mem(proc, g_camera_va, &camera, 4) || !camera ||
        !read_mem(proc, g_vertices_va, &storage, 4) || !storage ||
        !read_mem(proc, camera + 0x5c, &count, 4) || count > 20000) return;
    size = count * 12;
    if (size && !read_mem(proc, storage, points, size)) return;
    offset = ftell(g_vertices_file);
    if (offset < 0 || fwrite(points, 1, size, g_vertices_file) != size) return;
    fprintf(fp, ",\"vertices\":{\"offset\":%ld,\"count\":%lu}", offset, count);
}

static void write_f64_json(FILE *fp, double v) {
    if (v != v || v > 1e300 || v < -1e300) {
        fputs("null", fp);
    } else {
        fprintf(fp, g_full_precision ? "%.17g" : "%.9g", v);
    }
}

static void dump_view_pose(FILE *fp, HANDLE proc) {
    DWORD camera;
    double pose[6];
    int i;
    if (!read_mem(proc, g_finish_camera_va, &camera, 4) || !camera ||
        !read_mem(proc, camera, pose, sizeof(pose))) return;
    fputs(",\"camera\":{\"pos\":[", fp);
    for (i = 0; i < 6; ++i) {
        if (i == 3) fputs("],\"angles\":[", fp);
        else if (i) fputc(',', fp);
        write_f64_json(fp, pose[i]);
    }
    fputs("]}", fp);
}

static void dump_racer_finish(FILE *fp, HANDLE proc, DWORD base) {
    double elimination;
    int place;
    if (read_mem(proc, base + 0x60c, &elimination, 8))
        fputs(elimination != 0.0 ? ",\"eliminated\":true" : ",\"eliminated\":false", fp);
    if (read_mem(proc, base + 0x3a0, &place, 4)) fprintf(fp, ",\"finish_position\":%d", place);
}

static double chase_value(const unsigned char *record, int offset) {
    double value;
    memcpy(&value, record + offset, sizeof(value));
    return value;
}

static void dump_chase(FILE *fp, HANDLE proc, int i) {
    unsigned char chase[0xc8];
    DWORD base;
    if (!g_cam_ptr_va || !read_mem(proc, g_cam_ptr_va, &base, 4) || !base ||
        !read_mem(proc, base + (DWORD)i * sizeof(chase), chase, sizeof(chase))) return;
    fprintf(fp, ",\"chase\":{\"height\":%.17g,\"height_offset\":%.17g,\"pitch_base\":%.17g,"
                "\"smoothing\":%.17g,\"roll_offset\":%.17g,\"yaw\":%.17g,\"x\":%.17g,\"z\":%.17g}",
            chase_value(chase, 0x00), chase_value(chase, 0x38), chase_value(chase, 0x30),
            chase_value(chase, 0x40), chase_value(chase, 0x48), chase_value(chase, 0x68),
            chase_value(chase, 0x78), chase_value(chase, 0x88));
}

static void dump_ai_control(FILE *fp, HANDLE proc, DWORD stack) {
    DWORD base, racer;
    int controls[4], recovery;
    double progress, steering;
    if (!read_mem(proc, g_ai_active_va, &racer, 4) || racer >= MAX_RACERS ||
        !read_mem(proc, g_ai_ptr_va, &base, 4) || !base ||
        !read_mem(proc, stack, controls, sizeof(controls))) return;
    base += racer * 0x7c;
    if (!read_mem(proc, base + 0x58, &progress, 8) ||
        !read_mem(proc, base + 0x60, &recovery, 4) ||
        !read_mem(proc, base + 0x74, &steering, 8)) return;
    fprintf(fp, ",\"ai_control\":{\"racer\":%lu,\"progress\":", racer);
    write_f64_json(fp, progress);
    fprintf(fp, ",\"recovery\":%d,\"steering\":", recovery);
    write_f64_json(fp, steering);
    fprintf(fp, ",\"controls\":[%d,%d,%d,%d]}", controls[0], controls[1], controls[2], controls[3]);
}

static void dump_tick(FILE *fp, HANDLE proc, DWORD tick, DWORD bp_idx, DWORD elapsed_ms, DWORD fpcw, DWORD stack) {
    int i;
    DWORD ptr, nr = 0;
    const int finish = g_finish_site && g_bp_vas[bp_idx] == g_finish_site;
    fprintf(fp, "{\"tick\":%lu,\"elapsed_ms\":%lu,\"site\":\"%s\",\"bp_va\":\"0x%08lx\",\"scalars\":{",
            (unsigned long)tick, (unsigned long)elapsed_ms, g_bp_names[bp_idx], (unsigned long)g_bp_vas[bp_idx]);
    for (i = 0; i < g_scalar_count; ++i) {
        if (i > 0) fputc(',', fp);
        fprintf(fp, "\"%s\":", g_scalars[i].name);
        if (g_scalars[i].kind == 0) {
            int v = 0;
            if (read_mem(proc, g_scalars[i].va, &v, 4)) fprintf(fp, "%d", v);
            else fputs("null", fp);
        } else if (g_scalars[i].kind == 1) {
            DWORD v = 0;
            if (read_mem(proc, g_scalars[i].va, &v, 4)) fprintf(fp, "%lu", (unsigned long)v);
            else fputs("null", fp);
        } else if (g_scalars[i].kind == 2) {
            double v = 0.0;
            if (read_mem(proc, g_scalars[i].va, &v, 8)) write_f64_json(fp, v);
            else fputs("null", fp);
        } else {
            DWORD v = 0;
            if (read_mem(proc, g_scalars[i].va, &v, 4)) fprintf(fp, "\"0x%08lx\"", (unsigned long)v);
            else fputs("null", fp);
        }
    }
    fputc('}', fp);
    if (g_full_precision) fprintf(fp, ",\"fpcw\":%lu", (unsigned long)fpcw);

    if (g_surface_va) {
        int sbuf[12];
        if (read_mem(proc, g_surface_va, sbuf, 48)) {
            fprintf(fp, ",\"surface\":{\"active\":%d,\"locked\":%d,\"pitch\":%d,\"width\":%d,\"height\":%d,\"bpp\":%d,\"kind\":%d}",
                    sbuf[0], sbuf[2], sbuf[6], sbuf[7], sbuf[8], sbuf[9], sbuf[10]);
        }
    }

    if (g_num_racers_va && read_mem(proc, g_num_racers_va, &nr, 4) && nr > 0 && nr <= MAX_RACERS) {
        if (g_racer_ptr_va && read_mem(proc, g_racer_ptr_va, &ptr, 4) && ptr) {
            fprintf(fp, ",\"racers\":[");
            for (i = 0; i < (int)nr; ++i) {
                DWORD base = ptr + (DWORD)i * 0x484C;
                double pos[3], vel[3], yaw = 0, rpm = 0;
                int gear = 0, laps = 0, rank = 0;
                if (i > 0) fputc(',', fp);
                fprintf(fp, "{\"i\":%d", i);
                if (read_mem(proc, base, pos, 24) && read_mem(proc, base + 0x18, vel, 24)) {
                    fputs(",\"pos\":[", fp);
                    write_f64_json(fp, pos[0]); fputc(',', fp);
                    write_f64_json(fp, pos[1]); fputc(',', fp);
                    write_f64_json(fp, pos[2]); fputs("],\"vel\":[", fp);
                    write_f64_json(fp, vel[0]); fputc(',', fp);
                    write_f64_json(fp, vel[1]); fputc(',', fp);
                    write_f64_json(fp, vel[2]); fputc(']', fp);
                }
                if (read_mem(proc, base + 0xF8, &yaw, 8)) {
                    fputs(",\"yaw\":", fp); write_f64_json(fp, yaw);
                }
                if (read_mem(proc, base + 0x27C, &gear, 4)) fprintf(fp, ",\"gear\":%d", gear);
                if (read_mem(proc, base + 0x290, &rpm, 8)) {
                    fputs(",\"rpm\":", fp); write_f64_json(fp, rpm);
                }
                if (g_full_precision && read_mem(proc, base + 0x288, &rpm, 8)) {
                    fputs(",\"powertrain_rpm\":", fp); write_f64_json(fp, rpm);
                }
                if (read_mem(proc, base + 0x374, &laps, 4)) fprintf(fp, ",\"laps\":%d", laps);
                if (read_mem(proc, base + 0x39C, &rank, 4)) fprintf(fp, ",\"rank\":%d", rank);
                if (g_full_precision) dump_chase(fp, proc, i);
                if (finish) dump_racer_finish(fp, proc, base);
                fputc('}', fp);
            }
            fputc(']', fp);
        }
    }
    if (finish) dump_view_pose(fp, proc);
    if (g_pixels_file && g_bp_vas[bp_idx] == g_pixels_site) dump_pixels(fp, proc);
    if (g_vertices_file && g_bp_vas[bp_idx] == g_vertices_site) dump_vertices(fp, proc);
    if (g_ai_site && g_bp_vas[bp_idx] == g_ai_site) dump_ai_control(fp, proc, stack);
    fputs("}\n", fp);
    fflush(fp);
}

static int parse_config(const char *path) {
    FILE *fp = fopen(path, "r");
    char line[256];
    if (!fp) return 0;
    while (fgets(line, sizeof(line), fp)) {
        char tag[32], name[48], kind_s[16];
        DWORD va = 0;
        if (sscanf(line, "%31s", tag) != 1) continue;
        if ((strcmp(tag, "BP") == 0 || strcmp(tag, "BP_ONCE") == 0) && g_bp_count < MAX_BPS) {
            if (sscanf(line + strlen(tag), "%47s %lx", name, &va) == 2) {
                strncpy(g_bp_names[g_bp_count], name, 47);
                g_bp_vas[g_bp_count] = va;
                g_bp_once[g_bp_count] = strcmp(tag, "BP_ONCE") == 0;
                g_bp_count++;
            }
        } else if (strcmp(tag, "FULL_PRECISION") == 0) {
            g_full_precision = 1;
        } else if (strcmp(tag, "PIXELS") == 0) {
            if (sscanf(line + 6, "%lx %lx %lx %lx",
                       &g_pixels_site, &g_pixels_va, &g_width_va, &g_height_va) != 4) {
                fclose(fp);
                return 0;
            }
        } else if (strcmp(tag, "VERTICES") == 0) {
            if (sscanf(line + 8, "%lx %lx %lx", &g_vertices_site, &g_vertices_va, &g_camera_va) != 3) {
                fclose(fp);
                return 0;
            }
        } else if (strcmp(tag, "AI_CONTROL") == 0) {
            sscanf(line + 10, "%lx %lx", &g_ai_site, &g_ai_active_va);
        } else if (strcmp(tag, "RACE_FINISH") == 0) {
            if (sscanf(line + 11, "%lx %lx", &g_finish_site, &g_finish_camera_va) != 2) {
                fclose(fp);
                return 0;
            }
        } else if (strcmp(tag, "SCALAR") == 0 && g_scalar_count < MAX_SCALARS) {
            if (sscanf(line + 7, "%47s %15s %lx", name, kind_s, &va) == 3) {
                strncpy(g_scalars[g_scalar_count].name, name, 47);
                g_scalars[g_scalar_count].va = va;
                if (strcmp(kind_s, "u32") == 0) g_scalars[g_scalar_count].kind = 1;
                else if (strcmp(kind_s, "f64") == 0) g_scalars[g_scalar_count].kind = 2;
                else if (strcmp(kind_s, "ptr32") == 0) g_scalars[g_scalar_count].kind = 3;
                else g_scalars[g_scalar_count].kind = 0;
                if (strcmp(name, "g_pGameRacerStates") == 0) g_racer_ptr_va = va;
                if (strcmp(name, "g_pVehicleCameraStates") == 0) g_phys_ptr_va = va;
                if (strcmp(name, "g_pVehicleConfigs") == 0) g_cam_ptr_va = va;
                if (strcmp(name, "g_pRacerStats") == 0) g_ai_ptr_va = va;
                if (strcmp(name, "g_NumRacers") == 0) g_num_racers_va = va;
                g_scalar_count++;
            }
        } else if (strcmp(tag, "SURFACE") == 0) {
            sscanf(line + 8, "%lx", &va);
            g_surface_va = va;
        }
    }
    fclose(fp);
    return g_bp_count > 0;
}

int main(int argc, char **argv) {
    DWORD limit_ms, max_ticks, start_ms, ticks = 0;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    DEBUG_EVENT ev;
    FILE *out;
    int saw_initial_bp = 0;
    char cmdline[] = "IGN_WIN.EXE";

    if (argc != 5) return 10;
    if (!parse_config(argv[1])) return 11;
    out = fopen(argv[2], "w");
    if (!out) return 12;
    if (g_pixels_site) {
        g_pixels_file = fopen("viewport.pixels", "wb");
        if (!g_pixels_file) {
            fclose(out);
            return 14;
        }
    }
    if (g_vertices_site) {
        g_vertices_file = fopen("scene.vertices", "wb");
        if (!g_vertices_file) {
            if (g_pixels_file) fclose(g_pixels_file);
            fclose(out);
            return 14;
        }
    }
    limit_ms = strtoul(argv[3], NULL, 10) * 1000;
    max_ticks = strtoul(argv[4], NULL, 10);

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (!CreateProcessA(".\\IGN_WIN.EXE", cmdline, NULL, NULL, FALSE,
                        DEBUG_ONLY_THIS_PROCESS, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "CreateProcess failed: %lu\n", (unsigned long)GetLastError());
        fclose(out);
        if (g_pixels_file) fclose(g_pixels_file);
        if (g_vertices_file) fclose(g_vertices_file);
        return 13;
    }

    add_thread(pi.dwThreadId, pi.hThread);
    start_ms = GetTickCount();

    for (;;) {
        DWORD elapsed = GetTickCount() - start_ms;
        if (elapsed >= limit_ms || (max_ticks > 0 && ticks >= max_ticks)) {
            TerminateProcess(pi.hProcess, 0);
            break;
        }
        if (!WaitForDebugEvent(&ev, 100)) {
            continue;
        }
        if (ev.dwDebugEventCode == CREATE_THREAD_DEBUG_EVENT) {
            add_thread(ev.dwThreadId, ev.u.CreateThread.hThread);
            if (saw_initial_bp) apply_hwbp(ev.u.CreateThread.hThread);
            ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE);
        } else if (ev.dwDebugEventCode == EXIT_THREAD_DEBUG_EVENT) {
            remove_thread(ev.dwThreadId);
            ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE);
        } else if (ev.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) {
            fprintf(stderr, "EXIT_PROCESS code=%lu elapsed_ms=%lu\n",
                    (unsigned long)ev.u.ExitProcess.dwExitCode, (unsigned long)(GetTickCount() - start_ms));
            ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE);
            break;
        } else if (ev.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
            DWORD code = ev.u.Exception.ExceptionRecord.ExceptionCode;
            if (code == EXCEPTION_BREAKPOINT && !saw_initial_bp) {
                saw_initial_bp = 1;
                apply_all_threads();
                ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE);
            } else if (code == EXCEPTION_SINGLE_STEP) {
                HANDLE th = find_thread(ev.dwThreadId);
                CONTEXT ctx;
                int matched = -1, i;
                memset(&ctx, 0, sizeof(ctx));
                ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_DEBUG_REGISTERS;
                if (g_full_precision) ctx.ContextFlags |= CONTEXT_FLOATING_POINT;
                if (th && GetThreadContext(th, &ctx)) {
                    for (i = 0; i < g_bp_count; ++i) {
                        if ((ctx.Dr6 & (1u << i)) || ctx.Eip == g_bp_vas[i]) {
                            matched = i;
                            break;
                        }
                    }
                    if (matched >= 0) {
                        dump_tick(out, pi.hProcess, ticks, (DWORD)matched, GetTickCount() - start_ms,
                                  ctx.FloatSave.ControlWord, ctx.Esp);
                        ticks++;
                        if (g_bp_once[matched]) ctx.Dr7 &= ~(1u << (matched * 2));
                        ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_DEBUG_REGISTERS;
                        ctx.Dr6 = 0;
                        ctx.EFlags |= 0x10000; /* RF: resume past HW breakpoint without re-firing */
                        if (!SetThreadContext(th, &ctx)) {
                            fprintf(stderr, "SetThreadContext failed: %lu\n", (unsigned long)GetLastError());
                        }
                        ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE);
                        continue;
                    }
                    fprintf(stderr, "UNMATCHED SINGLE_STEP eip=0x%08lx dr6=0x%08lx dr7=0x%08lx\n",
                            (unsigned long)ctx.Eip, (unsigned long)ctx.Dr6, (unsigned long)ctx.Dr7);
                }
                ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_EXCEPTION_NOT_HANDLED);
            } else {
                if (ev.u.Exception.dwFirstChance == 0) {
                    fprintf(stderr, "UNHANDLED EXCEPTION code=0x%08lx addr=0x%08lx\n",
                            (unsigned long)code, (unsigned long)ev.u.Exception.ExceptionRecord.ExceptionAddress);
                }
                ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_EXCEPTION_NOT_HANDLED);
            }
        } else {
            ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE);
        }
    }
    fclose(out);
    if (g_pixels_file) fclose(g_pixels_file);
    if (g_vertices_file) fclose(g_vertices_file);
    CloseHandle(pi.hProcess);
    fprintf(stderr, "Recorded %lu tick(s)\n", (unsigned long)ticks);
    return 0;
}
'''


@contextmanager
def _nested_xwayland():
    with tempfile.TemporaryFile() as log:
        reader, writer = os.pipe()
        with os.fdopen(reader, 'rb'):
            try:
                proc = subprocess.Popen(
                    ['Xwayland', '-displayfd', str(writer), '-geometry', '1024x768',
                     '-nolisten', 'tcp', '-noreset', '-force-xrandr-emulation'],
                    pass_fds=(writer,), stdout=log, stderr=subprocess.STDOUT,
                )
            finally:
                os.close(writer)
            try:
                if not select.select([reader], [], [], 10)[0]:
                    raise RuntimeError('Nested Xwayland failed to start')
                number = os.read(reader, 16).strip()
                if not number.isdigit():
                    raise RuntimeError('Missing Xwayland display number')
                yield ':' + number.decode()
            finally:
                if proc.poll() is None:
                    proc.terminate()
                    try:
                        proc.wait(timeout=10)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                        proc.wait()


def _compare_values(expected, actual, path, float_eps):
    if type(expected) is bool or type(actual) is bool:
        if expected != actual:
            return (path, expected, actual)
        return None
    if isinstance(expected, (int, float)) and isinstance(actual, (int, float)):
        if isinstance(expected, float) or isinstance(actual, float):
            if math.isnan(expected) and math.isnan(actual):
                return None
            if abs(float(expected) - float(actual)) > float_eps:
                return (path, expected, actual)
            return None
        if expected != actual:
            return (path, expected, actual)
        return None
    if isinstance(expected, dict) and isinstance(actual, dict):
        keys = sorted(set(expected.keys()) | set(actual.keys()))
        for k in keys:
            if k in ('elapsed_ms',):
                continue
            if k not in expected:
                return (f'{path}.{k}', '<missing>', actual[k])
            if k not in actual:
                return (f'{path}.{k}', expected[k], '<missing>')
            diff = _compare_values(expected[k], actual[k], f'{path}.{k}', float_eps)
            if diff is not None:
                return diff
        return None
    if isinstance(expected, list) and isinstance(actual, list):
        if len(expected) != len(actual):
            return (f'{path}.length', len(expected), len(actual))
        for i, (e, a) in enumerate(zip(expected, actual)):
            diff = _compare_values(e, a, f'{path}[{i}]', float_eps)
            if diff is not None:
                return diff
        return None
    if expected != actual:
        return (path, expected, actual)
    return None


def diff_traces(expected_path, actual_path, *, float_eps=0.0):
    exp_lines = [json.loads(ln) for ln in Path(expected_path).read_text(encoding='utf-8').splitlines() if ln.strip()]
    act_lines = [json.loads(ln) for ln in Path(actual_path).read_text(encoding='utf-8').splitlines() if ln.strip()]
    count = min(len(exp_lines), len(act_lines))
    for i in range(count):
        diff = _compare_values(exp_lines[i], act_lines[i], '$', float_eps)
        if diff is not None:
            field_path, ev, av = diff
            return {
                'match': False,
                'matched_ticks': i,
                'expected_ticks': len(exp_lines),
                'actual_ticks': len(act_lines),
                'first_divergence': {
                    'tick': i,
                    'expected_site': exp_lines[i].get('site'),
                    'actual_site': act_lines[i].get('site'),
                    'field': field_path,
                    'expected': ev,
                    'actual': av,
                },
            }
    if len(exp_lines) != len(act_lines):
        return {
            'match': False,
            'matched_ticks': count,
            'expected_ticks': len(exp_lines),
            'actual_ticks': len(act_lines),
            'first_divergence': {
                'tick': count,
                'field': '<trace_length>',
                'expected': len(exp_lines),
                'actual': len(act_lines),
            },
        }
    return {'match': True, 'matched_ticks': count, 'expected_ticks': len(exp_lines), 'actual_ticks': len(act_lines)}


def record_trace(args):
    sys.path.insert(0, str(ROOT / 'tools'))
    from port_cd import compile_win32_helper, setup_wine_cd
    from port_state_schema import load_schema, parse_address_expr

    schema = load_schema(target=args.target)
    if args.cd_cue and not args.no_cd and args.cd_cue.is_file():
        setup_wine_cd(args.cd_cue, args.prefix, fallback_dir=args.game_dir)

    bps = args.bp or DEFAULT_BPS
    if len(bps) > 4:
        raise ValueError('x86 hardware debug registers support at most 4 breakpoints')
    cfg_lines = []
    for expr in bps:
        va = parse_address_expr(expr, schema)
        safe_name = expr.replace(' ', '_')[:47]
        cfg_lines.append(f'BP {safe_name} {va:x}')
    for name, va, dtype in schema.scalar_specs():
        if dtype in ('i32', 'u32', 'f64', 'ptr32'):
            cfg_lines.append(f'SCALAR {name} {dtype} {va:x}')
    surf_va = schema.symbol_va('g_nativePrimarySurface')
    if surf_va is not None:
        cfg_lines.append(f'SURFACE {surf_va:x}')

    out_path = args.out.resolve()
    out_path.parent.mkdir(parents=True, exist_ok=True)
    exe = compile_win32_helper('tracer', TRACER_C, ['KERNEL32.LIB', 'USER32.LIB'])

    game_dir = args.game_dir.resolve()
    if not (game_dir / 'IGN_WIN.EXE').is_file():
        raise FileNotFoundError(f'IGN_WIN.EXE not found in {game_dir}; stage it first with tools/port_play.py --stage-only')

    with tempfile.TemporaryDirectory(prefix='rd-trace-') as td:
        cfg_path = Path(td) / 'tracer.cfg'
        cfg_path.write_text('\n'.join(cfg_lines) + '\n', encoding='utf-8')
        env = dict(os.environ, WINEPREFIX=str(args.prefix.resolve()), WINEDEBUG='-all', LIBGL_ALWAYS_SOFTWARE='1')
        env.pop('WAYLAND_DISPLAY', None)

        def _run(display_name):
            env['DISPLAY'] = display_name
            cmd = ['wine', str(exe), str(cfg_path), str(out_path), str(args.seconds), str(args.max_ticks)]
            return subprocess.run(cmd, cwd=game_dir, env=env, text=True, capture_output=True, check=False)

        if args.xwayland:
            with _nested_xwayland() as disp:
                res = _run(disp)
        else:
            res = _run(env.get('DISPLAY', ':0'))
        if res.stderr.strip():
            print(res.stderr.strip(), file=sys.stderr)
        if res.returncode != 0:
            raise RuntimeError(f'tracer.exe exited {res.returncode}')

    count = sum(1 for ln in out_path.read_text(encoding='utf-8').splitlines() if ln.strip())
    return {'out': str(out_path), 'ticks': count, 'breakpoints': bps}


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    sub = cli.add_subparsers(dest='cmd', required=True)

    p_rec = sub.add_parser('record', help='Record hardware-breakpoint NDJSON trace from IGN_WIN.EXE')
    p_rec.add_argument('--out', type=Path, required=True)
    p_rec.add_argument('--target', choices=('original', 'build'), default='original')
    p_rec.add_argument('--prefix', type=Path, default=DEFAULT_PREFIX)
    p_rec.add_argument('--game-dir', type=Path, default=DEFAULT_GAME_DIR)
    p_rec.add_argument('--cd-cue', type=Path, default=DEFAULT_CUE if DEFAULT_CUE.is_file() else None)
    p_rec.add_argument('--no-cd', action='store_true')
    p_rec.add_argument('--bp', action='append', default=[], help='Symbol or VA breakpoint (up to 4)')
    p_rec.add_argument('--seconds', type=int, default=15)
    p_rec.add_argument('--max-ticks', type=int, default=100)
    p_rec.add_argument('--xwayland', action='store_true', default=bool(os.environ.get('WAYLAND_DISPLAY')))

    p_diff = sub.add_parser('diff', help='Find first diverging tick and field between two NDJSON traces')
    p_diff.add_argument('expected', type=Path)
    p_diff.add_argument('actual', type=Path)
    p_diff.add_argument('--float-eps', type=float, default=0.0)

    args = cli.parse_args()
    if args.cmd == 'record':
        print(json.dumps(record_trace(args), indent=2))
        return 0
    if args.cmd == 'diff':
        report = diff_traces(args.expected, args.actual, float_eps=args.float_eps)
        print(json.dumps(report, indent=2))
        return 0 if report['match'] else 1
    return 1


if __name__ == '__main__':
    sys.exit(main())
