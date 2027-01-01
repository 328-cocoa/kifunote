# 棋譜 Note

リバーシの解析・練習・棋譜整理・book・サブ垢管理ができるウェブアプリです📱  
Safari で開いて「ホーム画面に追加」すれば、アプリのように使えます😉

- 📱 **アプリを開く**：https://328-cocoa.github.io/kifunote/
- 📖 **使い方ガイド**：https://328-cocoa.github.io/kifunote/guide.html

## 📲 ホーム画面に追加する方法（iPhone）

1. Safari で「アプリを開く」のリンクを開く
2. 下の共有ボタン（□に↑）をタップ
3. 「ホーム画面に追加」→「追加」

ホーム画面のアイコンから起動すると、全画面で開けます✨

## 📄 ライセンス

**棋譜 Note のプログラムは、[GNU General Public License v3.0（GPL-3.0）](LICENSE.txt) で公開しています。**  
Copyright (C) 328-cocoa

GPL-3.0 の決まりを守れば、だれでも使ったり、直したり、配ったりできます。直したものを配るときは、同じ GPL-3.0 で、ソースもいっしょに公開してください。

無料で公開しているため、動作の保証はできません。大切な棋譜は、バックアップをとっておくと安心です。

### GPL-3.0 のもの

| ファイル | 中身 |
|---|---|
| `index.html` | アプリ本体。このファイルがソースそのものです |
| `engine_en8.c` | 読みエンジンのソース（`index.html` の中の WebAssembly のもと） |
| `engine_ct.c` | book の経路とうみがめ数を数えるプログラムのソース（同じく WebAssembly のもと） |
| `engine_build.sh` | 2つのソースから WebAssembly を作る手順 |
| `sw.js`・`share.html`・`share-app.html`・`manifest.json` | アプリを動かすためのファイル |
| `kl7.json`・`kl5.json` | 棋譜 Note の評価関数（このアプリ用に学習した重み） |

### GPL-3.0 ではないもの

次のものは、プログラムとは別の著作物です。**無断での再配布はしないでください** 🙏

- `cocoa_book.dat`（cocoaのbook）
- アイコンとサムネイルの画像（`icon180.png`・`icon192.png`・`icon512.png`・`og.png`・`guide_thumb.jpg` など）
- `guide.html`（使い方ガイドの文章と画像）

### 使わせてもらっているプログラム

棋譜 Note は個人が作った非公式のアプリです。Egaroucid・Othello Sensei の作者とは関係ありません。不具合や質問は、各作者ではなく、下の「問い合わせ」までお願いします。

| 名前 | 作者 | ライセンス | 使い方 |
|---|---|---|---|
| [Egaroucid](https://github.com/Nyanyan/Egaroucid) | © Takuto Yamana | GPL-3.0-or-later（[全文](LICENSE.txt)） | 読みエンジンは、この移植から始めて、棋譜 Note 用に C 言語で作り直したもの。評価のしくみと探索の考え方を引き継いでいます（Egaroucid の重みは使っていません） |
| [Othello Sensei](https://github.com/borassi/othello-sensei) | © Michele Borassi ほか | Apache-2.0（[全文](LICENSE-othello-sensei.txt)） | `sensei_wasm_generated.*`。book と棋譜データベースなどを取り除いて、評価関数だけに変更 |
| [coi-serviceworker](https://github.com/gzuidhof/coi-serviceworker) | © Guido Zuidhof ほか | MIT（[全文](LICENSE-coi-serviceworker.txt)） | `sw.js` の一部の参考 |

## 📮 問い合わせ

不具合や質問は、どちらかにお願いします。

- X：[@lumi_lurni_](https://x.com/lumi_lurni_)
- GitHub：[Issues](https://github.com/328-cocoa/kifunote/issues)（だれでも読めるので、個人情報は書かないでください）
