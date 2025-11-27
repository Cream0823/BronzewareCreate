#pragma once
#include <windows.h>
#include "PrimitiveManager.h"
#include "BronzeWare.h"
#include "pattern.h"

// 状态枚举
enum Stats {
	Modeling,      // 建模阶段
	Carving,       // 纹饰阶段 (或雕刻阶段)
	Fan_Modeling,  // 外范建模阶段
	Melting,       // 熔化阶段
	Casting,       // 浇铸阶段
	Oxydizing      // 氧化阶段
};

const int initial_x = 0;
const int initial_y = 0;



// 在类定义前添加花纹定义结构（或者放在类私有域中）
struct PatternDef {
	std::wstring name;
	std::vector<std::vector<std::vector<int>>> shapes; // 支持多组B样条控制点
};

// 浇铸动画子状态
enum CastingState {
	CAST_IDLE,      // 等待点击
	CAST_POURING,   // 桶旋转中
	CAST_FILLING,   // 液体上升中
	CAST_FULL,      // 淹没完成，变色
	CAST_COOLING,   // 冷却（液体消失）
	CAST_DONE       // 完成
};

class BronzewareCreator {
private:
	PrimitiveManager primManager;
	std::vector<Bronzeware> bronzewares;
	int selectedBronzeware = 0;
	Stats stat;


	// 建模阶段
	std::vector<ellipse> controlPoints;
	std::vector<std::pair<int, int>> controlPointLimits;
	int selectedPoint = -1;

	// 纹饰阶段,
	std::vector<std::unique_ptr<BSpline>> currentPatternGroup;
	bool isPlacingPatternGroup = false;

	// 花纹样式管理
	std::vector<PatternDef> availablePatterns;
	int currentPatternIndex = 0;
	void InitPatterns();

	// 外范建模阶段
	int selectedFan = -1; // -1:None, 0:Left, 1:Right
	std::vector<std::vector<int>> leftFanShape;   // 左外范的多边形点集
	std::vector<std::vector<int>> rightFanShape;  // 右外范的多边形点集
	bool isLeftFanMolded = false;                 // 左外范是否已成型
	bool isRightFanMolded = false;                // 右外范是否已成型

	// 外范辅助函数
	void MoldFanToModel(bool isLeft);             // 执行制范逻辑
	bool IsPointInPolygon(const std::vector<std::vector<int>>& poly, int x, int y);

	// 制范动画控制
	bool isLeftAnimating = false;
	bool isRightAnimating = false;
	int animDistLeft = 0;
	int animDistRight = 0;
	const int ANIM_SPEED = 1;      // 动画速度（每帧像素）
	const int ANIM_TARGET = 5;   // 目标移动距离

	// 浇铸阶段变量
	CastingState castState = CAST_IDLE;
	std::vector<std::vector<int>> bucketShape; // 桶的形状
	std::vector<int> bucketPivot;              // 桶的旋转中心
	float bucketAngle = 0.0f;                  // 桶当前角度
	int liquidLevel = 0;                       // 液体高度
	int maxLiquidLevel = 0;                    // 液体最大高度（覆盖模型）
	int liquidBaseY = 0;                       // 液体底部Y坐标
	int liquidWidth = 200;                     // 液体宽度
	int liquidCenterX = 0;                     // 液体中心X
	int isPoured = 0;                        // 是否已浇铸完成

	// 进出场动画控制
	bool isFanEntering = false;   // 是否正在进场（制范阶段）
	bool isFanLeaving = false;    // 是否正在离场（氧化阶段）
	int fanAnimDistCounter = 0;   // 动画距离计数器
	const int FAN_ANIM_SPEED = 15;    // 动画速度
	const int FAN_ANIM_TOTAL = 450;   // 进出场总距离（从屏幕外移入）

	// 氧化动画控制
	bool isOxidizingAnimating = false;
	int oxidationProgress = 0;
	const int OXIDATION_DURATION = 60; // 动画持续约 2.5 秒 (60fps)

	HWND hStatusText = nullptr;

	void InitControlPointsForCurrentStat();
	void UpdateControlPointLimits();

	bool isPatternInsideContour(const BSpline& pattern) const;
	bool isPatternGroupInsideContour(const std::vector<std::unique_ptr<BSpline>>& patternGroup) const;
	void FixCurrentPatternGroup();

	void SetStatusDirect(Stats newStat);

public:
	void Initialize(HWND hwnd);
	void UpdateModel();
	void Rasterize(HDC hdc, const RECT& destRect);

	// 交互操作
	void OnMouseDown(LPARAM lParam);
	bool OnMouseMove(LPARAM lParam);
	void OnMouseUp();
	void OnKeyDown(WPARAM wParam);
	void OnKeyUp(WPARAM wParam);

	void NextStage();
	Stats GetCurrentStatus() const { return stat; }

	void SetStatusTextHandle(HWND hText) { hStatusText = hText; }
	void UpdateUIStatus(HWND hStatusText);

	void SetPatternIndex(int index);
	int GetPatternCount() const { return (int)availablePatterns.size(); }
	std::wstring GetPatternName(int index) const;

	// 定时器
	bool OnTimer(); // 定时器处理函数，返回 true 表示需要重绘
};