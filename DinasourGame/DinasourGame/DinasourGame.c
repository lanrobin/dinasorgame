#include <stdio.h>
#include <tchar.h>
#include <windows.h>

#define WINDOW_WIDTH 1224
#define WINDOW_HEIGHT 1024
#define GAME_AREA_WIDTH 1024
#define TEXTBOX_WIDTH 200

#define TEXTBOX_BG_COLOR RGB(266, 234, 244)
#define TEXT_COLOR RBG(0,0,0)

// Globals
HWND hWndGameArea;
HWND hWndTextBox;
HBRUSH hbrLightGreen;

// Forward declarations
LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

void AppendTextToTextbox(const TCHAR *newText) {
  if (hWndTextBox == NULL) {
    return;
  }

  // Get the current length of the text in the edit control
  int textLength = GetWindowTextLength(hWndTextBox);

  // Add a newline character if the textbox isn't empty
  if (textLength > 0) {
    SendMessage(hWndTextBox, EM_SETSEL, (WPARAM)textLength, (LPARAM)textLength);
    SendMessage(hWndTextBox, EM_REPLACESEL, (WPARAM)FALSE, (LPARAM) _T("\r\n"));
  }

  // Set the selection to the end of the current text
  SendMessage(hWndTextBox, EM_SETSEL, (WPARAM)textLength, (LPARAM)textLength);

  // Append the new text
  SendMessage(hWndTextBox, EM_REPLACESEL, (WPARAM)FALSE, (LPARAM)newText);
}

// Main entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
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

  // Create the text box control
  hWndTextBox =
      CreateWindowEx(0, _T("EDIT"), _T(""),
                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE |
                         ES_AUTOHSCROLL | ES_AUTOVSCROLL,
                     GAME_AREA_WIDTH, 0, TEXTBOX_WIDTH, WINDOW_HEIGHT, hWnd,
                     (HMENU)101, // Child ID
                     hInstance, NULL);

  // Set the background and text color for the textbox
  hbrLightGreen = CreateSolidBrush(TEXTBOX_BG_COLOR); 

  // Show the window
  ShowWindow(hWnd, nCmdShow);
  UpdateWindow(hWnd);

  // Set up the timer for the game area repaint
  SetTimer(hWnd, 1, 1000 / 60, NULL); // 60 FPS

  // Message loop
  MSG msg = {0};
  while (GetMessage(&msg, NULL, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  // Clean up
  DeleteObject(hbrLightGreen);

  return 0;
}

LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam,
                            LPARAM lParam) {
  switch (uMsg) {
  case WM_CREATE: {
    // Create a static control for the game area
    hWndGameArea = CreateWindowEx(0, _T("STATIC"), _T(""),
                                  WS_CHILD | WS_VISIBLE | SS_NOTIFY, 0, 0,
                                  GAME_AREA_WIDTH, WINDOW_HEIGHT, hWnd,
                                  (HMENU)100, GetModuleHandle(NULL), NULL);
  } break;

  case WM_CTLCOLOREDIT:
  case WM_CTLCOLORSTATIC: {
    HDC hdcStatic = (HDC)wParam;
    HWND hwndCtrl = (HWND)lParam;
    if (hwndCtrl == hWndTextBox) {
      SetTextColor(hdcStatic, TEXT_COLOR);     // Black
      SetBkColor(hdcStatic, TEXTBOX_BG_COLOR); 
      return (LRESULT)hbrLightGreen;
    }
  } break;

  case WM_TIMER:
    if (wParam == 1) {
      // Invalidate the game area to force a repaint
      InvalidateRect(hWndGameArea, NULL, FALSE);
    }
    break;

  case WM_PAINT: {
    // This is where you would draw your game logic
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWndGameArea, &ps);

    // Example: Drawing a rectangle on the game area
    FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));

    EndPaint(hWndGameArea, &ps);
  } break;

  case WM_DESTROY:
    KillTimer(hWnd, 1);
    PostQuitMessage(0);
    break;

  case WM_KEYDOWN:
    switch (wParam) {
    case VK_LEFT:
      // Handle left arrow key press
      AppendTextToTextbox(_T("Left arrow key pressed"));
      break;
    case VK_RIGHT:
      // Handle right arrow key press
      AppendTextToTextbox(_T("Right arrow key pressed"));
      break;
    case VK_UP:
      // Handle up arrow key press
      AppendTextToTextbox(_T("Up arrow key pressed"));
      break;
    case VK_DOWN:
        // Handle down arrow key press
      AppendTextToTextbox(_T("Down arrow key pressed"));
        break;
    case VK_SPACE:
      // Handle spacebar press
      AppendTextToTextbox(_T("Spacebar pressed"));
      break;
    case 'A': // For letter keys, the VK code is the ASCII value
      // Handle 'A' key press
      AppendTextToTextbox(_T("'A' key pressed"));
      break;
    }
    break;
  default:
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
  }
  return 0;
}