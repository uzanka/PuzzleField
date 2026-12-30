# PuzzleField ([→English](README_en.md))
パズルゲームのプラットフォームです。

## 説明
PuzzleField は、パズルゲームのプラットフォームです。
以下の2種類のパズルゲームをプレイできます。
- FruitsField
- Sokoban

## 要件
PuzzleField は、Windows (デスクトップアプリケーション) で動作します。
プレイするにはキーボードが必要です。

以下からVisual C++ ランタイム ライブラリをダウンロードしてインストールしてください。
  - https://learn.microsoft.com/ja-jp/cpp/windows/latest-supported-vc-redist?view=msvc-180

## 使用方法
1. PuzzleField.exe を実行します。
1. パズルゲーム選択画面で以下の操作をします:
    1. パズル(シナリオ)を ↑/↓/8/2 キーで選択します。
    1. シナリオとマップ項目間を ←/→/4/6 キーで移動します。
    1. マップを ↑/↓/8/2 キーで選択します。
    1. エンターキーでゲームを開始します。

![image](./images/screenshot_Title.png)

### FruitsField
1. プレイヤーを ↑/↓/←/→/8/2/4/6 キーで移動します。
   マップにあるすべてのフルーツを取ってください。
2. 矢印ブロックを Space キーで操作します。
   矢印ブロックは障害物に衝突するまで止まりません。
   矢印ブロックの前に障害物がある場合は消えます。
   矢印ブロックが向き合っている場合は消えません。
3. ゲームは Esc キーで中断し、選択画面に戻ります。

![image](./images/screenshot_FruitsField.png)

### Sokoban
1. ↑/↓/←/→/8/2/4/6 キーでプレイヤーを移動または箱を押します。
   すべての箱をゴールに移動してください。
2. ゲームは Esc キーで中断し、選択画面に戻ります。

![image](./images/screenshot_Sokoban.png)

## 画面の拡大
4K などの高解像度ディスプレイで画面が小さい場合は、PuzzleField.exe と同じフォルダの "puzzle_field.json" で "zoom" を "2" に変更して、起動し直してください。
```json
"zoom": 2,
```
指定できる値は 1～4 です。画面に収まらない値を指定しないでください。

## ビルド
ビルドに必要な環境は以下の通りです。
- Visual Studio 2026
- [cocos2d-x ver3.17 for windows](http://www.cocos2d-x.org/") をダウンロードしインストールします。
- フォント ["emoir-kaku.ttf"](http://modi.jpn.org/font_memoir.php)
- フォント ["SoukouMincho.ttf"](https://flopdesign.com/blog/font/5228/)
- cocos2d-x がサポートする他のフォントを使用可能です。

## 開発
### パズルのマップを追加する:
1. json/map/slc スタイルのマップファイルを "FruitsField/" または "Sokoban/" フォルダに配置します。
   以下の3種類のマップスタイルをサポートします。
    - Json スタイル: 詳細は "fruits_field_original.json" を参照してください。
    - Map スタイル: Text スタイルです。詳細は "sokoban_uzanka_6x6.map" を参照してください。
    - Slc スタイル: XML スタイルです。マップが掲載されているWebページから入手可能です。
1. 新しいタイトル情報を "puzzle_field.json" ファイルに追加します。

### パズルを追加する:
1. 新しいパズルクラスを実装します (例: NewPuzzleScene)。ルール作成、画像、マップ、などを定義してください。
1. 新しいクラスを PuzzleFieldSceneFactory クラスに追加し、新しいシーンが生成されるようにします。
1. キャラクター設定用のJSONファイル (例: "class_NewPuzzle.json") を作成し追加します。
1. 新しいタイトル情報を "puzzle_field.json" ファイルに追加します。

### 自動検出機能:
PuzzleField が起動したとき、ユーザフォルダにあるマップを自動的に検出します。
1. ユーザフォルダ ({ClassName}/user/) にマップファイルを配置します。
   マップスタイルは ".json", ".xml" ".slc", or ".map" です。
1. "puzzle_field.json" ファイルの "auto_detect" キーを "true" に変更します。
1. PuzzleField.exe を起動します。
   マップファイルを自動的に検出し追加します。

### プレイ情報:
プレイ情報は "C:/Users/{username}/AppData/Local/PuzzleField/UserDefault.xml" ファイルに保存されます。
このパスは cocos2d-x の仕様によるものです。

## ライセンス
PuzzleField のライセンスは GNU General Public License v3.0 です。

PuzzleField で使用しているライブラリ、フォント、その他の要素については、それぞれのライセンスが適用されます。
