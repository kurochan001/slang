# AI-assisted development in slang

[Shared policy](https://github.com/kurochan001/kirima-meta/blob/main/AI_POLICY.md) · [日本語](AI_POLICY.ja.md)

**Version 1.1 · 2026-12-30** · This English text is the reference.

Apply these rules only to changes on the kirima fork. Preserve upstream authorship. Before asking upstream for review, read all generated material and disclose AI use in the pull request as required by [upstream](CONTRIBUTING.md#ai-policy).

## Changes and reviews

- When AI helps create a change, add `Assisted-by: <tool>:<model and version>` as a commit trailer. Do not use `Co-Authored-By` for AI. Record human reviews and approvals only when they took place.
- People decide specifications, existing test expectations, new dependencies and published text. Document the basis for changes that alter, remove or weaken existing expectations and commit them separately from implementation.
- Implement from approved specifications. Keep GPL and LGPL source and private information out of implementation sessions. Record sources, revisions, tests run and anything unverified. Keep stricter local requirements in force.

## Use of commercial simulators and other commercial EDA tools

Commercial software licenses may restrict reverse engineering, use of a product to develop competing products, and publication of comparisons and evaluation results.

To avoid license violations, keep development independent and make verification reproducible, this project prohibits the following activities regardless of the license terms of any individual product.

- Running commercial simulators or other commercial electronic design automation (EDA) tools for the purpose of development, investigation, comparison, or verification within this project
- Comparing behavior, performance or results with those of these products
- Reverse engineering these products or investigating how they work internally
- Asking a third party to perform any of the above activities
- Using or posting output or diagnostics from these products

This prohibition also covers third-party results, anonymized excerpts and summaries. Sharing this material through file attachments or external links is also prohibited.

Base implementation and verification on published standards and specifications, minimal examples you create to reproduce the behavior, analytical solutions, independent reference models and [open-source tools approved by the project](docs/OPEN_SOURCE_TOOLS.md).

### Scope and reporting procedures

This policy applies to people and AI during research, development, verification, benchmarking, review and reporting.

Ordinary use of general-purpose software such as spreadsheets and word processors is outside the scope of these rules. Do not use or post output or diagnostics from a covered product, even after copying them into a spreadsheet or another application.

- Commercial EDA tools include commercial solvers and co-simulation tools used to verify electronic designs. These rules apply even in private work and under approved research exceptions. Do not run or compare these products or ask others to do so.
- Do not reverse engineer, decompile, disassemble or inspect their internals.
- Do not use their output or diagnostics. This includes logs, waveforms, images, generated files, measurements, timings and even a pass or fail verdict. Keep these results out of implementation decisions, test expectations, databases, AI inputs, commits, CI and documentation.
- Do not accept this material in issues, pull requests, comments or discussions. If you receive it, do not quote or forward it. Stop any work that would rely on it and request an independent reproducer.
- Cite the relevant clause or specification section and explain it in your own words. Leave results of unknown origin unused and mark the point unverified.

This is a project operating policy. It makes no claim about a product's terms or anyone's license status.
