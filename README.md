# Vehicle Systems Studio

This is a project starter kit. It contains instructions and reference material for developing a Windows simulator. No app, 3D car assets or executable are included.

Source and version history: https://github.com/Jordantmarques/Vehicle-Systems-Simulator (see "Version control" in AGENTS.md).

## Start

1. Open this folder (the one containing AGENTS.md and agents/) in Claude Code or Codex.
2. Start a chat in that folder and paste the first message below. The main thread leads seven specialist roles. If custom profiles are unavailable, the lead can give those same briefs to available agents.
3. Continue in this folder. The project records track progress across sessions. The initial roadmap can grow indefinitely.

### First message

> Read AGENTS.md and PROJECT_PROMPT.md. Act as project lead and delegate to the seven specialist roles in waves. Start ENG-001. Build and test the first interactive R34 engine cutaway. Have the independent reviewer check each deliverable. Record what actually works and leave the next task in project/STATE.md.

### Resume

> Follow AGENTS.md and PROJECT_PROMPT.md. Reconcile project/STATE.md with the current build and review findings. Resume the next unfinished task. Delegate, implement, test, review and update the handoff.

### Add anything

> Follow the standing project instructions. Add [system, vehicle or category]. Demonstrate [driver action and visible outcome]. Preserve existing supported vehicles. Update the affected matrix entries, run regression cases, obtain independent review and record the next task.

### Example request

> Add cooling to the R34. Let me hold the engine under load, watch the thermostat open and follow coolant through the radiator. Compare cold start with warm operation. Keep the existing pressure, torque and brake tests passing. Follow the standing review and handoff process.

## Files

- PROJECT_PROMPT.md is the complete reusable prompt. You can also paste it into another capable coding agent.
- AGENTS.md coordinates the work. The seven project profiles live in agents/ using the [Codex custom agent format](https://developers.openai.com/codex/subagents/). Role boundaries are instructions. They do not impose separate filesystem permissions.
- project/ tracks tasks, decisions, coverage and the proposed reference fleet.
- data/ contains public specification anchors with source links.
- validation/ contains planned checks for the first milestone.
