# Property Type Navigator

[日本語](README_ja.md)

An Unreal Editor plugin that lets you jump from a row in the Details panel to the definition of the type it holds: Blueprints in the Content Browser, C++ in your IDE. It supports instanced objects, `FInstancedStruct` / `TInstancedStruct<T>`, and class references.

![Details panel with the jump buttons outlined](Plugins/PropertyTypeNavigator/Docs/Images/en/details.png)

*The outlined buttons are the ones this plugin adds. The outlines are only for this picture.*

This repository contains the plugin and a small sample project to try it.

| Folder | Contents |
|---|---|
| [Plugins/PropertyTypeNavigator](Plugins/PropertyTypeNavigator) | The plugin. See its [README](Plugins/PropertyTypeNavigator/README.md) for features, settings and limitations. |
| `Source/PTNSample` | Sample C++ classes (actions, effects and a data asset). |
| `Content/PTNSample` | Sample assets: a Blueprint action, a Blueprint actor, a user-defined struct and a data asset that uses them. |
| `Scripts/create_sample_assets.py` | Recreates the sample assets. |

## Requirements

- Unreal Engine 5.8
- Windows and Visual Studio (or another IDE) to build the C++ code

## Try the sample

1. Right-click `PTNSample.uproject` and choose **Generate Visual Studio project files**, then build the `PTNSampleEditor` target. You can also open the `.uproject` and let the editor build it.
2. Open **Content/PTNSample/DA_PTNSample**.
3. Use the small button on each row, or right-click a row and choose **Go to Definition of ...**.

### 1 Instanced Objects

![Instanced object rows, with the button next to the class picker](Plugins/PropertyTypeNavigator/Docs/Images/en/instanced-objects.png)

- `Main Action` holds a Blueprint action: the button selects `BP_SampleAction_Custom` in the Content Browser.
- The entries of `Actions` are C++ classes: the button opens the source in your IDE.
- `Declared as Object` shows a property declared as `UObject`.

After pressing the button of `Main Action`:

![BP_SampleAction_Custom selected in the Content Browser](Plugins/PropertyTypeNavigator/Docs/Images/en/content-browser.png)

### 2 Instanced Structs

![Instanced struct rows, with the button at the right end](Plugins/PropertyTypeNavigator/Docs/Images/en/instanced-structs.png)

`Any Struct` holds a user-defined struct asset. `Effect` and `Effects` hold C++ structs.

### 3 Class References

![Class reference rows, with the button at the right end](Plugins/PropertyTypeNavigator/Docs/Images/en/class-references.png)

`Action Class` and `Actor Class` refer to Blueprint classes.

### Hiding EditDefaultsOnly properties

The sample classes have a **Designer Note** property marked `EditDefaultsOnly`. `Config/DefaultEditor.ini` tells the plugin to hide it inside instanced object rows. Remove that line, or change **Project Settings > Plugins > Property Type Navigator**, to see the difference.

| Hidden (as in this sample) | Shown (the line removed) |
|---|---|
| ![Main Action without Designer Note](Plugins/PropertyTypeNavigator/Docs/Images/en/defaults-only-hidden.png) | ![Main Action with Designer Note](Plugins/PropertyTypeNavigator/Docs/Images/en/defaults-only-shown.png) |

## Recreating the sample assets

```
UnrealEditor-Cmd.exe <full path>\PTNSample.uproject -run=pythonscript -script=<full path>\Scripts\create_sample_assets.py -EnablePlugins=PythonScriptPlugin -unattended -nop4 -nosplash
```

## Use the plugin in your project

Copy `Plugins/PropertyTypeNavigator` to the `Plugins` folder of your project. See the plugin's [README](Plugins/PropertyTypeNavigator/README.md).

## License

[MIT](LICENSE)
