# Property Type Navigator

[English](README.md)

Unreal Editor の Details パネルの行から、その行が持つ型の定義へ飛べるようにするプラグインです。BP なら Content Browser で選択し、C++ なら IDE でソースを開きます。Instanced のオブジェクト、`FInstancedStruct` / `TInstancedStruct<T>`、クラスの参照に対応しています。

![ジャンプのボタンを枠で示した Details パネル](Plugins/PropertyTypeNavigator/Docs/Images/ja/details.png)

*枠で囲んだものが、このプラグインが足すボタンです（枠は説明用で、実際には出ません）。*

このリポジトリには、プラグイン本体と、試すための小さなサンプルプロジェクトが入っています。

| フォルダ | 中身 |
|---|---|
| [Plugins/PropertyTypeNavigator](Plugins/PropertyTypeNavigator) | プラグイン本体。機能・設定・制限は [README](Plugins/PropertyTypeNavigator/README_ja.md) を参照 |
| `Source/PTNSample` | サンプルの C++ クラス（行動・効果・データアセット） |
| `Content/PTNSample` | サンプルのアセット（BP の行動、BP のアクター、ユーザー定義構造体、それらを使うデータアセット） |
| `Scripts/create_sample_assets.py` | サンプルのアセットを作り直すスクリプト |

## 必要なもの

- Unreal Engine 5.8
- Windows と、C++ をビルドする Visual Studio などの IDE

## サンプルを試す

1. `PTNSample.uproject` を右クリックして **Generate Visual Studio project files** を選び、`PTNSampleEditor` をビルドします。`.uproject` を開いてエディタにビルドさせても構いません。
2. **Content/PTNSample/DA_PTNSample** を開きます。
3. 各行の小さなボタンを押すか、行を右クリックして **Go to Definition of ...** を選びます。

### 1 Instanced Objects

![Instanced Object の行。ボタンはクラス選択の真横に出る](Plugins/PropertyTypeNavigator/Docs/Images/ja/instanced-objects.png)

- `Main Action` は BP の行動で、ボタンで `BP_SampleAction_Custom` が Content Browser で選ばれます
- `Actions` の要素は C++ のクラスで、ボタンで IDE にソースが開きます
- `Declared as Object` は `UObject` として宣言した行の例です

`Main Action` のボタンを押した後:

![Content Browser で BP_SampleAction_Custom が選ばれた状態](Plugins/PropertyTypeNavigator/Docs/Images/ja/content-browser.png)

### 2 Instanced Structs

![Instanced Struct の行。ボタンは行の右端に出る](Plugins/PropertyTypeNavigator/Docs/Images/ja/instanced-structs.png)

`Any Struct` はユーザー定義構造体のアセット、`Effect` と `Effects` は C++ の構造体です。

### 3 Class References

![クラス参照の行。ボタンは行の右端に出る](Plugins/PropertyTypeNavigator/Docs/Images/ja/class-references.png)

`Action Class` と `Actor Class` は BP のクラスを参照しています。

### EditDefaultsOnly のプロパティを隠す

サンプルのクラスには `EditDefaultsOnly` の **Designer Note** があり、`Config/DefaultEditor.ini` の指定で Instanced の行の中では隠しています。その行を消すか、**プロジェクト設定 > Plugins > Property Type Navigator** を変えると、違いが分かります。

| 隠したとき（このサンプルの設定） | 隠さないとき（指定の行を消した場合） |
|---|---|
| ![Designer Note が出ない Main Action](Plugins/PropertyTypeNavigator/Docs/Images/ja/defaults-only-hidden.png) | ![Designer Note が出る Main Action](Plugins/PropertyTypeNavigator/Docs/Images/ja/defaults-only-shown.png) |

## サンプルのアセットを作り直す

```
UnrealEditor-Cmd.exe <絶対パス>\PTNSample.uproject -run=pythonscript -script=<絶対パス>\Scripts\create_sample_assets.py -EnablePlugins=PythonScriptPlugin -unattended -nop4 -nosplash
```

## 自分のプロジェクトで使う

`Plugins/PropertyTypeNavigator` を、プロジェクトの `Plugins` フォルダへコピーします。詳しくはプラグインの [README](Plugins/PropertyTypeNavigator/README_ja.md) を参照してください。

## ライセンス

[MIT](LICENSE)
