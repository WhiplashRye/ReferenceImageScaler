# Reference Image Scaler

<div align="center">

**[English](#english) | [中文](#中文)**

![UE Version](https://img.shields.io/badge/Unreal%20Engine-5.3--5.7-blue?logo=unrealengine) ![Language](https://img.shields.io/badge/C%2B%2B-Editor%20Plugin-orange)

</div>

---

<a name="english"></a>

## English

An Unreal Engine 5 editor plugin for level designers. Mark two points on a reference image, enter the real-world distance between them, and the plugin automatically scales a reference plane actor to match — making it easy to use floor plans or concept art as accurate scale references during blockout.

### Features

- Import any Texture2D from the Content Browser as a reference image
- Click to place two measurement points (A and B) on the image
- Drag points freely to adjust their position
- Optional axis lock: keep both points on the same horizontal or vertical line
- Enter the real-world length of the A→B segment in centimeters
- Live preview of the required scale and resulting plane dimensions
- One-click **Apply** scales the selected Actor — with full **Ctrl+Z undo** support
- Correctly handles non-square images (applies different X/Y scale to preserve aspect ratio)

### Requirements

- Unreal Engine 5.3 – 5.7 (tested on all versions)
- A C++ project (or a Blueprint project with C++ support added)
- Visual Studio 2022 with the "Game development with C++" workload

### Installation

1. Download or clone this repository
2. Copy the `ReferenceImageScaler` folder into your project's `Plugins/` directory:
   ```
   YourProject/
   └── Plugins/
       └── ReferenceImageScaler/
           ├── ReferenceImageScaler.uplugin
           └── Source/
   ```
3. Right-click your `.uproject` file → **Generate Visual Studio project files**
4. Open the solution in Visual Studio and build (Ctrl+F5)
5. In the UE Editor: **Edit → Plugins** → search for `Reference Image Scaler` → enable → restart

### Usage

Open from the editor menu: **Tools → Reference Image Scaler...**

| Step | Action |
|------|--------|
| 1 | Select a Texture2D in the Content Browser → click **Import Selected Texture** |
| 2 | Left-click the image to place point **A**, then point **B** |
| 3 | Drag either point to fine-tune its position |
| 4 | *(Optional)* Enable axis lock to constrain both points to the same row or column |
| 5 | Enter the real-world length of A→B in the **Target Real-World Length** field (cm) |
| 6 | Drag a **Plane** mesh (`/Engine/BasicShapes/Plane`) into the viewport and select it |
| 7 | Click **Apply to Selected Actor** |

> The tool is designed for the basic Plane mesh (`/Engine/BasicShapes/Plane`), which is 100×100 cm at scale (1,1,1).  
> Right-click the image or click **Reset Points** to clear the current measurement.

### Unit Reference

UE uses **centimeters** as its default unit.

| Real-world distance | Input value (cm) |
|--------------------|-----------------|
| 1 m | 100 |
| 5 m | 500 |
| 10 m | 1000 |
| 1.8 m (person height) | 180 |

### License

MIT License — free to use, modify, and distribute.

---

<a name="中文"></a>

## 中文

一个面向关卡策划的 Unreal Engine 5 编辑器插件。在参考图上标记两个测量点，输入两点之间的真实距离，插件会自动将场景中的参考平面缩放到对应尺寸，方便直接以平面图或概念图为参照搭建白盒。

### 功能特性

- 从内容浏览器导入任意 Texture2D 作为参考图
- 在图片上左键点击依次放置 A、B 两个测量点
- 支持自由拖拽调整点的位置
- 可选轴向锁定：将两点约束在同一水平线或垂直线上
- 输入 A→B 线段的真实长度（单位：厘米）
- 实时预览所需缩放倍数与平面实际尺寸
- 一键 **Apply** 缩放所选 Actor，支持 **Ctrl+Z 撤销**
- 正确处理非正方形图片（分别计算 X/Y 轴缩放，保持图片原始比例）

### 环境要求

- Unreal Engine 5.3 – 5.7（所有版本均已测试）
- C++ 项目（或已添加 C++ 支持的蓝图项目）
- Visual Studio 2022，需安装"使用 C++ 的游戏开发"工作负载

### 安装方法

1. 下载或克隆本仓库
2. 将 `ReferenceImageScaler` 文件夹复制到你的项目 `Plugins/` 目录下：
   ```
   你的项目/
   └── Plugins/
       └── ReferenceImageScaler/
           ├── ReferenceImageScaler.uplugin
           └── Source/
   ```
3. 右键点击 `.uproject` 文件 → **Generate Visual Studio project files**
4. 用 Visual Studio 打开解决方案并编译（Ctrl+F5）
5. 在 UE 编辑器中：**Edit → Plugins** → 搜索 `Reference Image Scaler` → 勾选启用 → 重启编辑器

### 使用流程

在编辑器菜单中打开工具：**Tools → Reference Image Scaler...**

| 步骤 | 操作 |
|------|------|
| 1 | 在内容浏览器中选中参考图 Texture2D → 点击 **Import Selected Texture** |
| 2 | 在左侧图片上左键依次放置 **A**、**B** 两点 |
| 3 | 拖拽任意点调整位置 |
| 4 | （可选）勾选轴向锁定，将两点约束在同一水平或垂直线上 |
| 5 | 在 **Target Real-World Length** 输入框中填入 A→B 线段的真实长度（单位：cm） |
| 6 | 在视口中拖入 **Plane** 网格（`/Engine/BasicShapes/Plane`）并选中它 |
| 7 | 点击 **Apply to Selected Actor** |

> 本工具以基础 Plane 网格（`/Engine/BasicShapes/Plane`，Scale=1 时为 100×100 cm）为标准设计。  
> 在图片上右键单击或点击 **Reset Points** 可清除当前测量点。

### 单位参考

UE 默认使用**厘米（cm）**作为长度单位。

| 真实长度 | 输入值（cm） |
|---------|------------|
| 1 m | 100 |
| 5 m | 500 |
| 10 m | 1000 |
| 1.8 m（人物身高） | 180 |

### 开源协议

MIT License — 可自由使用、修改与分发。
