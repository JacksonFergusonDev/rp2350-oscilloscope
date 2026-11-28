## Git workflow

- Commit and push directly to `origin/main` by default for a single, self-contained change, such as a doc update or a small firmware fix. Check the pull request criteria below before choosing this path.
- Commit completed, coherent changes autonomously using conventional commit messages (`feat(capture): …`, `fix(adc): …`, `docs(analog): …`, `chore: …`). The commit-msg hook validates them.
- Push after each coherent milestone and before ending a development session. The pre-push hook runs during `git push`.
- Don't ask for approval before routine commits, pushes, refactoring, dependency changes or other development work.
- Never force-push, rewrite published Git history, delete remote branches, or perform destructive repository operations.
- Never bypass Git hooks, disable CI, remove failing tests, or weaken verification to make changes pass.
- [PROGRESS.md](PROGRESS.md) is the maintainer handoff, not a log. Anyone opening it should see at once where the project stands and what's next. Keep three things current: the status table by area, the numbered plan to the next milestone (such as validating capture on a dev board, or ordering Rev A) with done steps marked and the current step labelled, and the unresolved items with a recommendation for each. Update it when any of those change, not for routine fixes. Keep longer plans and design decisions in `engineering/` and link to them from the [engineering index](engineering/README.md).

### When to use a pull request

- Use a PR when the change needs verification on a GitHub Actions runner beyond what the local hooks cover. Confirm the checks passed for the latest revision before merging to `main`.
- Prefer a PR when you expect several rounds of iteration, such as bringing up a new peripheral or tuning the trigger. Keep the intermediate commits on the branch and squash-merge the finished work into `main` as one conventional commit.
- Use a PR when the change needs a lasting explanation beyond a commit message: the problem, why you chose the approach, and how you verified it. Document any invariants the change affects, such as pin assignments, the ADC data bus, the sample clock or the capture buffer layout.
- Use a PR when the diff is large or the work is complex, even if it has a single goal.

## Autonomous execution

- Work through the plan in PROGRESS.md without asking for permission at each step.
- Make routine design and implementation decisions yourself, following the decision records. Record major ones as described under Engineering decisions.
- Prefer finished, checked work over partial work.
- Use existing libraries, reference designs and KiCad library parts where they fit, rather than reinventing them.
- Escalate only genuinely blocking ambiguities, choices that are the maintainer's to make (looks, cost trade-offs, schedule), and anything outside the repository that spends money or speaks for the maintainer: orders, quotes submitted in their name, and messages to PCBWay or anyone else.

## Verification

- Run `prek install` in a new checkout or when hooks are missing.
- Let normal `git commit` and `git push` run the checks selected by `.pre-commit-config.yaml`. Pre-commit runs formatters and quick checks, commit-msg validates the message, and pre-push runs slower checks.
- If a hook fails, fix the cause and retry the Git command. If a hook edits files, review and stage the intended edits before retrying the commit.
- Claim hardware behavior (bandwidth, rise time, noise floor, sample rate, current draw) only when it was measured on real hardware, and say which: the dev-board prototype or a named PCB revision, plus the reference instrument and signal source used. Otherwise label numbers as calculated or datasheet values.

## Repository layout

- `engineering/` holds contributor references and the evidence behind decisions: `decisions/` for choices and the reasoning behind them, maintained references (such as the analog front end) at the top level.
- `docs/` is reserved for build and user guides once there is something to build or use.
- `firmware/` (C++ on the Pico SDK) and `hardware/` (KiCad) arrive with the first firmware and schematic work. `scripts/` arrives with the first Python development script, as a uv project (`scripts/pyproject.toml`, ruff, mypy strict, pytest), checked by the hooks.
- Keep trigger, measurement and display-rendering code portable C++ with no Pico SDK calls, so it can be unit-tested on the host and reused if the capture hardware changes (for example a faster ADC or an FPGA front end). Only the hardware layer (PIO, DMA, clocks, drivers) touches the SDK.

## Tooling

- Tooling follows the same patterns as the maintainer's other repositories. Match the existing setup rather than adding alternatives: prek hooks in `.pre-commit-config.yaml`, rumdl for Markdown (not markdownlint), gitleaks, gitfluff for commit messages, zizmor and actionlint for workflows, Renovate for dependency updates, and a uv project with ruff, strict mypy and pytest for Python.
- Pin every GitHub Action to a full commit SHA with the version in a trailing comment, such as `uses: actions/checkout@<sha> # v7.0.1`. Renovate keeps the pins current.

## Engineering decisions

- Record every major engineering decision (a part choice, a design approach, a plan change, a pin map) in its own file in `engineering/decisions/`, and list it in the [engineering index](engineering/README.md). Commit the record with the change it explains.
- Shape each record like the existing ones: a status line with the date, what the design needs, the options considered, the evidence (datasheet document number and section, or the calculation), the decision, and open items.
- Keep the reasoning in the record. Reference docs such as the analog front end, and PROGRESS.md, link to it instead of repeating it.
- When a decision replaces an earlier one, say so in the new record and update the older docs to point at it.

## Licensing

- Code (`firmware/`, `scripts/`) is GPL-3.0-or-later, hardware design files (`hardware/`) are CERN-OHL-S-2.0, and documentation and images are CC-BY-SA-4.0. The texts are in `LICENSES/`, and the README's License section explains the split.
- Start each new source file with an SPDX header, such as `// SPDX-License-Identifier: GPL-3.0-or-later` in C++ or `# SPDX-License-Identifier: GPL-3.0-or-later` in Python. KiCad files carry `SPDX-License-Identifier: CERN-OHL-S-2.0` in the schematic and PCB title block comments.
- Check the license before adapting code from another project. GPL-3.0-compatible licenses (MIT, BSD, zlib, Apache-2.0, GPL-3.0) are fine: keep their copyright notices and cite the source in a comment. Don't copy code under incompatible or unclear licenses (GPL-2.0-only, non-commercial, or no license).

## Writing conventions

- Never hard-wrap Markdown. Write each paragraph and list item as a single line and let the editor soft-wrap. rumdl enforces this (`.rumdl.toml`) and its pre-commit hook joins wrapped lines automatically.
- Write for first-time readers: lead with the answer, say "you", and use no em dashes in prose.
- Quote prices in CAD. Label prices from USD sources as US$.
- README badges are shields.io in `flat-square` style with `labelColor=0f172a` and the orange accent `f97316`, in the centred header block.
- Cite datasheets (document number and section or table) for ADC, op-amp, regulator and MCU facts, and link performance claims to the measurement or calculation behind them.
- This repository is public. Credit PCBWay where their sponsorship applies, but never commit sponsor contact details or private correspondence.
