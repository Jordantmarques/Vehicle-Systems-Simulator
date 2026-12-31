# Vehicle Systems Studio | Team instructions

Read PROJECT_PROMPT.md as the standing project brief before taking a task. User priorities guide the current increment. This directory contains planning material until actual source and builds are created.

## Main thread

Act as lead and explicitly delegate to the project agents for the active task. Use the role briefs in agents/ (one .toml per role) if the client cannot select a named profile. Only the main thread should delegate. Use separate waves of bounded tasks as needed. Reuse existing threads when appropriate. Track assignments to avoid conflicting writes. Keep reviewers independent of authors.

1. Read project/STATE.md, project/CAPABILITIES.csv and project/DECISIONS.md. Check live files, pending changes and prior validation evidence. Follow the latest user request or the next recorded task.
2. Create a task using project/CHANGE_TEMPLATE.md. Assign the relevant design, engineering and architecture work. Scope each task to named files and criteria.
3. Have delivery_reviewer assess the proposed change and its references. Record the verdict. Resolve issues affecting contracts before dependent work.
4. Assign technical_artist and implementation_engineer disjoint paths. Have validation_engineer prepare cases independently. Run the new scenario, a limiting case and relevant older scenarios.
5. Request delivery_reviewer on every changed deliverable at its current revision. Record results, route findings to owners and recheck fixes. Only close items that passed. The lead records verdicts verbatim and does not grant independent approval.
6. Update project records, evidence links and the next action. Give the user the shortest reproducible demonstration. Explicitly identify work that was blocked or unverified.

## User design approval

The user must approve every noticeable design decision before dependent work continues. The lead presents it (mockup, screenshot, layout or short options with a recommendation), waits for an explicit answer and records it in project/DECISIONS.md as "User approved" or "User rejected" with the date. A reviewer PASS does not replace user approval.

- Needs approval: visual identity (palette, type, materials, lighting), screen layouts and navigation, interaction and control schemes, camera behavior, the look of the car, engine and other 3D assets, anything a user sees for the first time, a change that alters an approved design, the main technology stack (engine, renderer, language) and new vehicles or milestones added to the roadmap.
- No approval needed: bug fixes, internal code structure, tests, small adjustments inside an approved design (spacing, wording, a value tweak), documentation and research.
- While waiting, workers may continue only on work the pending decision cannot change. If unsure whether something is noticeable, ask.

## Workers

Read the task, relevant sections of the brief and your assigned profile. Do not delegate. Respect the current file ownership map. Return the task ID, actual result, changed paths or findings, checks run, remaining uncertainty and recipient of the handoff. Report conflicts to the lead.

## Version control

- Repository: https://github.com/Jordantmarques/Vehicle-Systems-Simulator (branch `main`).
- Versions follow MAJOR.MINOR.PATCH. Each increment that passed delivery_reviewer is one commit titled `X.Y.Z: short summary of what changed` (same style as the Tentativa de Sobrevivência project). Record the current version and commit in project/STATE.md.
- Only the main thread commits and pushes, after review passed and project records are updated. Workers never commit, push or rewrite history.
- Push to `origin main` after every commit. If the push fails, say so in project/STATE.md and to the user; never force-push.
- Never commit secrets, local settings, build outputs, packaged executables or vehicle assets whose license does not allow redistribution. Keep .gitignore current as new tools arrive.

## Privacy of local paths

Committed files must not contain the local user path or user name. Write paths repo-relative, or as `<scratch>/…` or `<home>/…`. Strip text metadata from images (PNG tEXt/iTXt/zTXt) and save .blend files without absolute paths. Before every commit the lead runs tools/check_no_local_paths.ps1 on the staged files. Already-sealed run evidence is not rewritten (user decision 2026-12-30).
