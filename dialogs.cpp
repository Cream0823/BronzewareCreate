#include "dialogs.h"
#include "PrimitiveManager.h"
#include "graphics_primitives.h"

#include <memory>
#include <string>
#include <vector>

extern PrimitiveManager g_primManager;

extern HINSTANCE g_hInst;
HINSTANCE &hInst = g_hInst;

Color color(0, 255, 0, 0);
int width = 1;
LineStyle style = SOLID;
Color colorfill(255, 255, 255, 0);

// 缩放参数对话框过程
LRESULT CALLBACK ScaleWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                              LPARAM lParam) {
  static HWND hCombo, hEditX, hEditY, hEditScalex, hEditScaley;

  switch (msg) {
  case WM_CREATE: {
    CreateWindowW(L"STATIC", L"参考点:", WS_CHILD | WS_VISIBLE, 10, 10, 70, 20,
                  hDlg, nullptr, hInst, nullptr);

    hCombo = CreateWindowW(
        L"COMBOBOX", nullptr, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 65, 10,
        100, 100, hDlg, (HMENU)IDC_COMBO_REF, hInst, nullptr);
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"重心");
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"自定义");
    SendMessageW(hCombo, CB_SETCURSEL, 0, 0);

    CreateWindowW(L"STATIC", L"X:", WS_CHILD | WS_VISIBLE, 25, 40, 20, 20, hDlg,
                  nullptr, hInst, nullptr);
    hEditX = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 45,
                           40, 50, 20, hDlg, (HMENU)IDC_EDIT_X, hInst, nullptr);

    CreateWindowW(L"STATIC", L"Y:", WS_CHILD | WS_VISIBLE, 110, 40, 20, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditY = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 130,
                           40, 50, 20, hDlg, (HMENU)IDC_EDIT_Y, hInst, nullptr);

    CreateWindowW(L"STATIC", L"缩放系数:", WS_CHILD | WS_VISIBLE, 10, 70, 80,
                  20, hDlg, nullptr, hInst, nullptr);
    CreateWindowW(L"STATIC", L"X:", WS_CHILD | WS_VISIBLE, 25, 100, 20, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditScalex = CreateWindowW(
        L"EDIT", L"1.0", WS_CHILD | WS_VISIBLE | WS_BORDER, 45, 100, 60, 20,
        hDlg, (HMENU)IDC_EDIT_SCALE_X, hInst, nullptr);
    CreateWindowW(L"STATIC", L"Y:", WS_CHILD | WS_VISIBLE, 110, 100, 20, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditScaley = CreateWindowW(
        L"EDIT", L"1.0", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 100, 60, 20,
        hDlg, (HMENU)IDC_EDIT_SCALE_Y, hInst, nullptr);

    CreateWindowW(L"BUTTON", L"确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                  30, 135, 60, 25, hDlg, (HMENU)IDC_BTN_OK, hInst, nullptr);
    CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE, 110, 135, 60, 25,
                  hDlg, (HMENU)IDC_BTN_CANCEL, hInst, nullptr);

    EnableWindow(hEditX, FALSE);
    EnableWindow(hEditY, FALSE);
    return 0;
  }

  case WM_COMMAND:
    switch (LOWORD(wParam)) {
    case IDC_COMBO_REF:
      if (HIWORD(wParam) == CBN_SELCHANGE) {
        int sel = (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0);
        BOOL custom = (sel == 1);
        EnableWindow(hEditX, custom);
        EnableWindow(hEditY, custom);
      }
      break;

    case IDC_BTN_OK: {
      wchar_t buf[256];
      int x = 0, y = 0;
      float sx = 1.0, sy = 1.0;

      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_X), buf, 256);
      x = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_Y), buf, 256);
      y = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_SCALE_X), buf, 256);
      sx = _wtof(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_SCALE_Y), buf, 256);
      sy = _wtof(buf);

      int sel =
          (int)SendMessageW(hCombo, CB_GETCURSEL, 0, 0); // 0-重心 1-自定义

      /**-------------------------------------------------------------------------------------------
       *
       * 缩放操作定义区
       *
       *--------------------------------------------------------------------------------------------
       */
      switch (sel) {
      case SEL_CENTER_GRAVITY: {
        if (selectedIndices.size() > 1) {
          int x = (controlBlock[SCALE_LD][0] + controlBlock[SCALE_RU][0]) / 2;
          int y = (controlBlock[SCALE_LD][1] + controlBlock[SCALE_RU][1]) / 2;

          g_primManager.scaleSelected(selectedIndices, sx, sy, {x, y});
        } else if (selectedIndices.size() == 1) {
          g_primManager.scaleSelected(selectedIndices[0], sx, sy);
        }
      } break;
      case SEL_USER_DEF: {
        g_primManager.scaleSelected(selectedIndices, sx, sy, {x, y});
      } break;
      }
      updateSelectionBlock();

      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }

    case IDC_BTN_CANCEL:
      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }
    break;

  case WM_CLOSE:
    closeDlg(hDlg);
    break;
  }
  return DefWindowProcW(hDlg, msg, wParam, lParam);
}

// 旋转参数窗口过程
LRESULT CALLBACK RotateWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                               LPARAM lParam) {
  static HWND hCombo, hEditX, hEditY, hEditRotate;

  switch (msg) {
  case WM_CREATE: {
    CreateWindowW(L"STATIC", L"参考点:", WS_CHILD | WS_VISIBLE, 10, 10, 70, 20,
                  hDlg, nullptr, hInst, nullptr);

    hCombo = CreateWindowW(
        L"COMBOBOX", nullptr, WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 65, 10,
        100, 100, hDlg, (HMENU)IDC_COMBO_REF, hInst, nullptr);
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"重心");
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"参考点");
    SendMessageW(hCombo, CB_SETCURSEL, 0, 0);

    CreateWindowW(L"STATIC", L"X:", WS_CHILD | WS_VISIBLE, 25, 40, 20, 20, hDlg,
                  nullptr, hInst, nullptr);
    hEditX = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 45,
                           40, 50, 20, hDlg, (HMENU)IDC_EDIT_X, hInst, nullptr);

    CreateWindowW(L"STATIC", L"Y:", WS_CHILD | WS_VISIBLE, 110, 40, 20, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditY = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 130,
                           40, 50, 20, hDlg, (HMENU)IDC_EDIT_Y, hInst, nullptr);

    CreateWindowW(L"STATIC", L"旋转角度:", WS_CHILD | WS_VISIBLE, 10, 70, 80,
                  20, hDlg, nullptr, hInst, nullptr);
    hEditRotate =
        CreateWindowW(L"EDIT", L"1.0", WS_CHILD | WS_VISIBLE | WS_BORDER, 75,
                      70, 60, 20, hDlg, (HMENU)IDC_EDIT_ROTATE, hInst, nullptr);
    CreateWindowW(L"STATIC", L"°", WS_CHILD | WS_VISIBLE, 140, 70, 80, 20, hDlg,
                  nullptr, hInst, nullptr);

    CreateWindowW(L"BUTTON", L"确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                  30, 105, 60, 25, hDlg, (HMENU)IDC_BTN_OK, hInst, nullptr);
    CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE, 110, 105, 60, 25,
                  hDlg, (HMENU)IDC_BTN_CANCEL, hInst, nullptr);

    EnableWindow(hEditX, FALSE);
    EnableWindow(hEditY, FALSE);
    return 0;
  }

  case WM_COMMAND: {
    switch (LOWORD(wParam)) {
    case IDC_COMBO_REF:
      if (HIWORD(wParam) == CBN_SELCHANGE) {
        int sel = (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0);
        BOOL custom = (sel == 1);
        EnableWindow(hEditX, custom);
        EnableWindow(hEditY, custom);
      }
      break;

    case IDC_BTN_OK: {
      wchar_t buf[256];
      double angle = 1.0;
      int x = 0, y = 0;

      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_X), buf, 256);
      x = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_Y), buf, 256);
      y = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_ROTATE), buf, 256);
      angle = _wtof(buf);
      int sel =
          (int)SendMessageW(hCombo, CB_GETCURSEL, 0, 0); // 0-重心 1-自定义

      /**-------------------------------------------------------------------------------------------
       *
       * 旋转操作定义区
       *
       *--------------------------------------------------------------------------------------------
       */
      switch (sel) {
      case SEL_CENTER_GRAVITY: {
        if (selectedIndices.size() > 1) {
          int x = (controlBlock[SCALE_LD][0] + controlBlock[SCALE_RU][0]) / 2;
          int y = (controlBlock[SCALE_LD][1] + controlBlock[SCALE_RU][1]) / 2;

          g_primManager.rotateSelected(selectedIndices, angle, {x, y});
        } else if (selectedIndices.size() == 1) {
          g_primManager.rotateSelected(selectedIndices[0], angle);
        }
      } break;
      case SEL_USER_DEF: {
        g_primManager.rotateSelected(selectedIndices, angle, {x, y});
      } break;
      }

      updateSelectionBlock();

      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }

    case IDC_BTN_CANCEL:
      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }
    break;
  }
  case WM_CLOSE:
    closeDlg(hDlg);
    break;
  }
  return DefWindowProcW(hDlg, msg, wParam, lParam);
}

// 平移参数对话框过程
LRESULT CALLBACK MoveWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                             LPARAM lParam) {
  static HWND hCombo, hEditX, hEditY;

  switch (msg) {
  case WM_CREATE: {
    CreateWindowW(L"STATIC", L"X:", WS_CHILD | WS_VISIBLE, 25, 10, 20, 20, hDlg,
                  nullptr, hInst, nullptr);
    hEditX = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 45,
                           10, 50, 20, hDlg, (HMENU)IDC_EDIT_X, hInst, nullptr);

    CreateWindowW(L"STATIC", L"Y:", WS_CHILD | WS_VISIBLE, 25, 40, 20, 20, hDlg,
                  nullptr, hInst, nullptr);
    hEditY = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 45,
                           40, 50, 20, hDlg, (HMENU)IDC_EDIT_Y, hInst, nullptr);

    CreateWindowW(L"BUTTON", L"确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                  30, 75, 60, 25, hDlg, (HMENU)IDC_BTN_OK, hInst, nullptr);
    CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE, 110, 75, 60, 25,
                  hDlg, (HMENU)IDC_BTN_CANCEL, hInst, nullptr);

    return 0;
  }

  case WM_COMMAND:
    switch (LOWORD(wParam)) {

    case IDC_BTN_OK: {
      wchar_t buf[256];
      int x = 0, y = 0;

      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_X), buf, 256);
      x = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_Y), buf, 256);
      y = _wtoi(buf);

      // std::wstringstream ss;
      // ss << L"X=" << x << L", Y=" << y;
      // MessageBoxW(hDlg, ss.str().c_str(), L"平移参数", MB_OK);

      g_primManager.translateSelected(selectedIndices, x, y);
      updateSelectionBlock();

      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }

    case IDC_BTN_CANCEL:
      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }
    break;

  case WM_CLOSE:
    closeDlg(hDlg);
    break;
  }
  return DefWindowProcW(hDlg, msg, wParam, lParam);
}

// 拼接参数对话框过程
LRESULT CALLBACK SpliceWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                               LPARAM lParam) {
  static HWND hCombo, hEditN1, hEditP1, hEditN2, hEditP2;

  switch (msg) {
  case WM_CREATE: {
    CreateWindowW(L"STATIC", L"多边形1:", WS_CHILD | WS_VISIBLE, 10, 10, 70, 20,
                  hDlg, nullptr, hInst, nullptr);

    CreateWindowW(L"STATIC", L"边数:", WS_CHILD | WS_VISIBLE, 10, 40, 35, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditN1 =
        CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 50, 40,
                      50, 20, hDlg, (HMENU)IDC_EDIT_N1, hInst, nullptr);
    CreateWindowW(L"STATIC", L"位置:", WS_CHILD | WS_VISIBLE, 115, 40, 35, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditP1 =
        CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 155, 40,
                      50, 20, hDlg, (HMENU)IDC_EDIT_P1, hInst, nullptr);

    CreateWindowW(L"STATIC", L"多边形2:", WS_CHILD | WS_VISIBLE, 10, 70, 70, 20,
                  hDlg, nullptr, hInst, nullptr);

    CreateWindowW(L"STATIC", L"边数:", WS_CHILD | WS_VISIBLE, 10, 100, 35, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditN2 =
        CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 50, 100,
                      50, 20, hDlg, (HMENU)IDC_EDIT_N2, hInst, nullptr);
    CreateWindowW(L"STATIC", L"位置:", WS_CHILD | WS_VISIBLE, 115, 100, 35, 20,
                  hDlg, nullptr, hInst, nullptr);
    hEditP2 =
        CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 155, 100,
                      50, 20, hDlg, (HMENU)IDC_EDIT_P2, hInst, nullptr);

    CreateWindowW(L"BUTTON", L"确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                  30, 135, 60, 25, hDlg, (HMENU)IDC_BTN_OK, hInst, nullptr);
    CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE, 110, 135, 60, 25,
                  hDlg, (HMENU)IDC_BTN_CANCEL, hInst, nullptr);

    return 0;
  }

  case WM_COMMAND:
    switch (LOWORD(wParam)) {

    case IDC_BTN_OK: {
      wchar_t buf[256];
      int n1 = 1, n2 = 1;
      float p1 = 0.0, p2 = 0.0;

      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_N1), buf, 256);
      n1 = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_N2), buf, 256);
      n2 = _wtoi(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_P1), buf, 256);
      p1 = _wtof(buf);
      GetWindowTextW(GetDlgItem(hDlg, IDC_EDIT_P2), buf, 256);
      p2 = _wtof(buf);

      // std::wstringstream ss;
      // ss << L"X=" << x << L", Y=" << y;
      g_primManager.SplicePrimitives(selectedIndices, n1, n2, p1, p2);

      updateSelectionBlock();

      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }

    case IDC_BTN_CANCEL:
      SendMessageW(hDlg, WM_CLOSE, 0, 0);
      break;
    }
    break;

  case WM_CLOSE:
    closeDlg(hDlg);
    break;
  }
  return DefWindowProcW(hDlg, msg, wParam, lParam);
}

void createNewWndDlg(HWND hwnd, int id) {
  switch (id) {
  case ID_MENU_SCALE: {

    // 注册缩放对话框窗口类，只注册一次！
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = ScaleWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ScaleDialogClass";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hScale = CreateWindowW(
        L"ScaleDialogClass", L"缩放参数",
        WS_OVERLAPPEDWINDOW | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 200, 150,
        230, 210, hwnd, nullptr, hInst, nullptr);

    ShowWindow(hScale, SW_SHOW);
    UpdateWindow(hScale);

    if (hScale) {
      MSG msg2;
      while (IsWindow(hScale) && GetMessageW(&msg2, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hScale, &msg2)) {
          TranslateMessage(&msg2);
          DispatchMessageW(&msg2);
        }
      }
    }

    break;
  }
  case ID_MENU_ROTATE: {
    // 注册旋转对话框窗口类，只注册一次！
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = RotateWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"RotateDialogClass";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hRotate = CreateWindowW(
        L"RotateDialogClass", L"旋转参数",
        WS_OVERLAPPEDWINDOW | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 200, 150,
        230, 180, hwnd, nullptr, hInst, nullptr);

    ShowWindow(hRotate, SW_SHOW);
    UpdateWindow(hRotate);

    if (hRotate) {
      MSG msg2;
      while (IsWindow(hRotate) && GetMessageW(&msg2, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hRotate, &msg2)) {
          TranslateMessage(&msg2);
          DispatchMessageW(&msg2);
        }
      }
    }
  } break;
  case ID_MENU_MOVE: { // 注册平移对话框窗口类，只注册一次！
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = MoveWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"MoveDialogClass";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hMove = CreateWindowW(
        L"MoveDialogClass", L"平移参数",
        WS_OVERLAPPEDWINDOW | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 200, 150,
        230, 160, hwnd, nullptr, hInst, nullptr);

    ShowWindow(hMove, SW_SHOW);
    UpdateWindow(hMove);

    if (hMove) {
      MSG msg2;
      while (IsWindow(hMove) && GetMessageW(&msg2, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hMove, &msg2)) {
          TranslateMessage(&msg2);
          DispatchMessageW(&msg2);
        }
      }
    }
  } break;
  case ID_MENU_SPLICE: { // 注册拼接对话框窗口类，只注册一次！
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = SpliceWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"SpliceDialogClass";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hSplice = CreateWindowW(
        wc.lpszClassName, L"拼接参数",
        WS_OVERLAPPEDWINDOW | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 200, 150,
        230, 210, hwnd, nullptr, hInst, nullptr);

    ShowWindow(hSplice, SW_SHOW);
    UpdateWindow(hSplice);

    if (hSplice) {
      MSG msg2;
      while (IsWindow(hSplice) && GetMessageW(&msg2, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hSplice, &msg2)) {
          TranslateMessage(&msg2);
          DispatchMessageW(&msg2);
        }
      }
    }
  } break;
  }
}

void createBlock(const std::vector<int> &bounding) {
  g_primManager.ClearTempPrimitives();
  controlBlock.clear();

  int minX = bounding[0];
  int minY = bounding[1];
  int maxX = bounding[2];
  int maxY = bounding[3];

  // 创建临时直线*5
  g_primManager.AddTempPrimitive(std::make_unique<Line>(
      std::vector<int>{minX, minY}, std::vector<int>{maxX, minY}, color, width,
      style));
  g_primManager.AddTempPrimitive(std::make_unique<Line>(
      std::vector<int>{minX, maxY}, std::vector<int>{maxX, maxY}, color, width,
      style));
  g_primManager.AddTempPrimitive(std::make_unique<Line>(
      std::vector<int>{minX, minY}, std::vector<int>{minX, maxY}, color, width,
      style));
  g_primManager.AddTempPrimitive(std::make_unique<Line>(
      std::vector<int>{maxX, minY}, std::vector<int>{maxX, maxY}, color, width,
      style));
  g_primManager.AddTempPrimitive(std::make_unique<Line>(
      std::vector<int>{(minX + maxX) / 2, minY},
      std::vector<int>{(minX + maxX) / 2, minY - 20}, color, width, style));

  // 创建控制点*5（不能改顺序）

  std::vector<int> point = {(minX + maxX) / 2, minY - 20};
  controlBlock.push_back(point);
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(point, 5, 5, color, width, style, colorfill));

  point = {minX, minY};
  controlBlock.push_back(point);
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(point, 5, 5, color, width, style, colorfill));

  point = {minX, maxY};
  controlBlock.push_back(point);
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(point, 5, 5, color, width, style, colorfill));

  point = {maxX, minY};
  controlBlock.push_back(point);
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(point, 5, 5, color, width, style, colorfill));

  point = {maxX, maxY};
  controlBlock.push_back(point);
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(point, 5, 5, color, width, style, colorfill));
}

void createAngle(const Focus &focus, const std::vector<int> &mouse) {
  g_primManager.ClearTempPrimitives();
  controlBlock.clear();

  std::vector<int> center = {(focus.minX + focus.maxX) / 2,
                             (focus.minY + focus.maxY) / 2};
  std::vector<int> start = {focus.x, focus.y};
  std::vector<int> end = {mouse[0], mouse[1]};

  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(start, 5, 5, color, width, style, colorfill));
  g_primManager.AddTempPrimitive(
      std::make_unique<Line>(start, center, color, width, style, colorfill));
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(center, 5, 5, color, width, style, colorfill));
  g_primManager.AddTempPrimitive(
      std::make_unique<Line>(center, end, color, width, style, colorfill));
  g_primManager.AddTempPrimitive(
      std::make_unique<ellipse>(end, 5, 5, color, width, style, colorfill));
}

void createControlPs() {
  std::vector<std::vector<int>> CPs =
      g_primManager.getControlPoints(selectedIndices[0]);
  for (std::vector<int> Point : CPs) {
    g_primManager.AddTempPrimitive(
        std::make_unique<ellipse>(Point, 5, 5, color, width, style, colorfill));
  }
}

int hitTest(int x, int y) {
  if (!controlBlock.empty()) {
    int hit = g_primManager.GetHittedTempPrim(x, y);
    if (hit >= 5)
      return -(hit - 3);
  }
  return g_primManager.GetHittedPrim(x, y);
}

void updateSelectionBlock() {
  if (selectedIndices.empty()) {
    g_primManager.ClearTempPrimitives();
    return;
  }
  createBlock(g_primManager.GetBoundingRect(selectedIndices));

  if (selectedIndices.size() == 1) {
    string type = g_primManager.getType(selectedIndices[0]);
    if (type == "Polygon")
    {
        g_primManager.AddTempPrimitive(
            std::make_unique<ellipse>(g_primManager.getControlPoints(selectedIndices[0])[0], 5, 5, color, width, style, colorfill));
        g_primManager.AddTempPrimitive(
            std::make_unique<ellipse>(g_primManager.getControlPoints(selectedIndices[0])[1], 5, 5, color, width, style, colorfill));
    }
    for (string prim : CtrlPPrims) {
      if (type == prim) {
        createControlPs();
      }
    }
  }
}

void showContextMenu(HWND hwnd, int x, int y) {
  HMENU hMenu = CreatePopupMenu();

  bool hasSelection = !selectedIndices.empty();
  bool spliceCtrl = false;
  if (selectedIndices.size() == 2) {
    spliceCtrl = true;
    for (int target : selectedIndices) {
      if (g_primManager.getType(target) != "Polygon") {
        spliceCtrl = false;
      }
    }
  }

  AppendMenuW(hMenu, MF_STRING | (hasSelection ? 0 : MF_GRAYED), ID_MENU_SCALE,
              L"缩放");
  AppendMenuW(hMenu, MF_STRING | (hasSelection ? 0 : MF_GRAYED), ID_MENU_ROTATE,
              L"旋转");
  AppendMenuW(hMenu, MF_STRING | (hasSelection ? 0 : MF_GRAYED), ID_MENU_MOVE,
              L"平移");
  AppendMenuW(hMenu, MF_STRING | (spliceCtrl ? 0 : MF_GRAYED), ID_MENU_SPLICE,
              L"拼接");
  AppendMenuW(hMenu, MF_STRING | (hasSelection ? 0 : MF_GRAYED), ID_MENU_DELETE,
              L"删除");

  POINT pt = {x, y};

  TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
  DestroyMenu(hMenu);
}

void closeDlg(HWND hDlg) {
  HWND hParent = GetParent(hDlg);
  PostMessage(hParent, WM_USER + USER_CHILD_CLOSE, 0, 0);
  DestroyWindow(hDlg);
}