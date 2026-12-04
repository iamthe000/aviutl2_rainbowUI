# Rainbow Hell for AviUtl2

**AviUtl2 の全ウィンドウを、半透明で流動する虹色の膜で覆うジョーク用 `.aux2` プラグインです。**

**AviUtl2カタログで申請の時に間違えて種類を本体にして申請してしまいました！！なぜか申請が通ってしまい扱いがAviUtl2本体と並んでしまっています！！許して...**

これはテーマを書き換えたり、AviUtl2 のコードをパッチしたりするものではありません。AviUtl2 のプロセス内に、入力を受け取らない最前面のレイヤードウィンドウを置く方式です。そのためメニュー、タイムライン、ダイアログを含む本体ウィンドウ全体が虹色になりますが、クリックとキーボード操作は通常どおり通ります。

## ビルド（Visual Studio 2022）

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

初回の CMake 構成時には公開SDKを取得します。手元にSDKがある場合は、ネットワークを使わず次のように指定できます。

```powershell
cmake -S . -B build -A x64 -DAVIUTL2_SDK_DIR=C:\path\to\aviutl2_sdk_mirror
```

生成物は `build\Release\RainbowHell.aux2` です。これを `ProgramData\aviutl2\Plugin\RainbowHell\` に置くか、AviUtl2 のプレビュー画面へドラッグ＆ドロップしてください。AviUtl2を再起動すると有効になります。

## 解除方法

- 正規の切替: AviUtl2 の設定メニューにある **Rainbow Hell を切替**。
- 緊急停止: `Ctrl + Alt + Shift + F12`。再開は設定メニューから。
- 完全削除: AviUtl2を終了してから `.aux2` を削除。

虹を動画へ焼き込む機能、入力の妨害、常駐、設定の永続化は意図的に入れていません。友人の編集画面だけを一瞬終わらせるためのものです。
