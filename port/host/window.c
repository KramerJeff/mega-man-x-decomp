#include "window.h"

#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#define PICTURE_WIDTH 512
#define PICTURE_HEIGHT 480
#define SHOWN_TOP 16
#define SHOWN_HEIGHT 448
#define WINDOW_WIDTH 1024
#define WINDOW_HEIGHT 896
#define SOUND_RATE 48000u
#define SAMPLES_PER_FRAME 800u
#define SOUND_BUFFERS 4u

typedef struct {
    HWAVEOUT device;
    HANDLE done;
    WAVEHDR headers[SOUND_BUFFERS];
    int16_t samples[SOUND_BUFFERS][SAMPLES_PER_FRAME * 2u];
    unsigned next;
} Sound;

typedef struct {
    uint8_t pixels[PICTURE_WIDTH * PICTURE_HEIGHT * 4];
    bool open;
    bool focused;
} Screen;

static const struct {
    int key;
    uint16_t button;
} keys[] = {
    { 'X', 0x0001u }, { 'Z', 0x0002u }, { VK_RSHIFT, 0x0004u }, { VK_RETURN, 0x0008u },
    { VK_UP, 0x0010u }, { VK_DOWN, 0x0020u }, { VK_LEFT, 0x0040u }, { VK_RIGHT, 0x0080u },
    { 'C', 0x0100u }, { 'S', 0x0200u }, { 'A', 0x0400u }, { 'D', 0x0800u },
};

static Screen screen;

static void draw_picture(HDC to, const RECT *area) {
    BITMAPINFO info = { { sizeof(BITMAPINFOHEADER), PICTURE_WIDTH, -PICTURE_HEIGHT, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0 } } };
    int wide = area->right;
    int high = area->bottom;
    int width = wide * SHOWN_HEIGHT > high * PICTURE_WIDTH ? high * PICTURE_WIDTH / SHOWN_HEIGHT : wide;
    int height = width * SHOWN_HEIGHT / PICTURE_WIDTH;
    int left = (wide - width) / 2;
    int top = (high - height) / 2;
    PatBlt(to, 0, 0, left, high, BLACKNESS);
    PatBlt(to, left + width, 0, wide - left - width, high, BLACKNESS);
    PatBlt(to, 0, 0, wide, top, BLACKNESS);
    PatBlt(to, 0, top + height, wide, high - top - height, BLACKNESS);
    StretchDIBits(to, left, top, width, height, 0, SHOWN_TOP, PICTURE_WIDTH, SHOWN_HEIGHT, screen.pixels, &info, DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK window_message(HWND window, UINT message, WPARAM first, LPARAM second) {
    switch (message) {
    case WM_CLOSE:
        screen.open = false;
        return 0;
    case WM_ACTIVATE:
        screen.focused = LOWORD(first) != WA_INACTIVE;
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        RECT area;
        HDC to = BeginPaint(window, &paint);
        GetClientRect(window, &area);
        draw_picture(to, &area);
        EndPaint(window, &paint);
        return 0;
    }
    default:
        return DefWindowProcA(window, message, first, second);
    }
}

static HWND open_window(void) {
    WNDCLASSA kind = { 0 };
    kind.lpfnWndProc = window_message;
    kind.hInstance = GetModuleHandleA(NULL);
    kind.hCursor = LoadCursorA(NULL, IDC_ARROW);
    kind.lpszClassName = "mmx";
    RegisterClassA(&kind);
    RECT area = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    return CreateWindowA("mmx", "Mega Man X", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                         area.right - area.left, area.bottom - area.top, NULL, NULL, kind.hInstance, NULL);
}

static bool open_sound(Sound *sound) {
    WAVEFORMATEX format = { WAVE_FORMAT_PCM, 2u, SOUND_RATE, SOUND_RATE * 4u, 4u, 16u, 0u };
    memset(sound, 0, sizeof(*sound));
    sound->done = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&sound->device, WAVE_MAPPER, &format, (DWORD_PTR)sound->done, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        CloseHandle(sound->done);
        return false;
    }
    for (unsigned i = 0u; i < SOUND_BUFFERS; i++) {
        sound->headers[i].lpData = (LPSTR)sound->samples[i];
        sound->headers[i].dwBufferLength = sizeof(sound->samples[i]);
        waveOutPrepareHeader(sound->device, &sound->headers[i], sizeof(WAVEHDR));
        waveOutWrite(sound->device, &sound->headers[i], sizeof(WAVEHDR));
    }
    return true;
}

static void play_sound(Sound *sound, Snes *chips) {
    WAVEHDR *header = &sound->headers[sound->next];
    while ((header->dwFlags & WHDR_DONE) == 0u) {
        WaitForSingleObject(sound->done, 100u);
    }
    snes_setSamples(chips, sound->samples[sound->next], SAMPLES_PER_FRAME);
    waveOutWrite(sound->device, header, sizeof(WAVEHDR));
    sound->next = (sound->next + 1u) % SOUND_BUFFERS;
}

static void close_sound(Sound *sound) {
    waveOutReset(sound->device);
    for (unsigned i = 0u; i < SOUND_BUFFERS; i++) {
        waveOutUnprepareHeader(sound->device, &sound->headers[i], sizeof(WAVEHDR));
    }
    waveOutClose(sound->device);
    CloseHandle(sound->done);
}

static uint16_t held_buttons(void) {
    uint16_t buttons = 0u;
    for (size_t i = 0u; screen.focused && i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (GetAsyncKeyState(keys[i].key) & 0x8000) {
            buttons |= keys[i].button;
        }
    }
    buttons &= (buttons & 0x0030u) == 0x0030u ? (uint16_t)~0x0030u : 0xFFFFu;
    buttons &= (buttons & 0x00C0u) == 0x00C0u ? (uint16_t)~0x00C0u : 0xFFFFu;
    return buttons;
}

static void wait_for_frame(LARGE_INTEGER *next) {
    LARGE_INTEGER now;
    LARGE_INTEGER second;
    QueryPerformanceFrequency(&second);
    QueryPerformanceCounter(&now);
    next->QuadPart += second.QuadPart / 60;
    if (next->QuadPart < now.QuadPart) {
        next->QuadPart = now.QuadPart;
    }
    Sleep((DWORD)((next->QuadPart - now.QuadPart) * 1000 / second.QuadPart));
}

int play_window(GameHost *game, Recorder *recorder, bool mute) {
    static const FrameTiming timing = { FRAME_PLAYED, 0u };
    static Sound sound;
    LARGE_INTEGER next;
    screen.open = true;
    HWND window = open_window();
    bool heard = !mute && open_sound(&sound);
    bool ok = window != NULL;
    QueryPerformanceCounter(&next);
    while (ok && screen.open) {
        MSG message;
        while (PeekMessageA(&message, NULL, 0u, 0u, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        uint16_t buttons = held_buttons();
        recorder_add(recorder, buttons, timing);
        game->chips->input1->currentState = buttons;
        ok = game_host_frame(game, timing);
        snes_setPixels(game->chips, screen.pixels);
        InvalidateRect(window, NULL, FALSE);
        UpdateWindow(window);
        if (heard) {
            play_sound(&sound, game->chips);
        } else {
            wait_for_frame(&next);
        }
    }
    if (heard) {
        close_sound(&sound);
    }
    DestroyWindow(window);
    return ok ? 0 : 1;
}
