# Property Type Navigator

[日本語](README_ja.md)

Jump from a row in the Unreal Editor Details panel to the definition of the type it holds.

When a project relies on instanced objects and `FInstancedStruct`, the Details panel shows *which* type is set but gives you no quick way to open it. This plugin adds a small button to those rows.

![Details panel with the jump buttons outlined](Docs/Images/en/details.png)

*The outlined buttons are the ones this plugin adds. The outlines are only for this picture.*

- The type is a **Blueprint** or a user-defined struct: the asset is selected in the Content Browser.
- The type is **C++**: the source opens in your IDE.

For example, the button of `Main Action` above selects its Blueprint:

![Blueprint selected in the Content Browser](Docs/Images/en/content-browser.png)

## Supported properties

- Instanced objects, `UPROPERTY(Instanced)`, including array elements
- `FInstancedStruct` / `TInstancedStruct<T>`
- `TSubclassOf<T>` / `TSoftClassPtr<T>`

The button is at the right end of the row, to the left of Reset to Default.

When there is something to jump to, the right-click menu of the row also has a **Go to Definition of ...** entry.

![Right-click menu of a class reference row](Docs/Images/en/context-menu.png)

The button is hidden when the value is None, or when several objects are selected and their types differ. Unloaded Blueprints are never loaded just to show a button. C++ types get a button only when their source can be opened from the editor.

## Requirements

- Unreal Engine 5.8 (the only version tested)
- Windows editor (Win64). The plugin is editor-only and adds nothing to packaged builds.

## Installation

1. Copy this folder to `<YourProject>/Plugins/PropertyTypeNavigator`.
2. Build the project and start the editor. The plugin is enabled by default, so you do not need to edit the `.uproject` file.

## Settings

**Editor Preferences > Plugins > Property Type Navigator** (per user)

![Editor Preferences](Docs/Images/en/editor-preferences.png)

| Setting | Default | Description |
|---|---|---|
| Show Inline Button | Off | Show the button of instanced objects next to the class picker instead of at the right end of the row. |
| Show Row Button | On | Button at the right end of the row. |
| Show Context Menu | On | Entry in the right-click menu. |
| Include Class References | On | Also support `TSubclassOf` and `TSoftClassPtr`. |
| Auto Widen Right Column | On | Widen the right column so that the row button is visible. Turning this off does not narrow panels that are already widened; reopen them. |

**Project Settings > Plugins > Property Type Navigator** (shared, saved to `DefaultEditor.ini`)

![Project Settings](Docs/Images/en/project-settings.png)

| Setting | Default | Description |
|---|---|---|
| Packages Whose Defaults-Only Children Are Hidden | Empty | Inside instanced object rows, hide the `EditDefaultsOnly` children declared by classes in these packages, for example `/Script/MyModule`. |

In this example, `Designer Note` is an `EditDefaultsOnly` property of a class in `/Script/PTNSample`:

| Package not listed | Package listed |
|---|---|
| ![Designer Note is shown](Docs/Images/en/defaults-only-shown.png) | ![Designer Note is hidden](Docs/Images/en/defaults-only-hidden.png) |

Notes on the project setting:

- Variables added in Blueprint subclasses of those classes are hidden too, unless they are Instance Editable.
- The children are also hidden when you edit class defaults or data assets. Edit them in the defaults of the class that declares them.

Details panels that are already open follow a change of settings. Other views of the same properties, such as struct editors, follow when you reopen them, and so do changes made with Reset to Defaults.

## Limitations

- If another plugin or your project registers its own property type customization for a class, that customization is used. The button stays at the right end of the row even with Show Inline Button on, and the project setting has no effect on those rows.
- Rows that replace the Reset to Default area with custom content cannot show the row button. The right-click menu still works.
- While the right column is still at its default width, the button comes after Reset to Default and may be cut off.
- In modal windows, the right column is not widened automatically. Drag the column border or use the right-click menu.

## Tests

The automated tests are under `PropertyTypeNavigator.` in the Session Frontend. Five of the seven tests need a real window and are left out when you run with `-NullRHI`.

## More information

[Docs/Implementation.md](Docs/Implementation.md) explains how the plugin works (Japanese).

## License

MIT. See [LICENSE](../../LICENSE) in the repository root: https://github.com/pafuhana1213/PropertyTypeNavigator
