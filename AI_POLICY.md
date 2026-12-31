# AI-assisted development in slang

[Shared policy](https://github.com/kurochan001/kirima-meta/blob/main/AI_POLICY.md) · [日本語](AI_POLICY.ja.md)

**Version 1.1 · 2026-12-30** · This English text is the reference.

Apply these rules only to changes on the kirima fork. Preserve upstream authorship. Before asking upstream for review, read all generated material and disclose AI use in the pull request as required by [upstream](CONTRIBUTING.md#ai-policy).

## Changes and reviews

- When AI helps create a change, add `Assisted-by: <tool>:<model and version>` as a commit trailer. Do not use `Co-Authored-By` for AI. Record human reviews and approvals only when they took place.
- People decide specifications, existing test expectations, new dependencies and published text. Document the basis for changes that alter, remove or weaken existing expectations and commit them separately from implementation.
- Implement from approved specifications. Keep GPL and LGPL source and private information out of implementation sessions. Record sources, revisions, tests run and anything unverified. Keep stricter local requirements in force.

## Commercial simulators and other commercial programs

Commercial software licenses may restrict reverse engineering, use of a product to develop competing products, or publication of benchmark results. To avoid license violations, keep development independent and make verification reproducible, we apply the following rules even when a particular license permits these activities.

These rules cover commercial simulators and other commercial programs used to investigate behavior, compare results or verify a design or implementation, including solvers and co-simulation programs. They apply to people and AI during research, development, verification, benchmarking, review and reporting.

- **Execution and comparison** — Do not run or compare these products or ask others to do so.
- **Internal inspection** — Do not reverse engineer, decompile, disassemble or inspect their internals. Do not ask anyone else to do this work.
- **Output and diagnostics** — Do not use their output or diagnostics. This includes logs, waveforms, images, generated files, measurements, timings and even a pass or fail verdict. The same rule covers third-party results, anonymized excerpts and summaries. It applies even in private work and under approved research exceptions.
- **Implementation and verification** — Keep these results out of implementation decisions, test expectations, databases, AI inputs, commits, CI and documentation.
- **Reporting and sharing** — Do not post or accept this material in issues, pull requests, comments or discussions. This includes attachments and external links. If you receive it, do not quote or forward it. Stop any work that would rely on it and request an independent reproducer.

Use clause references with explanations in your own words, minimal examples you wrote, analytic solutions, independent reference models and results from project-approved open-source tools. Leave results of unknown origin unused and mark the point unverified.

This is a project operating policy. It makes no claim about a product's terms or anyone's license status.
