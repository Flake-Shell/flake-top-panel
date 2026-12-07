# D-Bus Control
The program is accepting D-Bus calls for changing material colors. The D-Bus inteface tooks the configuration strings,
and writes it into the config, so they lasts.

## D-Bus Address
- **Session bus address**: `cc.charofstring.FlakeTopPanel`.
- **Object path**: `/cc/charofstring/FlakeTopPanel/Theme`.
- **Interface**: `cc.charofstring.FlakeTopPanel.Theme`.

## Member & Signatures
| Member | Signature | Payload |
| --- | --- | --- |
| `SetAccentColor` | `s` | `#rrggbb` or a color name, or empty `""` for the system accent |
| `SetMode` | `s` | `dark`, `light` or `auto` |
| `SetSchemeType` | `s` | one of `ListSchemeTypes`: `tonal-spot`, `content`, `vibrant`, `expressive`, `fidelity`, `fruit-salad`, `monochrome`, `neutral`, `rainbow` |
| `SetTheme` | `sss` | color, mode and type at once |
| `Reset` | | system accent, `dark`, `tonal-spot` |
| `GetColors` | `→ a{ss}` | every color in use, `m3primary` → `#rrggbb` |
| `ListSchemeTypes` | `→ as` | N/A |
| `AccentColor`, `Mode`, `SchemeType`, `Seed`, `Dark` | properties | Read only: `Seed` is the color in use. They emit `PropertiesChanged` |
| `Changed` | signal | The palette was regenerated |

Bad arguments get an `org.freedesktop.DBus.Error.InvalidArgs` reply.

## Example
```sh
$ busctl --user call cc.charofstring.FlakeTopPanel /cc/charofstring/FlakeTopPanel/Theme \
    cc.charofstring.FlakeTopPanel.Theme SetTheme sss "#2196F3" dark vibrant
```