#include <iostream>
#include <fstream>

#ifdef _WIN32
#include <Windows.h>
#endif

int main()
{   
    SetProcessDPIAware();
    
    constexpr int KEY_PRESS_S = 0x53;
    const std::string filename = "C:\\Users\\Elitebook\\OneDrive\\Desktop\\Code\\Cunt++\\Taiko-score-tracker\\Shared\\screenshot.bmp";

    #ifndef _WIN32
        std::cerr << "Can only open on windows :(\n";
        return 1;
    #endif

    //Setup Screenshots
    // 1. Get the device context (DC) of the entire screen
    HDC hdcScreen = GetDC(NULL);
    HDC hdcMemDC = CreateCompatibleDC(hdcScreen);


    // Get screen dimensions 
    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);

    // 2. Create a compatible bitmap and select it into the memory DC
    HBITMAP hbmScreen = CreateCompatibleBitmap(hdcScreen, width, height);
    HGDIOBJ oldObj = SelectObject(hdcMemDC, hbmScreen);

   
    //Hotkey setup
    
    const int HOTKEY_ID = 1;
    if (!RegisterHotKey(NULL, HOTKEY_ID, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, KEY_PRESS_S)) {
        std::cerr << "Failed to register hotkey. It might already be in use.\n";
        UnregisterHotKey(NULL, 1);
        return 1;
    }

    MSG msg = { 0 };
    BOOL ret;
    HANDLE hDIB = NULL;

    while ((ret = GetMessage(&msg, NULL, 0, 0)) != 0) {
        if (ret == -1) {
            std::cerr << "wtf\n";
            break;
        }
        if (msg.message == WM_HOTKEY) {
            if (msg.wParam == HOTKEY_ID) {
                 // 3. Copy (BitBlt) the screen pixels into the memory DC
                BitBlt(hdcMemDC, 0, 0, width, height, hdcScreen, 0, 0, SRCCOPY);

                // 4. Set up bitmap headers to save as a .bmp file
                BITMAP bmpScreen;
                GetObject(hbmScreen, sizeof(BITMAP), &bmpScreen);

                BITMAPFILEHEADER bmfHeader = { 0 };
                BITMAPINFOHEADER bi = { 0 };

                bi.biSize = sizeof(BITMAPINFOHEADER);
                bi.biWidth = bmpScreen.bmWidth;
                bi.biHeight = bmpScreen.bmHeight;
                bi.biPlanes = 1;
                bi.biBitCount = 32;
                bi.biCompression = BI_RGB;

                DWORD dwBmpSize = ((bmpScreen.bmWidth * bi.biBitCount + 31) / 32) * 4 * bmpScreen.bmHeight;
                hDIB = GlobalAlloc(GHND, dwBmpSize);
                if (!hDIB) {
                    std::cerr << "uhhh\n";
                    break;
                }
                char* lpbitmap = (char*)GlobalLock(hDIB);

                // Extract pixel data into the buffer
                GetDIBits(hdcScreen, hbmScreen, 0, (UINT)bmpScreen.bmHeight, lpbitmap, (BITMAPINFO*)&bi, DIB_RGB_COLORS);

                // Write file headers and pixel data to disk
                std::ofstream file(filename, std::ios::out | std::ios::binary);
                if (!file) return 1;

                bmfHeader.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
                bmfHeader.bfSize = dwBmpSize + bmfHeader.bfOffBits;
                bmfHeader.bfType = 0x4D42; // "BM"

                file.write((char*)&bmfHeader, sizeof(BITMAPFILEHEADER));
                file.write((char*)&bi, sizeof(BITMAPINFOHEADER));
                file.write(lpbitmap, dwBmpSize);
                file.close();

            }
        }
    }
    // 5. Clean up resources
    if (hDIB) {
        GlobalUnlock(hDIB);
        GlobalFree(hDIB);
    }
    SelectObject(hdcMemDC, oldObj);
    DeleteObject(hbmScreen);
    DeleteDC(hdcMemDC);
    ReleaseDC(NULL, hdcScreen);
    UnregisterHotKey(NULL, 1);

    return 0;
}

