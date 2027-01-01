# Skill: /ask-advisor

**Scope:** Project-only skill (lives in `skills/`, not in the Freebuff global skills list). Use it to find which global skill fits the task.

## Purpose

To find out which skill to use for the situation you are in. The advisor helps the developer decide which available skill is most appropriate for the current task, in whatever language or technology they are working with.

## The /ask-advisor Framework

### 1. IDENTIFY THE TASK CONTEXT

What task are you performing?

| Task Category | Example Activities |
|--------------|-------------------|
| **Starting a new project** | Setting up the codebase, establishing conventions, initial project structure |
| **Implementing a feature** | Writing new code per a spec, implementing new functions or modules |
| **Reviewing code** | Checking a PR against standards, verifying correctness and resource handling |
| **Refactoring** | Improving existing code structure, encapsulation, reducing dependency coupling |
| **Debugging** | Finding and fixing a bug: crashes, leaks, warnings, logic errors |
| **Researching** | Looking up language/library behavior, standard compliance, platform-specific behavior |
| **Architecting** | Designing module structure, deciding on data structures, resource management patterns |
| **Handoff** | Passing context to another agent, writing up session context |

### 2. MATCH TO THE RIGHT SKILL

The /ask-advisor skill maps tasks to the appropriate skill:

| Task | Recommended Skill |
|------|-------------------|
| New project setup | `/setup-skills` (configure the repo for the other skills) |
| Feature implementation | `/implement` + `/to-spec` |
| Code review | `/code-review` |
| Bug diagnosis | `/diagnosing-bugs` |
| Design decision | `/wayfinder` + `/grill-with-docs` |
| Technical research question | `/research` |
| Passing context to teammate | `/handoff` |
| Quick alignment on decision | `/grill-me` |
| Learning a concept | `/teach` |
| Improving codebase architecture | `/improve-codebase-architecture` |
| Turning questions into a doc to fill in | `/to-questionnaire` |
| Writing agent-facing docs | `/writing-for-agents` |
| Writing a pull request body | `/pr` |
| Building a whole spec in parallel | `/implement-spec` |
| Generating a setup script | `/wizard` |
| Triaging an issue | `/triage` |
| General question about which skill | `/ask-advisor` itself |

### 3. THE /ask-advisor PROCESS

```
1. DESCRIBE: Describe the task you're doing
2. MATCH: /ask-advisor recommends the appropriate skill(s)
3. REVIEW: Read the recommended skill's guidance
4. APPLY: Use the recommended skill for your task
```

### 4. EXAMPLE SESSIONS

#### Example 1: New Project

```
User: "I'm starting a new project for a video editor. What should I do first?"

/ask-advisor: "Start with /grill-with-docs to establish the domain language and glossary, then /wayfinder to map key design decisions."
```

#### Example 2: Bug in Code

```
User: "I'm getting an error I don't understand. What skill should I use?"

/ask-advisor: "Use /wait-what to get the error explained in plain English, then /diagnosing-bugs to systematically find and fix the root cause."
```

#### Example 3: Code Review

```
User: "I have a PR that needs review. What should I focus on?"

/ask-advisor: "Use /code-review: check correctness, resource and memory handling, error paths, ownership, and conformance to the project's conventions."
```

#### Example 4: Learning a Concept

```
User: "I need to understand pointers for my code."

/ask-advisor: "Use /teach with a lesson structure that starts with the basics and builds up with practice."
```

#### Example 5: Research question

```
User: "Is this standard behavior or an implementation detail?"

/ask-advisor: "Use /research to look up the behavior from primary sources (language standard, official docs)."
```

### 5. TASK QUICK REFERENCE

| If you want to... | Use this skill |
|-------------------|---------------|
| Set up a repo for the skills | `/setup-skills` |
| Set up new project | `/grill-with-docs` (start with domain modeling) |
| Implement feature test-first | `/implement` + `/to-spec` |
| Review code for standards | `/code-review` |
| Diagnose a hard bug | `/diagnosing-bugs` |
| Research a technical question | `/research` |
| Design module structure | `/wayfinder` |
| Hand off to another agent | `/handoff` |
| Quick decision alignment | `/grill-me` |
| Learn a concept | `/teach` |
| Improve codebase architecture | `/improve-codebase-architecture` |
| Explain an error in plain words | `/wait-what` |
| Write a PR body | `/pr` |
| Build a full spec at once | `/implement-spec` |
| Generate a setup script | `/wizard` |
| Triage an issue | `/triage` |
| General question about which skill | `/ask-advisor` itself |

## Language-Aware Guidance

- **Detect the language and toolchain first.** Read the repo manifests and build files (for example `package.json`, `pyproject.toml`, `Cargo.toml`, `go.mod`, `*.csproj`, `pom.xml`, `CMakeLists.txt`, `Makefile`, `build.bat`) and the existing code style.
- **Use the project's own conventions.** If there is no existing code, use the standard conventions of the chosen language.
- **Dive deep into the language.** Recommend skills and checks that exploit the language's idioms and strengths. For example: in Rust lean on ownership and the borrow checker; in Python on clear modules, generators, and context managers; in Go on interfaces and explicit error returns; in C on structs, explicit ownership, and sanitizers; in JS/TS on async/await and module boundaries.
- **Never assume a language.** When you discuss a task, reflect the actual stack in front of you and its tools (build, lint, typecheck, test).
- **Be direct.** Give the shortest skill path that solves the user's situation, and name the reason.

## Verification

- [ ] Task context is accurately described
- [ ] Recommended skill matches the task
- [ ] Skill documentation is accessible and readable
- [ ] The recommended skill provides actionable guidance
- [ ] Advice uses the actual language and toolchain of the project, not a default language
