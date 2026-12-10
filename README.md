# IoT_sensing_class

講義「IoT・画像計測」の演習用プロジェクトです。C++ と OpenCV を使って、カメラの映像から対象の位置を計測します。

## 開発環境の構築

構築手順は、次のページにまとめています（Mac・Windows 共通）。

- 開発環境の構築手順：https://nozomi-nishiumi.github.io/lab-research-docs/setup-iot-sensing-class.html

対象は Mac（Apple シリコン搭載機）と Windows 10 / 11 です。OpenCV 5（Homebrew・MSYS2 の現行版）を前提にしています。

## 授業ごとのプログラムの受け取り

演習のプログラムは、授業の日ごとにこのリポジトリへ追加します。授業の最初に、次のどちらかで最新の状態にしてください。

- VS Code の「ソース管理」ビューで「プル」を実行する
- ターミナルでこのフォルダに移動し、`git pull` を実行する

追加されるのは新しいフォルダ（`day2_…` など）だけです。前の日のフォルダは変更しないので、自分で書き換えた内容が消えることはありません。

## 使い方

1. VS Code で、このフォルダ（`IoT_sensing_class`）を開きます。
2. 実行したい演習のフォルダの `main.cpp` を開きます（1 日目は `day1_setup_check/main.cpp`）。
3. ⌘ + Shift + B（Mac）または Ctrl + Shift + B（Windows）を押すと、そのフォルダのプログラムがビルドされて実行されます。

## フォルダ構成

| フォルダ | 内容 |
|---|---|
| `day1_setup_check/` | 1 日目：開発環境の動作確認（3D 表示・OpenCV・カメラ） |
| `day2_0_gray_image/` | 2 日目：白黒の画像を、しきい値で白と黒に分ける |
| `day2_1_color_image/` | 2 日目：静止画から、色で対象を取り出す |
| `day2_2_camera_check/` | 2 日目：カメラに接続して映像を表示する。設定を調べ、静止画を保存する |
| `day2_3_live_tracking/` | 2 日目：ライブ映像で、色で対象を追跡する |
| `day2_4_transform/` | 2 日目：透視変換で、画像を変形する。保存した写真を、真上から見た形に直す |
| `day2_5_plane_live/` | 2 日目：ライブ映像で、平面の上の対象の位置を実際の長さで測る |
| `common_functions/` | すべての演習で使う共通の関数（画像処理・3D 表示など） |
| `common_data/` | 3D モデル・マーカーなどの共通のデータ |
| `captured_images/` | `day2_2_camera_check` で保存した静止画が入る（リポジトリには含めません） |
| `.vscode/` | ビルド・実行・デバッグの設定（Mac と Windows で書き分けている） |

各演習のフォルダの中の `build/` には、ビルドした実行ファイルが作られます。`output/` には、プログラムが実行中に保存するファイル（調整した値、記録したデータなど）が作られます。どちらも、リポジトリには含めません。

## 注意

- このフォルダは、iCloud Drive・Google Drive・OneDrive などのクラウド同期フォルダに置かないでください。同期によって編集した内容が失われることがあります。
- `common_functions/` と `common_data/` の中のファイルは書き換えないでください（授業で更新することがあり、書き換えると受け取りのときに衝突します）。
- OpenCV の読み込みには `common_functions/opencv_all.hpp` を使います（OpenCV 4 と 5 の違いを吸収するため）。

## 画像の出典

`common_data/quiz_futsal.png`（小テストの写真）は、次の写真をもとに作りました。

- もとの写真：CDAG「Futsal at Domo Polideportivo, Guatemala City.jpg」
  https://commons.wikimedia.org/wiki/File:Futsal_at_Domo_Polideportivo,_Guatemala_City.jpg
- ライセンス：CC BY 2.0（https://creativecommons.org/licenses/by/2.0/）
- 加えた変更：切り出し、縮小、コートの大きさと座標軸の書き込み
- この画像を使うときも、もとの写真の作者（CDAG）と出典を表示してください。

`common_data` のそのほかの練習用の画像（`gray_gradient.png`、`transform_grid.png`、`oblique_floor.png`）は、この授業のために作ったものです。

## 由来

配布環境 DXS_mac_vscode_distribution / DXS_win_vscode_distribution と、環境テスト用の DX_test_program_vscode_distribution（いずれも 2026 年版）をもとに、Mac と Windows の設定を 1 つにまとめ、OpenCV 5 に対応させたものです。
