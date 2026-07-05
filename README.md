# Reference Image Scaler

An Unreal Engine 5 editor plugin for level designers.

Mark two points on a reference image, enter the real-world distance between them, and the plugin automatically scales a reference plane actor to match — making it easy to use floor plans or concept art as accurate scale references during blockout.

![UE Version](https://img.shields.io/badge/UE-5.4-blue) ![Language](https://img.shields.io/badge/language-C%2B%2B-orange)

---

## Features

- Import any Texture2D from the Content Browser as a reference image
- Click to place two measurement points (A and B) on the image
- Drag points freely to adjust their position
- Optional axis lock: keep both points on the same horizontal or vertical line
- Enter the real-world length of the A→B segment in centimeters
- Live preview of the required scale and resulting plane dimensions
- One-click **Apply** scales the selected Actor to match — with full **Ctrl+Z undo** support
- Correctly handles non-square images (applies different X/Y scale to preserve aspect ratio)

---

## Requirements

- Unreal Engine 5.4
- A C++ project (or a Blueprint project with C++ support added)
- Visual Studio 2022 with the "Game development with C++" workload

---

## Installation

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
5. In the UE Editor: **Edit → Plugins** → search for `Reference Image Scaler` → enable it → restart the editor

---

## Usage

Open the tool from the editor menu: **Tools → Reference Image Scaler...**

| Step | Action |
|------|--------|
| 1 | Select a Texture2D in the Content Browser, click **Import Selected Texture** |
| 2 | Left-click the image to place point **A**, then point **B** |
| 3 | Drag either point to adjust its position |
| 4 | *(Optional)* Enable axis lock to constrain points to the same horizontal or vertical line |
| 5 | Enter the real-world length of the A→B segment in the **Target Real-World Length** field (in cm) |
| 6 | Drag a **Plane** mesh (`/Engine/BasicShapes/Plane`) into the viewport and select it |
| 7 | Click **Apply to Selected Actor** |

> **Note:** The tool is designed for the basic Plane mesh (`/Engine/BasicShapes/Plane`), which is 100×100 cm at scale (1, 1, 1). Right-click the image or click **Reset Points** to start over.

---

## Unit Reference

UE uses **centimeters** as its default unit.

| Real-world distance | Input value |
|--------------------|-------------|
| 1 m | 100 |
| 5 m | 500 |
| 10 m | 1000 |

---

## License

MIT License — free to use, modify, and distribute.
