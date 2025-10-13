#include <stdio.h>
#include <tchar.h>
#include <windows.h>
#include "resource.h"

#define WINDOW_WIDTH 1224
#define WINDOW_HEIGHT 1024
#define GROUND_HEIGH 800
#define DINASOR_MAX_JUMP_HEIGHT 400
#define DINASOR_JUMP_TIME 1000 // milliseconds
#define DINASOR_JUMP_STEP  6
#define GAME_UPDATE_FREQUENCY  34
#define CACTUS_EACH_MOVE_SMALL 10
#define CACTUS_EACH_MOVE_BIG   20

#define TEXT_COLOR RGB(0,0,0)


HINSTANCE MainHInstance = NULL;

UINT_PTR uTimerId = 0;

HBITMAP hBitMapDinasor;
HDC hdcDinasor;
HBITMAP hdcDinasorOld;
int dinasorBitMapHeight = 0;
int dinasorBitMapWidth = 0;
int dinasorX = 100;
int dinasorY = 0;
int dinasorJumpHeight = 0;

HBITMAP hBitMapCactus;
HDC hdcCactus;
HBITMAP hdcCactusOld;
int cactusBitMapHeight = 0;
int cactusBitMapWidth = 0;
int cactusX = WINDOW_WIDTH;
int cactusY = 0;

HBITMAP hBitMapCactus2;
HDC hdcCactus2;
HBITMAP hdcCactusOld2;
int cactusBitMapHeight2 = 0;
int cactusBitMapWidth2 = 0;
int cactusX2 = WINDOW_WIDTH;
int cactusY2 = 0;

HDC currentHdcCactus;
int currentCactusBitMapHeight = 0;
int currentCactusBitMapWidth = 0;
int currentCactusX = WINDOW_WIDTH;
int currentCactusY = 0;
int currentCactusMove = 0;

int gameRunning = 1;
int cactusAppearTimes = 0;

ULONGLONG dinasorJumpStartTime = 0L;
ULONGLONG lastGameUpdatedTime = 0L;


// Function to attach and setup the console
void CreateConsole()
{
    // 1. Allocate a new console for the process
    if (AllocConsole())
    {
        // 2. Redirect stdout (used by std::cout) to the new console
        //    "CONOUT$" is the name of the console output stream
        FILE* fp_out;
        freopen_s(&fp_out, "CONOUT$", "w", stdout);

        // 3. Optional: Redirect stdin (used by std::cin) for input
        //    "CONIN$" is the name of the console input stream
        FILE* fp_in;
        freopen_s(&fp_in, "CONIN$", "r", stdin);

        // 4. Optional: Set the console window title
        SetConsoleTitle(L"Debugging Console");

        // Note: The console window will close when your main application ends,
        // unless you explicitly wait for input or use FreeConsole().
    }
}

// Function to close the console before exiting
void DestroyConsole()
{
    // Release the console
    FreeConsole();
}


// Forward declarations
LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);


// Main entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {

// Call this at the start of your application
CreateConsole();
  MainHInstance = hInstance;
  const TCHAR CLASS_NAME[] = _T("DinosaurGameClass");
  WNDCLASS wc = {0};

  // Register the window class
  wc.lpfnWndProc = WindowProc;
  wc.hInstance = hInstance;
  wc.lpszClassName = CLASS_NAME;
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

  if (!RegisterClass(&wc)) {
    return 0;
  }

  // Create the main window
  HWND hWnd = CreateWindowEx(0, CLASS_NAME, _T("Dinasour Game"),
                             WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX &
                                 ~WS_THICKFRAME, // Fixed size
                             CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH,
                             WINDOW_HEIGHT, NULL, NULL, hInstance, NULL);

  if (hWnd == NULL) {
    return 0;
  }

  // Adjust the window size to account for non-client area
  RECT rc = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
  AdjustWindowRect(&rc, GetWindowLong(hWnd, GWL_STYLE), FALSE);
  SetWindowPos(hWnd, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
               SWP_NOMOVE | SWP_NOZORDER);

  // Show the window
  ShowWindow(hWnd, nCmdShow);
  UpdateWindow(hWnd);

  // Message loop
  MSG msg = {0};
  while (gameRunning == 1) {
      while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
          if (msg.message == WM_QUIT) {
              gameRunning = 0;
          }

          TranslateMessage(&msg);
          DispatchMessage(&msg);
      }

      RECT dinasorRect = { dinasorX, dinasorY + dinasorJumpHeight, dinasorX + dinasorBitMapWidth, dinasorY + dinasorBitMapHeight + dinasorJumpHeight };
      RECT cactusRect = { currentCactusX, currentCactusY, currentCactusX + currentCactusBitMapWidth, currentCactusY + currentCactusBitMapHeight };
      RECT intersectRect;
      if (IntersectRect(&intersectRect, &dinasorRect, &cactusRect)) {
          printf("dinasorRect:{%d, %d, %d, %d}\n", dinasorRect.left, dinasorRect.top, dinasorRect.right, dinasorRect.bottom);
          printf("cactusRect:{%d, %d, %d, %d}\n", cactusRect.left, cactusRect.top, cactusRect.right, cactusRect.bottom);
          printf("intersectRect:{%d, %d, %d, %d}\n", intersectRect.left, intersectRect.top, intersectRect.right, intersectRect.bottom);
          MessageBox(hWnd, L"Game Over!", L"Haha!", MB_OK);
          gameRunning = 0;
      }

      ULONGLONG currentTime = GetTickCount64();
      if (lastGameUpdatedTime + GAME_UPDATE_FREQUENCY < currentTime) {
          if (dinasorJumpStartTime + DINASOR_JUMP_TIME > currentTime) {

              float jump = (((float)(currentTime - dinasorJumpStartTime)) / DINASOR_JUMP_TIME) * DINASOR_MAX_JUMP_HEIGHT;
              dinasorJumpHeight = (int)(-jump);
              //printf("Jump up, dinasorJumpHeight=%d\n", dinasorJumpHeight);
          }
          else if (dinasorJumpStartTime + 2 * DINASOR_JUMP_TIME > currentTime) {
              float jump = (((float)(DINASOR_JUMP_TIME - (currentTime - dinasorJumpStartTime - DINASOR_JUMP_TIME))) / DINASOR_JUMP_TIME) * DINASOR_MAX_JUMP_HEIGHT;
              //float jump = ((float)(dinasorJumpStartTime - currentTime) / DINASOR_JUMP_TIME) * DINASOR_MAX_JUMP_HEIGHT;
              dinasorJumpHeight = (int)(-jump);
              //printf("Jump down, dinasorJumpHeight=%d\n", dinasorJumpHeight);
          }
          else {
              dinasorJumpHeight = 0;
          }

          if (currentCactusX < -currentCactusBitMapWidth) {
              currentCactusX = WINDOW_WIDTH + cactusBitMapWidth;
              cactusAppearTimes++;
              printf("Create a new Cactus. You passed %d.CONGRATUALATIONS!!!!\n", cactusAppearTimes);

              if (cactusAppearTimes % 3 == 0) {
                  currentHdcCactus = hdcCactus2;
                  currentCactusX = cactusX2;
                  currentCactusY = cactusY2;
                  currentCactusBitMapHeight = cactusBitMapHeight2;
                  currentCactusBitMapWidth = cactusBitMapWidth2;
                  currentCactusMove = CACTUS_EACH_MOVE_BIG;
              }
              else {
                  currentHdcCactus = hdcCactus;
                  currentCactusX = cactusX;
                  currentCactusY = cactusY;
                  currentCactusBitMapHeight = cactusBitMapHeight;
                  currentCactusBitMapWidth = cactusBitMapWidth;
                  currentCactusMove = CACTUS_EACH_MOVE_SMALL;
              }
          }
          else {
              currentCactusX -= currentCactusMove;
          }

          InvalidateRect(hWnd, NULL, FALSE);
          lastGameUpdatedTime = currentTime;
      }
  }

  // Call this before your application returns
  DestroyConsole();
  return 0;
}

LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam,
                            LPARAM lParam) {
  switch (uMsg) {
  case WM_CREATE: {
    hBitMapDinasor = (HBITMAP)LoadImage(MainHInstance, MAKEINTRESOURCE(IDB_BITMAP1), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
    hdcDinasor = CreateCompatibleDC(NULL);
    hdcDinasorOld = (HBITMAP)SelectObject(hdcDinasor, hBitMapDinasor);
    BITMAP bm;
    GetObject(hBitMapDinasor, sizeof(bm), &bm);
    dinasorBitMapHeight = bm.bmHeight;
    dinasorBitMapWidth = bm.bmWidth;
    dinasorY = GROUND_HEIGH - dinasorBitMapHeight - 1;

    hBitMapCactus = (HBITMAP)LoadImage(MainHInstance, MAKEINTRESOURCE(IDB_BITMAP2), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
    hdcCactus = CreateCompatibleDC(NULL);
    hdcCactusOld = (HBITMAP)SelectObject(hdcCactus, hBitMapCactus);
    GetObject(hBitMapCactus, sizeof(bm), &bm);
    cactusBitMapHeight = bm.bmHeight;
    cactusBitMapWidth = bm.bmWidth;
    cactusY = GROUND_HEIGH - cactusBitMapHeight - 1;

    hBitMapCactus2 = (HBITMAP)LoadImage(MainHInstance, MAKEINTRESOURCE(IDB_BITMAP3), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
    hdcCactus2 = CreateCompatibleDC(NULL);
    hdcCactusOld2 = (HBITMAP)SelectObject(hdcCactus2, hBitMapCactus2);
    GetObject(hBitMapCactus2, sizeof(bm), &bm);
    cactusBitMapHeight2 = bm.bmHeight;
    cactusBitMapWidth2 = bm.bmWidth;
    cactusY2 = GROUND_HEIGH - cactusBitMapHeight2 - 1;

    // We initially let cactus1 coming.
    currentHdcCactus = hdcCactus;
    currentCactusBitMapHeight = cactusBitMapHeight;
    currentCactusBitMapWidth = cactusBitMapWidth;
    currentCactusX = cactusX;
    currentCactusY = cactusY;
    currentCactusMove = CACTUS_EACH_MOVE_SMALL;

  } break;

  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORSTATIC: {
    HDC hdcStatic = (HDC)wParam;
    HWND hwndCtrl = (HWND)lParam;
  } break;

  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    // Example: Drawing a rectangle on the game area
    FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));

    HPEN hNewPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0)); // Solid, 2-pixel width, Red color

    HPEN hRectPen = CreatePen(PS_DASH, 2, RGB(128, 128, 0)); // Solid, 2-pixel width, Green color

    HPEN hOldPen = (HPEN)SelectObject(hdc, hNewPen);
    // Moves the current position to (x1, y1)
    MoveToEx(hdc, 0, GROUND_HEIGH, NULL);
    // Draws a line from the current position (x1, y1) to (x2, y2)
    LineTo(hdc, WINDOW_WIDTH, GROUND_HEIGH);
    
    // Draw hero rect.
    SelectObject(hdc, hRectPen);
    MoveToEx(hdc, dinasorX, dinasorY + dinasorJumpHeight, NULL);
    LineTo(hdc, dinasorX + dinasorBitMapWidth, dinasorY + dinasorJumpHeight);
    LineTo(hdc, dinasorX + dinasorBitMapWidth, dinasorY + dinasorBitMapHeight + dinasorJumpHeight);
    LineTo(hdc, dinasorX, dinasorY + dinasorBitMapHeight + dinasorJumpHeight);
    LineTo(hdc, dinasorX, dinasorY + dinasorJumpHeight - 1);

    MoveToEx(hdc, currentCactusX, currentCactusY, NULL);
    LineTo(hdc, currentCactusX + currentCactusBitMapWidth, currentCactusY);
    LineTo(hdc, currentCactusX + currentCactusBitMapWidth, currentCactusY + currentCactusBitMapHeight);
    LineTo(hdc, currentCactusX, currentCactusY + currentCactusBitMapHeight);
    LineTo(hdc, currentCactusX, currentCactusY - 1);
   
    BitBlt(hdc, dinasorX, (int)(dinasorY + dinasorJumpHeight), dinasorBitMapWidth, dinasorBitMapHeight, hdcDinasor, 0, 0, SRCCOPY);

    BitBlt(hdc, currentCactusX, currentCactusY, currentCactusBitMapWidth, currentCactusBitMapHeight, currentHdcCactus, 0, 0, SRCCOPY);

    // Restore the old pen
    SelectObject(hdc, hOldPen);

    // Delete the custom pen
    DeleteObject(hNewPen);

    EndPaint(hWnd, &ps);
  } break;

  case WM_DESTROY:
    // restore
    SelectObject(hdcDinasor, hdcDinasorOld);
    DeleteDC(hdcDinasor);
    hdcDinasor = NULL;
    DeleteObject(hBitMapDinasor);
    hBitMapDinasor = NULL;

    SelectObject(hdcCactus, hdcCactusOld);
    DeleteDC(hdcCactus);
    hdcCactus = NULL;
    DeleteObject(hBitMapCactus);
    hBitMapCactus = NULL;

    SelectObject(hdcCactus2, hdcCactusOld2);
    DeleteDC(hdcCactus2);
    hdcCactus2 = NULL;
    DeleteObject(hBitMapCactus2);
    hBitMapCactus2 = NULL;
    PostQuitMessage(0);
    break;

  case WM_KEYDOWN:
    switch (wParam) {
    case VK_LEFT:
      // Handle left arrow key press
        printf("Left arrow key pressed\n");
      break;
    case VK_RIGHT:
      // Handle right arrow key press
        printf("Right arrow key pressed\n");
      break;
    case VK_UP:
      // Handle up arrow key press
        printf("Up arrow key pressed\n");
      break;
    case VK_DOWN:
        // Handle down arrow key press
        printf("Down arrow key pressed\n");
        break;
    case VK_SPACE:
      // Handle spacebar press
        //printf("Spacebar pressed\n");
        if (dinasorJumpStartTime + 2 * DINASOR_JUMP_TIME < GetTickCount64()) {
            dinasorJumpStartTime = GetTickCount64();
        }
        else {
            //printf("Dinasor is jumping\n");
        }
      break;
    case 'A': // For letter keys, the VK code is the ASCII value
      // Handle 'A' key press
      printf("'A' key pressed\n");
      break;
    }
    break;
  default:
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
  }
  return 0;
}