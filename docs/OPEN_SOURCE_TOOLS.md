# Approved open-source tools and uses for slang

[日本語](OPEN_SOURCE_TOOLS.ja.md) · [README](../README.md) · [AI policy](../AI_POLICY.md)

This list covers the Kirima fork only. Use independent SystemVerilog examples to reproduce a diagnostic. Preserve upstream attribution and follow the upstream contribution and AI disclosure rules for any submission there.

The table distinguishes minimum requirements (≥), pinned versions and examples of tested configurations. Use each tool only for the purpose shown.

| Tool | Approved use | Conditions and limits | Evidence |
| --- | --- | --- | --- |
| slang, pyslang | Exercise the front end and compare the C++ and Python interfaces. | Record the fork revision, input and options. Both interfaces share an implementation and cannot independently establish language semantics. | [README](../README.md) · [AI policy](../AI_POLICY.md) |
| CMake ≥ 3.28, Ninja, GCC / Clang, CTest | Configure and test C++ builds. | Keep the fork’s build requirements separate from upstream release badges and examples. | [CMakeLists.txt](../CMakeLists.txt) · [build.yml](../.github/workflows/build.yml) |
| Python ≥ 3.12, scikit-build-core, pytest | Build and test Python bindings. | The fork targets the CPython 3.12 stable ABI. Check the packaging configuration for exact dependency requirements. | [pyproject.toml](../pyproject.toml) · [python-build.yml](../.github/workflows/python-build.yml) |

## Other uses and source access

For an unlisted tool or a different use, [ask the fork maintainers via kirima-meta](https://github.com/kurochan001/kirima-meta/issues/new/choose) first. Include the name, version, purpose and proposed evidence. Prior use in CI does not qualify a result as an expected value.

Running a tool grants no permission to inspect or port its source. Keep GPL or LGPL source out of implementation sessions. Follow the [commercial EDA restrictions and approval process](../AI_POLICY.md).

Preserve the [upstream contribution rules](../CONTRIBUTING.md) and attribution.
