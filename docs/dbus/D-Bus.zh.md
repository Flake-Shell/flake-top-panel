# D-Bus控制
本程序接受D-Bus调用以传入颜色。D-Bus接口获取配置信息后，将持久化至配置文件

## D-Bus地址
- **会话总线**: `cc.charofstring.FlakeTopPanel`.
- **对象**: `/cc/charofstring/FlakeTopPanel/Theme`.
- **接口**: `cc.charofstring.FlakeTopPanel.Theme`.

## 成员与签名
| 成员 | 签名 | 注释 |
| --- | --- | --- |
| `SetAccentColor` | `s` | `#rrggbb` 或颜色名；空字符串`""` 表示跟随系统强调色 |
| `SetMode` | `s` | `dark`、`light` 或 `auto` |
| `SetSchemeType` | `s` | `ListSchemeTypes` 之一：`tonal-spot`、`content`、`vibrant`、`expressive`、`fidelity`、`fruit-salad`、`monochrome`、`neutral`、`rainbow` |
| `SetTheme` | `sss` | 一次设置颜色、模式和类型 |
| `Reset` | | 恢复为系统强调色、`dark`、`tonal-spot` |
| `GetColors` | `→ a{ss}` | 当前全部颜色，如 `m3primary` → `#rrggbb` |
| `ListSchemeTypes` | `→ as` | N/A |
| `AccentColor`、`Mode`、`SchemeType`、`Seed`、`Dark` | 属性 | 只读；`Seed` 为实际使用的种子色。变化时发出 `PropertiesChanged` |
| `Changed` | 信号 | 配色已重新生成 |

无效参数将获得`org.freedesktop.DBus.Error.InvalidArgs`回应。

## 使用示例
```sh
$ busctl --user call cc.charofstring.FlakeTopPanel /cc/charofstring/FlakeTopPanel/Theme \
    cc.charofstring.FlakeTopPanel.Theme SetTheme sss "#2196F3" dark vibrant
```