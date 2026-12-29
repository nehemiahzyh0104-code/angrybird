# 界面端开发与联调

先看 [GameWorldPort.hpp](GameWorldPort.hpp) 查游戏逻辑提供的接口，再看 [GameInterface.hpp](GameInterface.hpp) 找要实现的函数。界面函数收到的 `world` 可以直接调用这些接口。

| 文件 | 负责内容 | 待完成 |
|---|---|---|
| [GameInput.cpp](../../src/GameInterface/GameInput.cpp) | 输入和事件分发 | 选关、结算按钮、拖拽、发射速度 |
| [GameCamera.cpp](../../src/GameInterface/GameCamera.cpp) | 镜头 | 飞行跟随、换鸟后回到弹弓 |
| [GameView.cpp](../../src/GameInterface/GameView.cpp) | 绘制 | 皮筋、轨迹、分数、选关和结算画面 |

界面端在 `GameInterface.hpp` 加界面状态，在上表三个文件实现行为。逻辑端维护 `GameWorld`、`GameObject` 和构建规则。改共享接口前先同步签名，声明与实现一起改。

## 每帧执行顺序

1. **键盘 → 镜头 → 鼠标**。F1–F4 和 R 已接入。菜单处理了点击就返回 `true`，避免同一次点击又触发发射或技能。
2. **拖拽与发射**。按钮用 `GetMousePosition()` 的 1024 × 600 画布坐标。拖鸟用 `GetMouseWorldPosition()`，限制拉伸后调用 `MoveReadyBird(position)`。松手向拉伸反方向调用 `LaunchBird(velocity)`。位置用世界像素，速度用米/秒，20 像素等于 1 米，Y 轴向下。
3. **物理与结算**由逻辑端推进。跟随时用 `world.CurrentBird().lock()` 并判空，强引用只留在当前函数。选关用 `AvailableLevels()` 中的 ID，如 `1-01`。选关和重开请求在下一次更新开头生效。
4. **绘制**只读状态。皮筋和轨迹在镜头内绘制，分数和结算在 `EndMode2D()` 后绘制。`RemainingBirds()` 统计未发射的鸟，含待发鸟。

操作返回 `ActionResult`。成功时可直接当作 `true`，失败时读取具体原因。

```cpp
const auto result = world.LaunchBird(velocity);
if (!result)
    std::cerr << result.error << '\n';
```

## 提交前

函数名用完整英文单词和大驼峰，每个函数做一件事，不新增代码注释。两人分别审查并提交自己的文件，跳过构建产物。在仓库根目录执行以下检查，格式工具使用 18.1.8。

```sh
clang-format -style=file --dry-run --Werror include/GameInterface/*.hpp src/GameInterface/*.cpp
make -j4
make run RUN_ARGS="--level 1-01"
```

手测时先缩放、平移、调整窗口，再拖鸟。用 F4 换黄鸟，验证飞行中只能加速一次。用 F2、F3 辅助检查胜负，最后按 R 确认分数、鸟队列和拖拽状态重置。
