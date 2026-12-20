# Property Type Navigator

[English](README.md)

Unreal Editor の Details パネルの行から、そこに入っている型の定義へ飛ぶエディタ拡張です。

Instanced Object や `FInstancedStruct` を多用すると、「どの型が入っているか」は Details で分かっても、その型を開くには Content Browser や IDE で探すことになります。このプラグインは、そうした行に小さなボタンを足します。

![ジャンプのボタンを枠で示した Details パネル](Docs/Images/ja/details.png)

*枠で囲んだものが、このプラグインが足すボタンです（枠は説明用で、実際には出ません）。*

- 型が **Blueprint** かユーザー定義構造体: Content Browser でアセットを選択します
- 型が **C++**: IDE でソースを開きます

たとえば、上の `Main Action` のボタンを押すと、その Blueprint が選ばれます。

![Content Browser で Blueprint が選ばれた状態](Docs/Images/ja/content-browser.png)

## 対象のプロパティ

- Instanced Object（`UPROPERTY(Instanced)`、配列の要素を含む）
- `FInstancedStruct` / `TInstancedStruct<T>`
- `TSubclassOf<T>` / `TSoftClassPtr<T>`

ボタンは行の右端、「既定値に戻す」の左隣に出ます。

ジャンプ先があるときは、行の右クリックメニューにも「〜 の定義へジャンプ」が出ます。

![クラス参照の行の右クリックメニュー](Docs/Images/ja/context-menu.png)

値が None のときと、複数選択で型がそろっていないときは、ボタンは出ません。ボタンを出すためだけに、未ロードの Blueprint をロードすることはありません。C++ の型にボタンが出るのは、エディタからソースを開けるときだけです。

## 動作環境

- Unreal Engine 5.8（確認したのはこの版だけです）
- Windows のエディタ（Win64）。エディタ専用で、パッケージには何も入りません

## 導入

1. このフォルダを `<プロジェクト>/Plugins/PropertyTypeNavigator` に置きます
2. プロジェクトをビルドしてエディタを起動します。既定で有効なので、`.uproject` の変更は要りません

## 設定

**エディタの環境設定 > プラグイン > Property Type Navigator**（個人ごと）

![エディタの環境設定](Docs/Images/ja/editor-preferences.png)

| 項目 | 既定 | 内容 |
|---|---|---|
| 真横のボタンを表示 | オフ | Instanced Object のボタンを、行の右端ではなくクラス選択の真横に出します |
| 右端のボタンを表示 | オン | 行の右端のボタン |
| 右クリックメニューに表示 | オン | 右クリックメニューの項目 |
| クラス参照も対象にする | オン | `TSubclassOf` と `TSoftClassPtr` も対象にします |
| 右カラムを自動で広げる | オン | 右端のボタンが見えるように右カラムを広げます。オフにしても、広げ済みの画面は開き直すまで戻りません |

**プロジェクト設定 > プラグイン > Property Type Navigator**（全員で共有。`DefaultEditor.ini` に保存）

![プロジェクト設定](Docs/Images/ja/project-settings.png)

| 項目 | 既定 | 内容 |
|---|---|---|
| EditDefaultsOnly の子を隠すパッケージ | 空 | Instanced Object の行の中で、ここに書いたパッケージ（例: `/Script/MyModule`）のクラスが宣言した `EditDefaultsOnly` の子を隠します |

次の例の `Designer Note` は、`/Script/PTNSample` のクラスが宣言した `EditDefaultsOnly` のプロパティです。

| パッケージを書いていないとき | パッケージを書いたとき |
|---|---|
| ![Designer Note が出る](Docs/Images/ja/defaults-only-shown.png) | ![Designer Note が隠れる](Docs/Images/ja/defaults-only-hidden.png) |

プロジェクト設定の注意:

- そのクラスの Blueprint 子クラスで足した変数も、「インスタンス編集可能」でなければ隠れます
- クラスの既定値やデータアセットを編集しているときも隠れます。値は、宣言したクラス自身の既定値で編集します

設定を変えると、開いている Details にもすぐ反映されます。構造体の編集画面など、ほかの画面は開き直すと反映されます。「デフォルトにリセット」で戻したときも、開き直すと反映されます。

## 制限

- 別のプラグインやプロジェクトが、そのクラスに独自の型カスタマイズを登録していると、そちらが使われます。その行では、真横のボタンをオンにしてもボタンは右端に出て、プロジェクト設定も効きません
- 「既定値に戻す」の場所を独自の表示に置き換えた行には、右端のボタンが出ません。右クリックメニューは使えます
- 右カラムが既定の幅のままの間は、ボタンは「既定値に戻す」の右に付き、隠れることがあります
- モーダルの窓の中では、右カラムは自動で広がりません。列の境目をドラッグするか、右クリックメニューを使ってください

## テスト

自動テストは、Session Frontend の `PropertyTypeNavigator.` の下にあります。7 件のうち 5 件は実際の窓を使うので、`-NullRHI` を付けると一覧に出ません。

## 仕組み

[Docs/Implementation.md](Docs/Implementation.md) に実装の解説があります。

## ライセンス

MIT です。リポジトリのルートにある [LICENSE](../../LICENSE) を参照してください: https://github.com/pafuhana1213/PropertyTypeNavigator
