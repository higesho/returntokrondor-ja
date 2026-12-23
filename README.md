# リターン・トゥ・クロンドール 日本語化プロジェクト

リターン・トゥ・クロンドール（Return to Krondor）を日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
Steam で販売されている版に対応しています。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/returntokrondor-ja/
- ダウンロード: [リリース](https://github.com/higesho/returntokrondor-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| リターン・トゥ・クロンドール（Return to Krondor） | 公開中 | [ReturnToKrondor_JP.zip](https://github.com/higesho/returntokrondor-ja/releases/tag/returntokrondor-v1.0.1) |

入れ方と外し方は、サイトをご覧ください。
パッチは、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/` は、日本語化 DLL（`dsound.dll`）のソースです。Visual Studio 2022 の `build.bat` でビルドします。
DLL はゲームの中の位置を固定値で持たず、関数名とコードの形で起動時に探します。
`tools/` は、画像の差分・検査・zip を作る道具です。訳文はリリースの zip にだけ入っています。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- Return to Krondor の権利は原作の権利者にあります。ゲームの画像・文章の権利は原作の権利者にあります。
- 文字の表示には、BIZ UDMincho、BIZ UDPGothic、Klee One（どれも SIL Open Font License 1.1）を使っています。
- DLL に [MinHook](https://github.com/TsudaKageyu/minhook)（BSD 2-Clause）を使っています。
