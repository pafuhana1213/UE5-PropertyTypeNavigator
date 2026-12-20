# PropertyTypeNavigator — Details パネルから型定義へジャンプするエディタ拡張の実装解説

UE5.8 で動作確認 / エンジン改造なし / ほかのプラグインやゲームのモジュールに依存しない

## モチベーション

`UPROPERTY(Instanced)` + `EditInlineNew` や `TInstancedStruct<T>` を多用していると、Details パネル上で「この要素に刺さっている型の定義を見たい」場面が頻発する。標準 UI では型名をマウスホバーで確認して Content Browser / IDE を手動で探すしかない。

そこで、対象プロパティ行に「型定義へジャンプ」ボタンを追加した。

- 型が **Blueprint** 由来 → Content Browser でその BP アセットを選択状態にする
- 型が **C++** → エディタに紐づく IDE でソースを開く
- 対象: Instanced Object（配列要素含む）/ `FInstancedStruct`（`TInstancedStruct<T>` 含む）/ `TSubclassOf` / `TSoftClassPtr`

## 全体構成

```
Plugins/PropertyTypeNavigator/
├── PropertyTypeNavigator.uplugin            # Editor / Win64 / EnabledByDefault: true
├── Config/
│   ├── FilterPlugin.ini                     # パッケージに README などを入れる
│   └── Localization/PropertyTypeNavigator.ini   # 翻訳の収集の設定
├── Content/Localization/PropertyTypeNavigator/  # 日本語の翻訳
└── Source/PropertyTypeNavigator/Private/
    ├── PTNModule.cpp                        # 登録と解除、設定変更の購読だけ
    ├── PTNSettings.*                        # 設定 2 クラス（個人用・プロジェクト用）
    ├── PTNTargetResolver.*                  # 対象の判定と、値からジャンプ先を求める処理
    ├── PTNNavigation.*                      # ジャンプの実行、アイコン、ツールチップ
    ├── PTNInstancedCustomization.*          # 経路 A
    ├── PTNRowExtension.*                    # 経路 B と右カラムの拡幅
    ├── PTNRowMenu.*                         # 経路 C
    └── Tests/                               # 自動テスト
```

命名: プラグイン・モジュール・翻訳ターゲット・テスト名など外から見える識別子は `PropertyTypeNavigator`、C++ のファイル・型・名前空間（`UE::PTN`）とサンプルは `PTN` で統一する。

`EnabledByDefault: true` にしておくと `.uproject` を変更せずフォルダを置くだけで有効になる。

実装は「**ジャンプ先を解決する共通コア**」と「**3 つの表示経路**」に分かれる。

| 経路 | 対象 | 場所 |
|---|---|---|
| A. PropertyTypeCustomization | Instanced Object | クラス選択コンボの真横（設定でオンにしたときだけ。既定はオフ） |
| B. GlobalRowExtension | すべて（A のボタンが付いた行を除く） | 行右端ツールバー（ResetToDefault の左隣） |
| C. 行の右クリックメニュー | 上記すべて | `PropertyEditor.RowContextMenu` |

## 1. 共通コア: ジャンプ先の解決

### 対象行の判定 `IsSupportedProperty()`

```cpp
// 判定順序が重要
if (CastField<FClassProperty>(Property) || CastField<FSoftClassProperty>(Property)) return Settings->bIncludeClassReferences;
if (CastField<FSoftObjectProperty>(Property)) return false;  // ただのソフトアセット参照は除外
if (const FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(Property))
{
    return ObjProp->HasAnyPropertyFlags(CPF_PersistentInstance);            // UPROPERTY(Instanced)
}
if (const FStructProperty* StructProp = CastField<FStructProperty>(Property))
{
    return StructProp->Struct == FInstancedStruct::StaticStruct();
}
```

ポイント:

- **`FSoftClassProperty` は `FSoftObjectProperty` の派生**なので、ソフトアセット参照の除外より先に判定する
- `CPF_PersistentInstance` は UHT が配列プロパティの Inner にも伝播するため、`TArray<TObjectPtr<...>>` の**要素行**でもマッチする（要素ハンドルの `GetProperty()` は Inner を返す）。配列の親行は `FArrayProperty` なのでマッチしない
- `TInstancedStruct<T>` はプロパティ上 `FStructProperty::Struct == FInstancedStruct::StaticStruct()` として現れる。エンジンの `InstancedStructDetails.cpp` に同じ前提の `check` がある

### 値からジャンプ先を解決する `ResolveTarget()`

全型共通で `IPropertyHandle::EnumerateConstRawData` を使い、**複数オブジェクト選択中は全選択の値が同一ジャンプ先のときだけ有効**とする（`GetValue()` は複数選択で MultipleValues を返すため使わない）。値が None / 型混在なら無効 = ボタン非表示。

型別の解決:

```cpp
// Instanced Object: 値の GetClass() を BP/C++ 分岐へ（FEditorClassUtils::GetSourceLink と同じ流儀）
if (UBlueprint* BP = Cast<UBlueprint>(Class->ClassGeneratedBy))       → BP アセット
else if (FSourceCodeNavigation::CanNavigateToClass(Class))            → C++ クラス

// TSubclassOf (FClassProperty): 値そのものが UClass* → 同じ分岐へ

// TSoftClassPtr (FSoftClassProperty): 公式 API で FSoftObjectPtr を取得
//   ロード済み → 上記分岐 / 未ロード → 絶対にロードしない:
//   "/Script/" パス → FindObject で native クラス
//   BP クラスパス（..._C）→ サフィックス除去 → AssetRegistry::GetAssetByObjectPath で FAssetData

// FInstancedStruct: GetScriptStruct() を取得
if (Cast<UUserDefinedStruct>(ScriptStruct))                           → それ自体がアセット
else if (FSourceCodeNavigation::CanNavigateToStruct(ScriptStruct))    → C++ 構造体
```

**ロード禁止が重要**: 解決関数はボタンの Visibility / アイコンの `TAttribute` から毎描画呼ばれるため、`TryLoad` / `LoadSynchronous` を呼ぶと描画のたびにロードが走ってしまう。`FSoftObjectPath::ResolveObject()` は内部が `FindObject` のみでロードしないことをエンジンソースで確認済み。

### 実行

- アセット系 → `IContentBrowserSingleton::SyncBrowserToAssets`（**選択のみ、開かない**。開きたければダブルクリックはユーザーの選択に委ねる）
- C++ 系 → `FSourceCodeNavigation::NavigateToClass / NavigateToStruct`（紐づく IDE で開く）

## 2. 経路 A: Instanced Object の「真横ボタン」

既定では、Instanced Object も含めて全型のボタンを経路 B（右端）に出す。型の種類でボタンの位置が変わると、縦の並びが揃わないため。右端が遠くて見づらい人向けに、`bShowInlineButton` をオンにすると、Instanced Object のボタンだけ `IPropertyTypeCustomization` でクラス選択コンボの真横に出る。

このカスタマイズは、`EditDefaultsOnly` の子を隠す役目も持つ。Identifier が true を返すのは、**真横のボタンがオンか、隠すパッケージが 1 つ以上あるとき**。どちらでもなければ標準の行に手を付けない。隠すためだけに当たった行には真横のボタンを付けず、行の記録（`RegisterRow`）もしないので、右端のボタンが出る。

真横のボタンを付けるときのヘッダー:

```cpp
HeaderRow
    .NameContent()[ PropertyHandle->CreatePropertyNameWidget() ]
    .ValueContent().MinDesiredWidth(250.f)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1.f)
        [
            PropertyHandle->CreatePropertyValueWidget(false)   // 標準のクラス選択コンボそのもの
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f, 0.f, 0.f)
        [
            SNew(SButton)
            .ButtonStyle(FAppStyle::Get(), "SimpleButton")     // 枠なしアイコンボタン
            // ToolTipText / Visibility / SImage の Image は全部 ResolveTarget を TAttribute で動的バインド
            // → 値を差し替えた瞬間にボタンの有無・アイコン（アセット行き/ソース行き）が追従する
        ]
    ];
```

### 登録は `"Object"` に 1 つだけ

オブジェクトプロパティの型カスタマイズは、**値のクラス**（複数選択では共通の基底、値が無ければ宣言型）から親へ `UObject` までたどって探され、最初に見つかった登録が使われる（`PropertyEditorModule.cpp:1036-1067`）。そこで根元の `"Object"` に 1 件だけ登録し、`IPropertyTypeIdentifier` で Instanced の行に絞る。

```cpp
// StartupModule
PropertyEditorModule.RegisterCustomPropertyTypeLayout("Object", MakeInstance, ObjectIdentifier);
// ObjectIdentifier: CPF_PersistentInstance を持つオブジェクトプロパティのときだけ true
```

- **途中のクラスに別の登録があれば、そちらが勝つ**。利用者やエンジンのカスタマイズ（例: `UPlayerMappableKeySettings`）を上書きしない。あとから読み込まれたモジュールのクラスも拾える
- **判定は `CPF_PersistentInstance` だけ**にする。クラスの `CLASS_EditInlineNew` も見ると、`UMediaSource` などのただのアセット参照にもボタンが付く
- Identifier には `GetProperty()` が null のハンドルも渡る。落ちないようにする
- Identifier なしの登録は同じ型名に 1 件だけ。Identifier つきなら複数置ける

### 子の行 `CustomizeChildren`

カスタマイズが当たると、子は `CustomizeChildren` が足したものだけになる。子のハンドルをそのまま `AddProperty` に渡せば、カテゴリの見出しも含めて標準と同じ表示になる。カテゴリのハンドルは `GetProperty()` が null なので、null を飛ばすとカテゴリの中身が丸ごと消える。

#### 設定したパッケージの EditDefaultsOnly の子を隠す

プロジェクト設定の `HideDefaultsOnlyChildrenPackages` に書いたパッケージのクラス（BP なら最も近いネイティブの親で判定）が宣言した `CPF_DisableEditOnInstance` の子は隠す。カテゴリの中にあることもあるので再帰でたどり、`IPropertyHandle::MarkHiddenByCustomization()` で隠す。中身が全部隠れたカテゴリは、見出しごと出さない。

この印はノードが作り直されるまで残り、外す公開 API は無い。通常の Details は設定の変更時に `ForceRefresh` でノードごと作り直すので残らない。

## 3. 経路 B: 右端ツールバーの GlobalRowExtension

`FPropertyEditorModule::GetGlobalRowExtensionDelegate()` はエンジン改造なしで**全プロパティ行**の右端ツールバー（ResetToDefault の隣）にボタンを差し込める公式フック。エンジン内の登録例は Sequencer のキーフレームボタン（`SequencerModule.cpp`）、ControlRigEditor（`AnimDetailsPropertyRowExtensions.cpp`）、MultiUserClient（`DetailRowExtensionHandler.cpp`）。

```cpp
// StartupModule
FPropertyEditorModule& PEM = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
Handle = PEM.GetGlobalRowExtensionDelegate().AddStatic(&HandleGlobalRowExtension);

// ハンドラ: 対象行なら FPropertyRowExtensionButton を追加
// FUIAction の第4引数 FIsActionButtonVisible で行ごとの表示制御ができる
```

経路 A の真横ボタンが実際に付いた行では、**右端ボタンを抑止**する（二重表示防止）。A は値のクラスで選ばれるので、宣言型の名前では判定できない。宣言が `UInputModifier`、値がその派生クラスのような行で両方が出てしまう。

そこで、A のカスタマイズが生きている間だけ、自分の行のハンドルを記録する。B は 2 段階で見る。

1. `{FProperty*, 最初の値のアドレス}` で候補を絞る
2. `IPropertyHandle::IsSamePropertyNode()` で同じ行かを確かめる

2 が無いと、同じオブジェクトを 2 つの Details で開いたときに混ざる。片方だけ別のカスタマイズが当たっていると、その画面ではどちらのボタンも出なくなる（テスト `TwoViews` で再現を確認）。

### ハマりどころ: 右端カラムは既定 22px でボタンが隠れる

機能的には最初から動いていたのに「ボタンが見えない」問題が発生した。診断ログで「登録✓ / Broadcast 受信✓ / ボタン追加✓」まで確認できたため描画側を疑ったところ、原因は **`FDetailsViewArgs::RightColumnMinWidth` の既定値 22**（`DetailsViewArgs.h`）。ResetToDefault 1 個分しかなく、追加ボタンはユーザーがカラム境界をドラッグしない限り見えない。

エンジン自身も Sequencer キーボタンのために専用処理で +22 している（`SDetailsViewBase::SetKeyframeHandler`）。つまり「**ボタンを足す側がカラムを広げる**」のが公式パターン。ただし GlobalRowExtension には自動幅確保がなく、全 DetailsView を列挙する公開 API もない。

そこで、ハンドラに渡される `Args.OwnerTreeNode` から `IDetailTreeNode::GetNodeDetailsViewSharedPtr()` で所属の DetailsView に届き、1 つの View につき 1 回だけ +22 する。

- **広げるのは、ボタンが実際に見えたときだけ**。行を作った時点で広げると、値が全部 None の画面でも列が広がる。そこで `FIsActionButtonVisible` の中で、見えると分かったときに頼む
- **表示判定の中では予約だけ**する。Slate のレイアウトの途中で呼ばれるので、幅も行も変えない。「広げた」印を先に付け、`GEditor` の `SetTimerForNextTick` で `SetRightColumnMinWidth` と `ForceRefresh` を行う。作り直した行でも判定は走るが、印があるので繰り返さない
- 幅を変える前に作られた行は古い最小幅を持っているので、`ForceRefresh` が要る
- 一度広げた View は狭め直さない
- モーダルの窓の間はエディタの Tick が止まるので、閉じるまで広がらない
- 値の変更通知（`SetOnPropertyValueChanged`）は使わない。登録がノードに足されていくので、行を作り直すたびに溜まる

### ボタンは ResetToDefault の左に入れる

ハンドラに渡る `OutButtons` には、ResetToDefault が先に入っている（`SDetailSingleItemRow.cpp`）。ツールバーは右寄せなので、末尾に足すと、ボタンのある行だけ ResetToDefault が左へずれ、縦の並びが揃わない。そこで先頭に挿入する。ResetToDefault は既定値の行でも空のアイコンで場所を取るので、これで全行が揃う。

ただし、ツールバーは幅が足りないと後ろのボタンから切れる。既定の 22px のまま先頭に入れると、ResetToDefault のほうが隠れてしまう。**右カラムの最小幅が 2 個分（44px）に満たない View では、末尾に足す**。広げたあとは `ForceRefresh` で行が作り直されるので、左に移る。自動で広げる設定がオフの画面やモーダルの窓では、末尾のまま。

### その他の罠（調査で判明）

- `Args.PropertyHandle` は null になりうる（カテゴリ行など）→ 早期 return 必須
- customization が `FDetailWidgetRow::ResetToDefaultContent()` を明示設定した行では GlobalRowExtension 自体が Broadcast されない（`SDetailSingleItemRow.cpp` の分岐）
- 5.5 の実験的機能 `FDetailsDisplayManager::CanConstructPropertyUpdatedWidgetBuilder()` が true を返す DetailsView でも Broadcast されないが、既定実装は false（AnimationEditorWidgets のオーバーライドのみ true になりうる）

## 4. 経路 C: 行の右クリックメニュー

行コンテキストメニューは `PropertyEditor.RowContextMenu`（`UE::PropertyEditor::RowContextMenuName`）として UToolMenus に登録済みで、コンテキスト `UDetailRowMenuContext`（公開ヘッダ）から行の `PropertyHandles` と所属 `DetailsView` が取れる。

```cpp
UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(UE::PropertyEditor::RowContextMenuName);
Menu->AddDynamicSection("PropertyTypeNavigator",
    FNewToolMenuDelegate::CreateStatic(&PopulateRowContextMenu));
// PopulateRowContextMenu: "Edit" に AddDynamicEntry(FNewToolMenuDelegateLegacy) を 1 つ足す。
// その中で行のハンドルを求め、ResolveTarget が有効なときだけ
// 「Go to Definition of {型名}」エントリを追加（対象外の行では項目自体が出ない）
```

### ハマりどころ: `PropertyHandles` に行自身が入っていない

`UDetailRowMenuContext::PropertyHandles` は `GetPropertyHandles(true)` の結果で、**子を持つ行では子孫のハンドルだけ**が入る。行自身が入るのは、子が無い行だけ（`SDetailTableRowBase.cpp`、`SDetailSingleItemRow.cpp`）。そのまま対象を探すと、Instanced Object の行に項目が出なかったり、中の子の型へ飛ぶ項目が出たりする。

- 子を持つ行では、先頭のハンドルから `GetParentHandle()` でたどる。値と中身の間にはプロパティの無いノードが挟まるので飛ばす。カテゴリはそれ自体が 1 つの行なので、そこで止める
- 子を持つかどうかは、エンジンが足す `Expansion` の `CollapseAll` の有無で見分ける。ハンドルの並びだけでは「子が 1 つの行」と「その子の行」を区別できない
- **動的セクションの中からは、ほかのセクションの項目が見えない**。1 つずつ空の一時メニューで組み立てられるため（`UToolMenus::AssembleMenu`）。`FNewToolMenuDelegateLegacy` は、組み上がったメニュー全体を受け取って後から呼ばれるので、こちらを使う
- 構造体の中のカテゴリの行（`IDetailGroup`）は、ハンドルを持たず構造体の行と区別できない。その構造体へのジャンプが出る

登録は `UToolMenus::RegisterStartupCallback` + `FToolMenuOwnerScoped`、解除は `UnRegisterStartupCallback` / `UnregisterOwner`。

## 5. 設定

| クラス | 保存先 | 中身 |
|---|---|---|
| `UPTNSettings` | 個人ごと（`EditorPerProjectUserSettings`） | 3 つの経路のオンオフ、クラス参照を含めるか、自動拡幅 |
| `UPTNProjectSettings` | `Config/DefaultEditor.ini`（`defaultconfig`） | `HideDefaultsOnlyChildrenPackages` |

- **配列をプロジェクト用に分けた理由**: 個人用の ini に配列の既定値を `+` で配ると、個人が消した要素が再起動で戻り得る。`defaultconfig` なら設定画面の変更が `DefaultEditor.ini` に直接入る
- 真横のボタンのオンオフと、子を隠す設定は独立している。真横のボタンがオフでも子は隠れる
- 変更されたら、次のティックで `NotifyCustomizationModuleChanged()` を呼び、開いている Details を作り直す。設定画面自身も Details なので、通知の中で直接は呼ばない。`RequestRefreshOfAllDetailsPanels()` は実験扱いの API で警告が出るので使わない

## 6. 文言と翻訳

ソースの文言は英語。日本語の翻訳は `Content/Localization/PropertyTypeNavigator/` にあり、`.uplugin` の `LocalizationTargets` で読み込む。

文言を変えたときは、次を 2 回実行する。1 回目で `ja/PropertyTypeNavigator.po` に新しい文言が入るので、訳を書いてから 2 回目で `.locres` に反映する。一時的なソースを置いたまま実行すると、その文言や出典まで入るので、消してビルドしてから行う。

```
UnrealEditor-Cmd.exe <Project>.uproject -run=GatherText -config=Plugins/PropertyTypeNavigator/Config/Localization/PropertyTypeNavigator.ini -unattended
```

**カテゴリ名は翻訳しない。** カテゴリの訳はエディタ全体で共有されるので、同じ名前のカテゴリを訳すと、エンジンの訳を上書きしてしまう。エンジンに訳のある `General` を使う。

## 7. 自動テスト

| テスト | 見ること |
|---|---|
| `PropertyTypeNavigator.Rows` | 真横のボタンのオンとオフで、行の並びと見出しが同じ |
| `PropertyTypeNavigator.Children` | 設定したパッケージの `EditDefaultsOnly` の子だけが隠れる。真横のボタンがオフでも同じ |
| `PropertyTypeNavigator.Menu` | すべての行を右クリックし、行自身の型へのジャンプだけが出る。配列の親やカテゴリには出ない |
| `PropertyTypeNavigator.NoDuplicate` | ボタンが 1 行に 1 つ。配列の追加・並べ替え・削除のあとも同じ |
| `PropertyTypeNavigator.TwoViews` | 同じオブジェクトを 2 つの Details で開いても混ざらない |
| `PropertyTypeNavigator.Settings` | 設定の変更が、開いたままの Details に反映される |
| `PropertyTypeNavigator.Width` | 見えるボタンが無ければ広がらず、見えたら 1 回だけ広がる。ボタンは、広がる前は ResetToDefault の右、広がったあとは左 |

`Rows` と `Children` 以外は実際の窓を使うので、`-NullRHI` では一覧にも出ず、残りの 2 件だけで「全部成功」になる。右端のボタンを数えるときは、行の情報を集めておいて後から流す。マルチキャストのデリゲートは後から登録したものが先に呼ばれるため、観測用の登録からはプラグインのボタンが見えない。

## 8. ライフサイクルと安全性

- **Startup**: `LoadModuleChecked<FPropertyEditorModule>` で確実にロードしてから登録（`GetModuleChecked` より安全）
- **Shutdown**: 設定の購読を解除 → ToolMenus オーナー解除 → 行拡張デリゲート解除 → 型カスタマイズ解除（登録時と同じ Identifier を渡す）。型カスタマイズの解除は開いている Details を作り直すので、行拡張を先に外す。PropertyEditor へは `GetModulePtr`（ロードしない）でアクセスし、エンジン終了中の不要な再ロードを避ける
- ラムダは全て `TSharedPtr<IPropertyHandle>` を**値キャプチャ**（ハンドル寿命をラムダが保証）。モジュールの `this` は一切キャプチャしないので、ウィジェットが残っていてもダングリングしない
- ジャンプ先の保持は `TWeakObjectPtr`。GC 後は `IsValid()` が自然に false になりボタンが消える

## アイコン

| 行き先 | FSlateIcon |
|---|---|
| アセット（BP / UserDefinedStruct） | `Icons.BrowseContent` |
| C++ ソース | `MainFrame.OpenSourceCodeEditor` |

どちらも StarshipStyle 実在確認済み。`TAttribute` で動的切替。

## 主要な参照（エンジンソース）

| 内容 | 場所 |
|---|---|
| GlobalRowExtension の定義 | `PropertyEditor/Public/PropertyEditorDelegates.h`（`FOnGenerateGlobalRowExtensionArgs` / `FPropertyRowExtensionButton`） |
| 登録の実例 | `Sequencer/Private/SequencerModule.cpp` |
| Broadcast 条件と右端ツールバー構築 | `PropertyEditor/Private/SDetailSingleItemRow.cpp` |
| 右カラム幅 +22 の公式パターン | `PropertyEditor/Private/SDetailsViewBase.cpp` `SetKeyframeHandler` |
| BP/C++ ジャンプ分岐の雛形 | `UnrealEd/Private/EditorClassUtils.cpp` `GetSourceLink` |
| FInstancedStruct の型取得パターン | `StructUtilsEditor/Private/InstancedStructDetails.cpp` |
| 行コンテキストメニュー | `PropertyEditor/Public/DetailRowMenuContext.h` / `PropertyEditorModule.h`（`RowContextMenuName`） |
