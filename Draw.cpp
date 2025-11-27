#include "graphics_primitives.h"
#define _WIN32_WINNT 0x0601 // Windows 7及以上

#include <windows.h>
#include <windowsx.h>

#include <commctrl.h>
#include <algorithm>
#include <vector>

#include "Draw.h"
#include "PrimitiveManager.h"
#include "dialogs.h"
#include "geometry.h"
#include "BronzeCreator.h"

#pragma comment(lib, "comctl32.lib")
using namespace std;

// ------------------------------ 基本数据结构 ------------------------------

enum class Tool {
    Select,
    Line,
    Circle,
    Arc,
    Polygon,
    Bezier,
    BSpline,
    Delete,
    Fill,
    Rec_ClipWindow,
    Poly_ClipWindow
};

enum class ShapeType { Line, Circle, Polygon, Bezier };

// 全局状态（Demo 简化处理）
HINSTANCE g_hInst{};
static HWND g_hMain{};
static Tool g_tool = Tool::Line;
static Color g_penColor = RGB(0, 0, 0);
static LineStyle g_penStyle = SOLID;
static int g_penWidth = 1;
PrimitiveManager g_primManager;
// 青铜器创建管理
BronzewareCreator bCreator;

// 全局菜单句柄
static HMENU hLineStyleMenu = nullptr; // 线型菜单
static HMENU hLineWidthMenu = nullptr; // 线宽菜单
// 交互临时
static bool g_drawing = false;
// 圆弧绘制
static bool g_arcInProgress = false;           // 圆弧逐点创建
static std::vector<vector<int>> g_arcVertices; // 圆弧当前点集
// 多边形绘制
static bool g_polyInProgress = false;           // 多边形逐点创建
static std::vector<vector<int>> g_polyVertices; // 多边形当前点集
// 贝塞尔曲线绘制
static bool g_bezierInProgress = false;           // 贝塞尔曲线逐点创建
static std::vector<vector<int>> g_bezierVertices; // 贝塞尔当前点集
// B样条曲线绘制
static bool g_BSplineInProgress = false;           // B样条曲线逐点创建
static std::vector<vector<int>> g_BSplineVertices; // B样条当前点集
// 剪裁窗口绘制
static bool g_clipWindowInProgress = false;
static std::vector<vector<int>> g_clipWindowVertices; //裁剪窗口点集

//菜单栏互斥集
UINT drawIDs[] = { ID_LINE, ID_CIRCLE, ID_POLYGON, ID_ARC, ID_BEZIER, ID_BSPLINE, ID_FILL, ID_SELECT , ID_REC_CLIPWINDOW, ID_POLY_CLIPWINDOW };

/**author:scl */
std::vector<int> selectedIndices; // 选中的图元
std::vector<std::vector<int>> controlBlock;
Focus focus = { 0, 0, NOTHING };

// 在全局变量中添加
static HWND g_hStatusButton = nullptr;
static HWND g_hStatusText = nullptr;

// ComboBox 句柄
static HWND g_hPatternCombo = nullptr;
#define ID_PATTERN_COMBO 2005

// ------------------------------ 工具函数 ------------------------------

static void Redraw(HWND hwnd)
{
    InvalidateRect(hwnd, nullptr, FALSE);
}

// ------------------------------ 菜单栏 ------------------------------

// ------------------------------ 窗口过程 ------------------------------

static void DoPaint(HWND hwnd) {
    PAINTSTRUCT ps;
    // 1. 获取窗口的 DC（用于最终显示）
    HDC hdc = BeginPaint(hwnd, &ps);
    // 2. 获取窗口客户区的矩形（确定绘制区域）
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);

    // 3. 调用图元管理器的绘制流程：
    //    a. 先将所有图元光栅化到后台缓冲区
    bCreator.Rasterize(hdc, clientRect);

    // 4. 结束绘制，释放资源
    EndPaint(hwnd, &ps);
}

static void OnSize(HWND hwnd) {
    g_primManager.InitBuffer(hwnd); // 初始化图元管理器缓冲区
}

// 鼠标左键操作
static void OnLButtonDown(HWND hwnd, int x, int y) {
    Redraw(hwnd);
}

static void OnMouseMove(HWND hwnd, int x, int y) {
    if (g_tool == Tool::Line && g_drawing) {
        // 更新临时直线终点
        g_primManager.UpdateTempPrimitives(x, y);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::Circle && g_drawing) {
        // 更新临时圆终点
        g_primManager.UpdateTempPrimitives(x, y);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::Arc && g_arcInProgress) {
        switch (g_arcVertices.size())
        {
        case 1:
        {
            // 更新临时圆弧第二个顶点为当前鼠标位置
            g_arcVertices.push_back({ x, y, 1 });
            int r = sqrt(pow((g_arcVertices[0][0] - g_arcVertices[1][0]), 2) + pow((g_arcVertices[0][1] - g_arcVertices[1][1]), 2));
            auto tempCircle = std::make_unique<ellipse>(g_arcVertices[0], r, r, g_arcVertices[1], g_arcVertices[1], g_penColor, g_penWidth, g_penStyle);
            g_primManager.ClearTempPrimitives(); // 清空之前的临时图元
            g_primManager.AddTempPrimitive(std::move(tempCircle));
            g_arcVertices.pop_back();
            Redraw(hwnd);
            break;
        }
        case 2:
        {
            // 更新临时圆弧第三个顶点为当前鼠标位置
            g_arcVertices.push_back({ x, y, 1 });
            int r = sqrt(pow((g_arcVertices[0][0] - g_arcVertices[1][0]), 2) + pow((g_arcVertices[0][1] - g_arcVertices[1][1]), 2));
            auto tempCircle = std::make_unique<ellipse>(g_arcVertices[0], r, r, g_arcVertices[1], g_arcVertices[2], g_penColor, g_penWidth, g_penStyle);
            g_primManager.ClearTempPrimitives(); // 清空之前的临时图元
            g_primManager.AddTempPrimitive(std::move(tempCircle));
            g_arcVertices.pop_back();
            Redraw(hwnd);
            break;
        }
        }
    }
    else if (g_tool == Tool::Polygon && g_polyInProgress) {
        // 更新临时多边形最后一个顶点为当前鼠标位置
        g_polyVertices.back() = { x, y, 1 };
        g_primManager.UpdateTempPrimitives(x, y);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::Bezier && g_bezierInProgress) {
        // 更新临时贝塞尔曲线最后一个顶点为当前鼠标位置
        g_primManager.UpdateTempPrimitives(x, y);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::Rec_ClipWindow && g_clipWindowInProgress) {
        // 更新临时裁剪窗口顶点为当前鼠标位置
        g_clipWindowVertices[1] = { x, g_clipWindowVertices[0][1] }; // 修改第三个顶点
        g_clipWindowVertices[2] = { x, y }; // 修改第三个顶点
        g_clipWindowVertices[3] = { g_clipWindowVertices[0][0], y };
        g_primManager.RebuildClipWindow(g_clipWindowVertices);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::Poly_ClipWindow && g_clipWindowInProgress) {
        // 更新临时裁剪多边形最后一个顶点为当前鼠标位置
        g_clipWindowVertices.back() = { x, y };
        g_primManager.RebuildClipWindow(g_clipWindowVertices);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::BSpline && g_BSplineInProgress) {
        // 更新临时B样条曲线最后一个顶点为当前鼠标位置
        g_primManager.UpdateTempPrimitives(x, y);
        Redraw(hwnd);
    }
    else if (g_tool == Tool::Select && focus.target != NOTHING) {
        switch (focus.target) {
        case MOVE: {
            int dx = x - focus.x;
            int dy = y - focus.y;
            createBlock(
                { focus.minX + dx, focus.minY + dy, focus.maxX + dx, focus.maxY + dy });
            break;
        }
        case ROTATE: {
            createAngle(focus, { x, y });
            break;
        }
        case SCALE_LD: {
            int minX = x;
            int minY = y;
            int maxX = controlBlock[SCALE_RU][0];
            int maxY = controlBlock[SCALE_RU][1];
            createBlock({ minX, minY, maxX, maxY });
            break;
        }
        case SCALE_LU: {
            int minX = x;
            int minY = controlBlock[SCALE_RD][1];
            int maxX = controlBlock[SCALE_RD][0];
            int maxY = y;
            createBlock({ minX, minY, maxX, maxY });
            break;
        }
        case SCALE_RD: {
            int minX = controlBlock[SCALE_LU][0];
            int minY = y;
            int maxX = x;
            int maxY = controlBlock[SCALE_LU][1];
            createBlock({ minX, minY, maxX, maxY });
            break;
        }
        case SCALE_RU: {
            int minX = controlBlock[SCALE_LD][0];
            int minY = controlBlock[SCALE_LD][1];
            int maxX = x;
            int maxY = y;
            createBlock({ minX, minY, maxX, maxY });
            break;
        }
        }
        if (focus.target > SCALE_RU) {
            string type = g_primManager.getType(selectedIndices[0]);
            if (type == "Curve")
            {
                g_primManager.updateSelCP<Curve>(selectedIndices[0],
                    focus.target - SCALE_RU - 1, x, y);
            }
            else if (type == "BSpline") {
                g_primManager.updateSelCP<BSpline>(selectedIndices[0],
                    focus.target - SCALE_RU - 1, x, y);
            }

            updateSelectionBlock();
        }
        Redraw(hwnd);
    }
}

static void OnLButtonUp(HWND hwnd, int x, int y) {
    if (g_tool == Tool::Line && g_drawing) {
        // 提交临时直线为正式图元
        g_primManager.CommitTempPrimitives();
        g_drawing = false;
    }
    else if (g_tool == Tool::Circle && g_drawing) {
        // 提交临时圆为正式图元
        g_primManager.CommitTempPrimitives();
        g_drawing = false;
    }
    else if (g_tool == Tool::Select && focus.target != NOTHING) {
        g_primManager.transSelectedDirect(focus.target, selectedIndices,
            { focus.x, focus.y }, { x, y }, focus);
        updateSelectionBlock();
        focus = { 0, 0, NOTHING };
    }
    ReleaseCapture();
    Redraw(hwnd);
}

static void OnLButtonDblClk(HWND hwnd, int x, int y) {}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam,
    LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        bCreator.Initialize(hwnd);

        // 创建状态切换按钮 (原代码)
        g_hStatusButton = CreateWindowW(
            L"BUTTON", L"下一步 (Enter)",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 10, 120, 30, hwnd, (HMENU)1, g_hInst, nullptr);

        // 创建状态显示文本 (原代码)
        g_hStatusText = CreateWindowW(
            L"STATIC", L"当前状态: 建模阶段",
            WS_CHILD | WS_VISIBLE,
            140, 10, 200, 30, hwnd, nullptr, g_hInst, nullptr);

        // 创建花纹选择下拉框
        // 放在状态文本右侧
        HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        SendMessageW(g_hPatternCombo, WM_SETFONT, (WPARAM)hFont, TRUE);
        g_hPatternCombo = CreateWindowW(
            L"COMBOBOX", L"",
            CBS_DROPDOWNLIST | WS_CHILD | WS_VISIBLE | WS_VSCROLL,
            350, 10, 200, 200, // 高度设置大一点以便展开
            hwnd, (HMENU)ID_PATTERN_COMBO, g_hInst, nullptr);

        // 填充下拉框
        for (int i = 0; i < bCreator.GetPatternCount(); ++i) {
            std::wstring name = bCreator.GetPatternName(i);
            SendMessageW(g_hPatternCombo, CB_ADDSTRING, 0, (LPARAM)name.c_str());
        }
        // 默认选中第一个
        SendMessageW(g_hPatternCombo, CB_SETCURSEL, 0, 0);

        // 确保状态文本句柄传递给 BronzeCreator
        bCreator.SetStatusTextHandle(g_hStatusText);

        // 计时器 ID: 1, 间隔: 16ms (约60fps)
        SetTimer(hwnd, 1, 16, nullptr);

        return 0;
    }
    case WM_SIZE: {
        OnSize(hwnd);
        Redraw(hwnd);
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        // 处理花纹选择改变
        if (id == ID_PATTERN_COMBO && code == CBN_SELCHANGE) {
            int selectedIdx = SendMessageW(g_hPatternCombo, CB_GETCURSEL, 0, 0);
            bCreator.SetPatternIndex(selectedIdx);
            // 将焦点还给主窗口，以便快捷键继续工作
            SetFocus(hwnd);
        }
        else if (id == 1) {
            bCreator.NextStage();

            // 更新状态文本
            std::wstring statusText = L"当前状态: ";
            switch (bCreator.GetCurrentStatus()) {
            case Modeling: statusText += L"制模阶段"; break;
            case Carving: statusText += L"雕刻阶段"; break;
            case Fan_Modeling: statusText += L"制范阶段"; break;
            case Melting: statusText += L"熔化阶段"; break;
            case Casting: statusText += L"铸造阶段"; break;
            case Oxydizing: statusText += L"氧化阶段"; break;
            }
            SetWindowTextW(g_hStatusText, statusText.c_str());
            ShowWindow(g_hPatternCombo, bCreator.GetCurrentStatus() == Carving ? SW_SHOW : SW_HIDE);
            Redraw(hwnd);
        }
        else if (id >= ID_MENU_SCALE && id <= ID_MENU_SPLICE) {
            createNewWndDlg(hwnd, id);
        }
        else if (id == ID_MENU_DELETE)
        {
            g_primManager.DeleteSelected(selectedIndices);
            selectedIndices.clear();
        }
        else if (id >= ID_MENU_SCALE && id <= ID_MENU_SPLICE) {
            createNewWndDlg(hwnd, id);
        }
        Redraw(hwnd);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        bCreator.OnMouseDown(lParam);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        if (bCreator.OnMouseMove(lParam))
        {
            // 只更新预览，不提交
            Redraw(hwnd);
        }
        return 0;
    }
    case WM_LBUTTONUP:
    {
        bCreator.OnMouseUp();
        Redraw(hwnd);
        return 0;
    }
    case WM_KEYDOWN: {
        bCreator.OnKeyDown(wParam);

        // 添加状态文本更新
        std::wstring statusText = L"当前状态: ";
        switch (bCreator.GetCurrentStatus()) {
        case Modeling: statusText += L"制模阶段"; break;
        case Carving: statusText += L"雕刻阶段"; break;
        case Fan_Modeling: statusText += L"制范阶段"; break;
        case Melting: statusText += L"熔化阶段"; break;
        case Casting: statusText += L"铸造阶段"; break;
        case Oxydizing: statusText += L"氧化阶段"; break;
        }
        SetWindowTextW(g_hStatusText, statusText.c_str());

        Redraw(hwnd);
        return 0;
    }
    case WM_KEYUP: {
        bCreator.OnKeyUp(wParam);
        Redraw(hwnd);
        return 0;
    }
    case WM_RBUTTONUP: {
        return 0;
    }
    case WM_LBUTTONDBLCLK:
        OnLButtonDblClk(hwnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;
    case WM_PAINT:
        DoPaint(hwnd);
        return 0;
    case WM_USER + USER_CHILD_CLOSE: {
        Redraw(hwnd);
        break;
    }
    case WM_TIMER: {
        if (wParam == 1) { // 检查定时器ID
            // 调用 bCreator 的每帧更新
            if (bCreator.OnTimer()) {
                Redraw(hwnd); // 如果有动画更新，重绘窗口
            }
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}


int APIENTRY wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    // 初始化公共控件
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_BAR_CLASSES;

    // 注册窗口类
    g_hInst = hInst;
    const wchar_t* cls = L"Win32DrawDemo";
    WNDCLASSEXW wc{ sizeof(WNDCLASSEX) };
    wc.hInstance = hInst;
    wc.lpfnWndProc = WndProc;
    wc.lpszClassName = cls;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassExW(&wc);
    HMENU hMenu = LoadMenu(hInst, MAKEINTRESOURCE(IDC_DRAW));

    g_hMain = CreateWindowExW(
        WS_EX_COMPOSITED, cls, L"青铜器制作演示——范铸法",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 900,
        nullptr, hMenu, hInst, nullptr);
    ShowWindow(g_hMain, nCmdShow);
    UpdateWindow(g_hMain);

    // 主循环
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}