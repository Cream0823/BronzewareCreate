#ifndef DIALOGS_H
#define DIALOGS_H

#include <vector>
#include <windows.h>
#include <string>

extern std::vector<int> selectedIndices;

extern std::vector<std::vector<int>> controlBlock;

struct Focus {
  int x;
  int y;
  int target;
  int minX;
  int minY;
  int maxX;
  int maxY;
};

enum {
  ID_MENU_SCALE = 1011,
  ID_MENU_ROTATE,
  ID_MENU_MOVE,
  ID_MENU_SPLICE,
  ID_MENU_DELETE,

  IDC_COMBO_REF = 2002,
  IDC_EDIT_X,
  IDC_EDIT_Y,
  IDC_EDIT_SCALE_X,
  IDC_EDIT_SCALE_Y,
  IDC_EDIT_ROTATE,
  IDC_EDIT_N1,
  IDC_EDIT_P1,
  IDC_EDIT_N2,
  IDC_EDIT_P2,
  IDC_BTN_OK,
  IDC_BTN_CANCEL
};

enum { SEL_CENTER_GRAVITY = 0, SEL_USER_DEF };

enum {
  NOTHING = -2,
  MOVE = -1,
  ROTATE,
  SCALE_LD,
  SCALE_LU,
  SCALE_RD,
  SCALE_RU
};

enum { USER_CHILD_CLOSE };

static std::vector<std::string> CtrlPPrims = {"Curve","BSpline"};

// 缩放参数对话框过程
LRESULT CALLBACK ScaleWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                              LPARAM lParam);

// 旋转参数对话框过程
LRESULT CALLBACK RotateWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                               LPARAM lParam);

// 平移参数对话框过程
LRESULT CALLBACK MoveWndProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

// 拼接参数对话框过程
LRESULT CALLBACK SpliceWndProc(HWND hDlg, UINT msg, WPARAM wParam,
                               LPARAM lParam);

// 创建新对话框
void createNewWndDlg(HWND hwnd, int id);

void createBlock(const std::vector<int> &bounding);

void createAngle(const Focus &focus, const std::vector<int> &mouse);

void createControlPs();

int hitTest(int x, int y);

void updateSelectionBlock();

void showContextMenu(HWND hwnd, int x, int y);

void closeDlg(HWND hDlg);

#endif