# AI-assisted development in slang

[Shared policy](https://github.com/kurochan001/kirima-meta/blob/main/AI_POLICY.md) · [日本語](AI_POLICY.ja.md)

**Version 1.1 · 2026-12-30** · This English text is the reference.

Apply these rules only to changes on the kirima fork. Preserve upstream authorship. Before asking upstream for review, read all generated material and disclose AI use in the pull request as required by [upstream](CONTRIBUTING.md#ai-policy).

## Changes and reviews

- When AI helps create a change, add `Assisted-by: <tool>:<model and version>` as a commit trailer. Do not use `Co-Authored-By` for AI. Record human reviews and approvals only when they took place.
- People decide specifications, existing test expectations, new dependencies and published text. Document the basis for changes that alter, remove or weaken existing expectations and commit them separately from implementation.
- Implement from approved specifications. Keep GPL and LGPL source and private information out of implementation sessions. Record sources, revisions, tests run and anything unverified. Keep stricter local requirements in force.

## Commercial simulators and other commercial programs

These rules apply to people and AI during research, development, verification, benchmarking, review and reporting. They cover commercial simulators and other commercial programs used to investigate behavior, compare results or verify a design or implementation, including solvers and co-simulation programs.

- Do not run or compare these products or ask others to do so. Do not reverse engineer, decompile, disassemble or inspect their internals.
- Do not use their output or diagnostics. This includes logs, waveforms, images, generated files, measurements, timings and even a pass or fail verdict. It applies to third-party results, anonymized excerpts and summaries. Private work and research exceptions follow the same rule.
- Keep these results out of implementation decisions, test expectations, databases, AI inputs, commits, CI and documentation. Do not accept them in issues, pull requests, comments or discussions, including attachments and external links. If received, do not quote or forward them. Stop work that would rely on them and request an independent reproducer.

Use clause references with explanations in your own words, minimal examples you wrote, analytic solutions, independent reference models and results from project-approved open-source tools. Leave results of unknown origin unused and mark the point unverified. This is a project operating policy. It makes no claim about a product's terms or anyone's license status.
