/* win32_stub.h — a MINIMAL Win32 API stub for LOCAL syntax/arity
 * checking of examples/world_window_win32.c (ADR-0112). NOT a
 * functional implementation: every function is a no-op body; the
 * stub's only job is to make the example compile OFF Windows so
 * typos, wrong arities, and type mismatches are caught before the
 * CI round-trip. CI's windows runner (MSVC /WX) is the leg's real
 * verifier — the consumer's discipline (ADR-0102): each platform
 * owes its own verification environment.
 *
 * Usage (scripts/compile_win32_stub.sh): a syntax-only pass
 * (-fsyntax-only) against this stub plus the kernel.
 */
#ifndef PLANEX_WIN32_STUB_H
#define PLANEX_WIN32_STUB_H

#include <stddef.h>

typedef unsigned int   UINT;
typedef unsigned long  DWORD;
typedef unsigned short WORD;
typedef long           LONG;
typedef char          *LPSTR;
typedef const char    *LPCSTR;
typedef void          *HANDLE;
typedef HANDLE         HWND, HDC, HINSTANCE, HMODULE, HCURSOR, HBRUSH, HICON;
typedef long long      LRESULT;
typedef size_t         UINT_PTR, DWORD_PTR, LONG_PTR;
typedef UINT_PTR       WPARAM;
typedef LONG_PTR       LPARAM;

typedef struct tagPOINT { LONG x, y; } POINT;
typedef struct tagMSG {
    HWND   hwnd;
    UINT   message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD  time;
    POINT  pt;
} MSG;

typedef struct tagWNDCLASSA {
    UINT      style;
    LRESULT (*lpfnWndProc)(HWND, UINT, WPARAM, LPARAM);
    int       cbClsExtra;
    int       cbWndExtra;
    HINSTANCE hInstance;
    HICON     hIcon;
    HCURSOR   hCursor;
    HBRUSH    hbrBackground;
    LPCSTR    lpszMenuName;
    LPCSTR    lpszClassName;
} WNDCLASSA;

typedef struct tagBITMAPINFOHEADER {
    DWORD biSize, biWidth, biHeight;
    WORD  biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG  biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;

typedef struct tagBITMAPINFO {
    BITMAPINFOHEADER bmiHeader;
} BITMAPINFO;

typedef int BOOL;

typedef struct tagPAINTSTRUCT {
    HDC  hdc;
    BOOL fErase;
} PAINTSTRUCT;

#define CALLBACK
#define WINAPI

#define WM_PAINT       0x000F
#define WM_LBUTTONDOWN 0x0201
#define WM_KEYDOWN     0x0100
#define WM_DESTROY     0x0002
#define WM_QUIT        0x0012
#define PM_REMOVE      0x0001
#define SW_SHOWNORMAL  1
#define WS_OVERLAPPEDWINDOW 0x00CF0000L
#define CW_USEDEFAULT  ((int)0x80000000)
#define BI_RGB         0
#define DIB_RGB_COLORS 0

#define LOWORD(l) ((WORD)(((DWORD_PTR)(l)) & 0xFFFF))
#define HIWORD(l) ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xFFFF))
#define MAKEINTRESOURCEA(i) ((LPCSTR)(DWORD_PTR)((WORD)(i)))
#define IDC_ARROW MAKEINTRESOURCEA(32512)

/* no-op declarations: compile-time checking only */
HMODULE GetModuleHandleA(LPCSTR name);
HWND CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR title, DWORD style,
                     int x, int y, int w, int h, HWND parent,
                     HANDLE menu, HINSTANCE inst, void *param);
BOOL RegisterClassA(const WNDCLASSA *wc);
BOOL ShowWindow(HWND hwnd, int cmd);
HDC GetDC(HWND hwnd);
int ReleaseDC(HWND hwnd, HDC hdc);
BOOL DestroyWindow(HWND hwnd);
HDC BeginPaint(HWND hwnd, PAINTSTRUCT *ps);
BOOL EndPaint(HWND hwnd, const PAINTSTRUCT *ps);
BOOL PeekMessageA(MSG *msg, HWND hwnd, UINT lo, UINT hi, UINT remove);
BOOL TranslateMessage(const MSG *msg);
LRESULT DispatchMessageA(const MSG *msg);
void PostQuitMessage(int code);
LRESULT DefWindowProcA(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
HCURSOR LoadCursorA(HINSTANCE inst, LPCSTR name);
int SetDIBitsToDevice(HDC hdc, int x, int y, DWORD cx, DWORD cy,
                      int x0, int y0, UINT start, UINT lines,
                      const void *bits, const BITMAPINFO *bmi,
                      UINT usage);

#endif /* PLANEX_WIN32_STUB_H */
