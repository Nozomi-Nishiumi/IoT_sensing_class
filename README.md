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
| `day2_practice/` | 2 日目：演習。サッカーの画像を真上から見た形に直し、オフサイドラインを引く |
| `day2_5_plane_live/` | 2 日目：ライブ映像で、平面の上の対象の位置を実際の長さで測る |
| `day3_1_calibration/` | 3 日目：チェスボードを写して、カメラを較正する（カメラ行列と、ゆがみの係数を求める） |
| `day3_2_pnp/` | 3 日目：PnP 法で、カメラの位置を求め、真上と正面から見た図に描く。カメラから対象へ向かう光線も描く |
| `day3_3_two_cameras/` | 3 日目：2 台のカメラで、対象の 3 次元の位置（高さを含む）を求める。2 人 1 組で行う |
| `day3_4_ar_playground/` | 3 日目：付録。カメラの位置を 3D で表示し、ArUco マーカーの上に CG を出す。カメラの視点では、実際の映像に重ねる（自由に遊ぶためのプログラム） |
| `day3_5_3d_playground/` | 3 日目：付録。2 台のカメラで測った対象の位置を、3D で表示し、視点を自由に変えて見る。カメラの視点では、実際の映像に重ねる（自由に遊ぶためのプログラム） |
| `_cam_detecter/` | カメラの番号を調べる。0 番から順に開いてみて、使える番号と、その番号のカメラに写っているものを一覧で表示する |
| `common_functions/` | すべての演習で使う共通の関数（画像処理・3D 表示など）。`world_views` は、3 日目の「別の視点から見た図」を描く関数。`scene_3d` は、3 日目の付録の 3D 表示を描く関数 |
| `common_data/` | 3D モデル・マーカーなどの共通のデータ |
| `captured_images/` | `day2_2_camera_check` で保存した静止画が入る（リポジトリには含めません） |
| `.vscode/` | ビルド・実行・デバッグの設定（Mac と Windows で書き分けている） |

各演習のフォルダの中の `build/` には、ビルドした実行ファイルが作られます。`output/` には、プログラムが実行中に保存するファイル（調整した値、記録したデータなど）が作られます。どちらも、リポジトリには含めません。

## 注意

- このフォルダは、iCloud Drive・Google Drive・OneDrive などのクラウド同期フォルダに置かないでください。同期によって編集した内容が失われることがあります。
- `common_functions/` と `common_data/` の中のファイルは書き換えないでください（授業で更新することがあり、書き換えると受け取りのときに衝突します）。
- OpenCV の読み込みには `common_functions/opencv_all.hpp` を使います（OpenCV 4 と 5 の違いを吸収するため）。

## 画像について

`common_data` の練習用の画像（`gray_gradient.png`、`camera_image.png`、`transform_grid.png`）と、演習の画像（`quiz_offside.png`）、コートの線の図面（`court_lines.png`）、較正に使うチェスボード（`chessboard_10x7.png`）は、この授業のために作ったものです。

`common_data/CG_objects` の `santa.obj`（サンタ）は、レゴの人形（`lego.obj`）に、帽子とひげを足したものです。`reindeer_sleigh.obj`（トナカイとそり）は、この授業のために作ったものです。どちらも、`day3_4_ar_playground` で使います。

## 由来

配布環境 DXS_mac_vscode_distribution / DXS_win_vscode_distribution と、環境テスト用の DX_test_program_vscode_distribution（いずれも 2026 年版）をもとに、Mac と Windows の設定を 1 つにまとめ、OpenCV 5 に対応させたものです。
