# PuzzleField 64ビット(x64)版

## ビルド手順
1. vcpkg を用意します。 https://github.com/microsoft/vcpkg
  - `C:\path\to\vcpkg` の場合
    - `git clone https://github.com/microsoft/vcpkg C:\path\to\vcpkg`
    - `C:\path\to\vcpkg\bootstrap-vcpkg.bat`
2. `proj.win32\setup_x64_libs.bat C:\path\to\vcpkg` を実行します。
   `vcpkg integrate install` により、そのユーザーの他の Visual C++ プロジェクトにも vcpkg が適用されます。
3. `proj.win32\PuzzleField.sln` を開きます (ツールセットは元と同じ v145)。
4. 構成を `Release` / `x64` にしてビルドします。出力先は `proj.win32\Release.x64\` です。
5. 別の PC に配布する場合は、x64 版の Visual C++ ランタイムが必要です。

## 変更内容
- PuzzleField / libcocos2d / libSpine と .sln に x64 構成を追加 (Win32 構成は残しています)。
- 32ビット専用の同梱ライブラリの代わりに、x64 では vcpkg のライブラリを使用。
- `UIEditBoxImpl-win32.cpp`: `GWL_WNDPROC` / `GWL_USERDATA` を `GWLP_*` に変更 (64ビットでは旧定数が使えないため)。
- x64 では次のエンジン機能を無効化: 2D/3D 物理演算、NavMesh、WebP、TIFF、WebSocket、SocketIO。
  今後これらを使うパズルを追加する場合は、再度有効化が必要です。

## ビルドエラーが出る可能性がある箇所
cocos2d-x 3.17 は vcpkg の新しいライブラリを想定していません。
特に音声デコーダー (mpg123, openal-soft) や画像読み込み周りで、修正が必要になる可能性があります。
