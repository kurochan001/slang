# slang が認めているオープンソースツールと用途

[English](OPEN_SOURCE_TOOLS.md) · [README](../README.md) · [AI 開発方針](../AI_POLICY.ja.md)

この一覧は Kirima フォーク独自の作業に適用します。診断は自作の SystemVerilog の例で再現します。上流の著者表示を維持し、上流への寄稿では寄稿手順と AI 利用の開示規定に従います。

表では最低要件（≥）、固定版、動作確認例を区別します。ツールは記載した用途に限って使います。

| ツール | 認められている用途 | 利用条件と制限 | 根拠 |
| --- | --- | --- | --- |
| slang、pyslang | フロントエンドを実行し、C++ と Python のインターフェースを照合します。 | フォークの版、入力、オプションを記録します。両者の実装は共通なので、言語仕様の独立した根拠にはなりません。 | [README](../README.md) · [AI 開発方針](../AI_POLICY.ja.md) |
| CMake ≥ 3.28、Ninja、GCC / Clang、CTest | C++ のビルド設定と試験に使います。 | フォークのビルド要件と、上流のリリースバッジや使用例を区別します。 | [CMakeLists.txt](../CMakeLists.txt) · [build.yml](../.github/workflows/build.yml) |
| Python ≥ 3.12、scikit-build-core、pytest | Python バインディングのビルドと試験に使います。 | このフォークは CPython 3.12 の安定 ABI を対象とします。依存先の要件はパッケージ設定で確認します。 | [pyproject.toml](../pyproject.toml) · [python-build.yml](../.github/workflows/python-build.yml) |

## 一覧にない用途とソースコードの扱い

一覧にないツールや用途は、名前、版、目的、根拠にしたい情報を添えて事前に[kirima-meta でフォークの保守者に確認](https://github.com/kurochan001/kirima-meta/issues/new/choose)してください。CI で使用した実績だけで、出力を期待値の根拠にはできません。

ツールの実行許可はソースの閲覧や移植の許可を含みません。実装担当には GPL・LGPL のソースを渡しません。[商用 EDA ツールの制限と承認手順](../AI_POLICY.ja.md)に従ってください。

[上流の寄稿手順](../CONTRIBUTING.md)と著者表示を維持してください。
