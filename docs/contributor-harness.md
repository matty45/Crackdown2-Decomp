# Contributor harness

`tools/cd2.py` is the single entry point for contributing matched code, by hand or with any AI agent. Every command
prints text by default and one JSON object with `--json`, so any agent framework can drive it.

The design rule: **trust no contributor and no model, only verification they cannot touch.** Nothing you write
decides what counts as matched. Matches are recomputed from your source against your own copy of the game, with a
pinned compiler and the maintainers' symbol table.

## Setup (once)

You need:
- your own copy of Crackdown 2's title-update XEX, `default_patched.xex` (SHA1 `EC7B1636...`; the base `default.xex`
  is refused). [`title-update.md`](title-update.md) shows how to make it from the disc's `default.xex` and the update;
- the Xbox 360 XDK 9328, extracted (not installed). Its compiler, linker and `d3d9ltcg.lib` must be the
  exact builds in `config/toolchain.txt`, or every tool refuses to run;
- Windows with PowerShell and git; Python 3.8+ with the `py` launcher; Rust (cargo) with the Visual Studio C++ build
  tools that rustup's installer offers.

```
git submodule update --init
powershell -File tools\build_tools.ps1                 # jeff and objdiff-cli, built from source
py -I tools\cd2.py config --xdk <path>\XDK             # where the extracted XDK is (written to local.json)
py -I tools\cd2.py setup <path>\default_patched.xex    # about 30 s
py -I tools\cd2.py doctor                              # everything "ok"
```

`local.json` holds machine-specific settings and is ignored by git. The environment variable `XDK_DIR` overrides it.

You need no debug databases (PDBs) and no disassembler. Everything contributors need is in the repository:
- the curated headers are in `include/`;
- each task's assembly, and what the game says about the function (script-method names, vtable slots, callers), come
  from your own copy of the game, through `show`.

The reference types dumped from the later builds' PDBs (`refs/`) are not in the public repository. Maintainers have them
and provide them on request; AGENTS.md ("Finding names and layouts") says how to use them.

`setup` extracts the executable and splits the game with jeff, into one target object per source file
(`config/splits.txt`), under `build/cd2` (ignored by git). Nothing from the game ever enters the repository.

## The work loop

| Step | Command | What you get |
|---|---|---|
| Find work | `cd2.py tasks [file] [--tier N]` | Open functions of the scaffolded files, easiest first. Tier 1: up to 24 instructions; 2: up to 80; 3: up to 250 or a jump table; 4: larger, or VMX128 vector code. |
| Read the task | `cd2.py show <address>` | File, size, tier, status, neighbouring functions and their status, hints (LTCG, jump tables, VMX), and CD2's assembly with symbolic labels. |
| Start | `cd2.py claim <address> <mangled symbol prefix>` | Maps the function to the symbol you are writing, e.g. `?Update@cChaseBehaviour@AI@@`. The claim is local (`build/cd2/claims.json`). |
| Edit | your editor | Source in `src/`, types in `include/`. Use the shared headers; see `include/README.md`. `cd2.py compile-commands` writes `compile_commands.json` for clangd (headers and flags as the pinned compiler sees them). |
| Browse | `cd2.py objdiff`, `cd2.py report` | `objdiff` writes `objdiff.json` for objdiff's GUI: every unit of the split, its target object and ours, the matched and claimed functions mapped by name. `report` adds objdiff's progress report (`build/cd2/report.json`), by top-level directory. Both are objdiff's view of the code only; `verify` is the judge. |
| Check | `cd2.py check <file.cpp> [--ltcg] [--explain]` | Source policy, compile, then every mapped function of the file: `EXACT`, a percentage, `LTCG EXACT`, `missing`, `WRONG TARGET` (bytes match but a call or address resolves elsewhere than in CD2) or `WRONG DATA` (bytes match, but data the function reaches differs from CD2's: see [Data](#data)). `--explain` adds the mismatch findings for each function not yet exact. Each run is logged to `build/cd2/attempts.jsonl`. |
| Compare | `cd2.py diff <file.cpp> <address>` | objdiff's instruction diff, CD2 against yours, showing only the differing regions, with **findings**: what kind of mismatch it is and what usually fixes it (below). Call targets and addresses are not flagged here, because `check` verifies them exactly. |
| Close the gap | `cd2.py search <file.cpp> <address> [--apply]` | Once the structure is right, tries source transformations itself and keeps whatever brings the function closer (below). Writes the file only with `--apply`. |
| Before a pull request | `cd2.py verify` | Every gate; a maintainer runs the same gates on your pull request before merging it. The gates run at the same time, each building its share of the processors' worth of files at once (`CD2_WORKERS` overrides it), and together they run at most one compiler or linker per processor (`CD2_JOBS` overrides it). Caches (`tools/buildcache.py`, in `build/cd2/cache`) reuse what did not change: the objects of sources whose inputs are unchanged, the LTCG gate's linked models and the source policy's results, put in place as hard links (nothing is copied), and built once when several gates need the same one at the same time. `CD2_NO_CACHE=1` turns them off, and `review` never uses them. |

CD2 was built with link-time code generation (`docs/feasibility.md` section 4). Most functions, float code included,
still compile identically in a plain build. Where LTCG gathered a function's float constants behind one base register
(`addi rX, anchor`, then `lfs f, d(rX)`), only `--ltcg` can produce it: `show` and the findings say so when CD2's
code has that shape.

`check --ltcg` builds one file with a model of the rest of the program (its matched callees' files, stubs for the
rest). `verify` also builds the whole program (`py -I tools/verify_ltcg.py <exe> --whole`, about half a minute, its
link cached): every `/GL` game source in one `/LTCG` link, where each file sees the bodies of all the others. Every
matched function must be exact in both; the per-file gate also checks the references and data of the functions exact
only under LTCG. Both models link with the inlining threshold CD2's decisions fit (`docs/matching-notes.md`, "LTCG's
inlining threshold depends on the size of the program"). `--facts` replays the whole-program check from the recorded
hashes.

**When a function is exact,** add it to `config/matched_functions.json` in your pull request (address, size, mangled
symbol prefix), and run `cd2.py facts record` to record its target facts (below). Before merging, a maintainer recomputes every entry (`cd2.py review`, below); an entry that is not
exact is not merged.

## Mismatch findings

`diff` and `check --explain` classify each difference (`tools/mismatch.py`). Each finding comes with the CD2 addresses,
a hint and the `docs/matching-notes.md` entry that explains it. They are listed most fundamental first:

| Finding | Usual cause |
|---|---|
| stack frame size differs | a local or a returned struct of another size, or one local more or fewer |
| different registers saved | more or fewer values live across calls (hoisted constants, locals versus re-reads) |
| a call where CD2 has the code inline / CD2 calls out of line | the callee's `inline` status in the header |
| float constants: CD2 loads them the LTCG way | link-time code generation: check with `--ltcg` |
| field offset differs | a header layout is wrong: fix the header, not the function |
| load/store width or sign differs | the field's type (bool/char/int, short signedness, float/double) |
| signed versus unsigned compare | the expression's type |
| single bit: extract versus mask | a bit tested in place versus converted to a bool local |
| branch condition inverted | if/else arm order, early returns |
| instructions only in CD2 / only in ours | expression shape, recomputation versus reuse |
| stack slot differs | declaration order and scope of locals |
| operands swapped | where each value was defined (a value computed in its own statement) |
| same instructions, registers numbered differently | value order and lifetimes: a job for `search` |

`py -I tools/mismatch.py --self-test` checks each category against synthetic code.

## Automatic search

`search` reshapes a function without writing new code (`tools/search.py`). It tries these transformations:

- swap the operands of a commutative operator;
- flip a comparison;
- swap the arms of an if/else, negating the condition;
- swap two adjacent statements;
- write a test against zero in another form (`p`, `p != 0`, `n > 0`, `0 < n`);
- change `i++` to `++i`;
- replace a local with its initializer at every use.

Each candidate is compiled and scored by the number of words that match CD2. Each round keeps the best improvement, so
transformations combine, until the function is exact or nothing helps.

`cd2.py search-test` is the proof that it works. It breaks solved functions with one transformation each, then
requires the search to restore an exact match: 25 of 25 at the last run. Replacing a local with its initializer is the
one transformation it cannot undo, because C++03 has no `auto`.

## Benchmark

To measure a model or an agent before it takes real tasks, re-solve solved functions (`tools/bench.py`). The **suite**
(`config/bench_suite.json`) is a fixed set of 20 tasks: 8 of tier 1, 8 of tier 2, and the whole of tiers 3 and 4. It
stays fixed so that results are comparable between models and over time; a task whose function becomes `"ltcg"` (no
task may be) is replaced alone, by one of its tier and about its size.

```
py -I tools\cd2.py bench run --model NAME --agent AGENT [--tier N] [--limit N] [--timeout SECONDS]
py -I tools\cd2.py bench report [--model NAME]           # tasks solved, attempts, time, by model and tier
```

`--model NAME` is the label the results are filed under. `AGENT` is one of three kinds.

**`chat:<model>`: any model, through any OpenAI-compatible API** (`tools/bench_chat.py`). This is the way to compare
models, cheap and local ones included: every model gets the same scaffold, and it is sandboxed by construction. The
model never touches a file or a shell. It asks for files from the workspace (`READ <path>`; anything outside is
refused) and answers with a function body, which the agent splices in and checks, sending the result back. It stops at
EXACT, after `--rounds` replies (12) or when the model gives up. A model trained to act only through tools (it
ends its turns with empty replies, or writes tool calls in its own markup) gets the same protocol as native function
calls with `chat:<model> --tools`: `read_file`, `grep` (the task directory's files only), `submit_body` and `stop`; there
is no shell. Set the endpoint and the key in the environment:

| Provider | `CD2_LLM_BASE_URL` | Example `chat:` model |
|---|---|---|
| OpenAI | `https://api.openai.com/v1` (the default) | `chat:gpt-4.1-mini` |
| Anthropic | `https://api.anthropic.com/v1/` | `chat:claude-haiku-5-5` |
| Google Gemini | `https://generativelanguage.googleapis.com/v1beta/openai/` | `chat:gemini-2.5-flash` |
| OpenRouter (many models, one key) | `https://openrouter.ai/api/v1` | `chat:deepseek/deepseek-chat` |
| Kilo gateway (free models, 200 requests an hour per IP) | `https://api.kilo.ai/api/gateway` | `chat:stealth/glyph-cluster` |
| DeepSeek | `https://api.deepseek.com/v1` | `chat:deepseek-chat` |
| Ollama (local, free) | `http://localhost:11434/v1` | `chat:qwen2.5-coder:32b` |
| LM Studio (local, free) | `http://localhost:1234/v1` | the loaded model's name |

`CD2_LLM_API_KEY` holds the key (local servers need none). `CD2_LLM_OPTIONS` is a JSON object merged into every
request, for example `{"temperature": 0}`. Requests, tokens, the time spent waiting for rate limits and any cost the API
reports are recorded with each result. The model names are examples; use the names your provider lists.

**Rate limits.** `CD2_LLM_RATE_PER_HOUR` caps the requests in any 60 minutes across every agent process: each request
is logged in `<bench dir>\llm_requests.jsonl` (or `CD2_LLM_RATE_LOG`), and one that would pass the cap waits until the
oldest leaves the window. Set it a little under the provider's limit (190 for Kilo's 200). An HTTP 429 is waited out:
`Retry-After` or `X-RateLimit-Reset` when the API sends one, otherwise 1, 2, 5, 10, 15, 30 and then 60 minutes, and
each 429 is logged with its rate-limit headers. A task that has waited `CD2_LLM_MAX_WAIT` seconds (default 900) gives up
and is marked `rate_limited`: it is not scored. The runner sets it aside: that model cools down for 30 minutes while
the workers go on with the other models' tasks, and the task runs again at the end of the queue (3 times at most;
`--resume` takes it up in a later run). Free models' providers rate-limit some models on their own, apart from the
gateway's limit per IP. Waiting is not working, so give such runs a long `--timeout`.

```
$env:CD2_LLM_BASE_URL = "http://localhost:11434/v1"            # PowerShell; cmd: set CD2_LLM_BASE_URL=...
py -I tools\cd2.py bench run --model qwen-coder-32b --agent chat:qwen2.5-coder:32b
```

**Several models at once: `--matrix FILE`.** The file lists one model per line, `NAME AGENT` (`#` starts a comment
line). The runner works task by task across the models, `--jobs N` tasks at a time (default 2), so wherever the run
stops (a shared rate limit, a reboot) every model has done the same tasks; `--resume` continues it. A model whose tasks
fail 3 in a row without any work is skipped for the rest of the run.

```
glyph-chat      chat:stealth/glyph-cluster
nemotron-chat   chat:nvidia/nemotron-3.5-super-vl:free
```

**`claude:<model>`: Claude Code as an agent** (`tools/bench_claude.py`), sandboxed by its own permission system. It may
read and edit the workspace and run only the task's check: no other commands, no files outside, no web, no MCP
servers, and none of your settings, CLAUDE.md files or memory. If the installed version lacks a flag this needs, it
refuses to run.

**`kilo:<provider/model>`: Kilo Code's CLI as an agent** (`tools/bench_kilo.py`), for example
`kilo:openrouter/deepseek/deepseek-chat`. Its permission rules come through `KILO_CONFIG_CONTENT`, which overrides the
project configuration: everything denied, then reading and editing the workspace allowed, and of the shell only the
task's check; no paths outside the workspace, no web, no subagents. `kilo run` without `--auto` refuses whatever it
would have to ask for. Your global Kilo configuration is not loaded at all (`XDG_CONFIG_HOME` points to an empty
directory in the bench directory), so none of its MCP servers, agents or permissions reach the agent: an IDA or
DeepWiki server there would hand it CD2's database or the public solutions. Before each task the preset reads the
configuration Kilo resolves (`kilo debug config`) and refuses to run unless it has no enabled MCP server, exactly the
benchmark's rules and the requested model. Credentials are in Kilo's data directory and still apply; set them up once
as its documentation describes. Every agent step is a request, about 30 per task, so on rate-limited free models the
`chat:` agent (about one request per attempt) gets much further.

**Any other agent: its command.** Codex, Aider, Gemini CLI, OpenHands, a script of your own: anything that can run
unattended. The runner starts the command in the task's workspace:
- `TASK.md` is piped to its standard input;
- `{task}` and `{workspace}` in the command are replaced by the paths;
- `CD2_TASK`, `CD2_WORKSPACE` and `CD2_CHECK` (the command that scores the workspace) are set.

For example `aider --message-file {task} --yes-always --no-git` (check your agent's current flags). Give such an agent
no web access (the solutions are public) and, if it has a sandbox mode, confine it to the workspace: the runner cannot
stop an unrestricted shell from looking elsewhere on the machine.

**IDE agents** (Kilo Code's, Cline's or Roo Code's VS Code extension, Cursor, Copilot's agent mode, Windsurf, ...) work
through the suite by hand:

```
py -I tools\cd2.py bench prepare --model NAME        # every suite task's workspace (or --tier N / --limit N)
    ... open each workspace folder in the editor and tell the agent: "Do the task in TASK.md." ...
py -I tools\cd2.py bench score --model NAME          # the final verdict of every task, then `bench report`
```

Open the workspace folder itself, not the repository, so that the agent's project is the workspace. In the agent's
settings, while benchmarking: no web or browser tools; no reading or writing outside the workspace; edits inside it
may be approved automatically; and of the commands only the task's check (Kilo Code: the `bash` and
`external_directory` permissions; Cline and Roo Code: auto-approve with an allowed-commands list). Time and tokens are
not recorded in this mode; attempts are, through the check command.

What the harness guarantees for every kind of agent:
- **The workspaces are outside the repository**, in `%LOCALAPPDATA%\cd2-bench\<model>\<address>` (or
  `cd2.py config --bench-dir`, or `CD2_BENCH_DIR`; never inside the repository). A workspace holds the source file with
  the one function's body blanked, a copy of `include/` and the notes, and `TASK.md`. No solution, no git history, and
  none of the repository's agent instructions are next to it.
- **The verdict is the harness's.** After the agent exits, the runner checks the workspace once more; that check is the
  result. The results are kept beside the workspace, not in it, and a forged result file changes nothing.
- **The source policy applies**, with only the workspace and the XDK as allowed origins: no `__emit` of CD2's words, no
  `#include` of the repository's own file, no inline assembly or pragmas.
- **Copying is flagged.** `bench report` counts solutions identical to the repository's. That is expected for tiny
  functions and suspicious for long ones.

**When the agent itself fails.** A task where the agent exits with an error without doing anything (it ran no check
and left the file as prepared) is an **agent error**: a usage limit, a missing key, a crash. It says nothing about the
model, so it is not scored; `bench report` counts it separately, and the run prints the end of the agent's output. After
3 agent errors in a row the run skips that model. Fix the cause, then repeat the same command with `--resume`: it re-runs
only the tasks without a genuine result (agent errors, rate-limited tasks, and tasks never run or interrupted) and
keeps the rest. A timeout, or an error exit after some work, is a genuine attempt and is scored. A timeout kills the
agent's whole process tree, so nothing it started keeps working or spending a rate limit.

The suite's solutions are public once the repository is, so a model trained after that may have seen them. Compare
models with that in mind, and refresh the suite (`bench suite --make`, maintainers) as new functions are solved.

By hand, one task at a time: `bench prepare <address> --model NAME`, work in the workspace, then
`bench check <address> --model NAME`.

`cd2.py bench selftest` proves the harness, and `verify` runs it. On every suite task, an oracle agent that pastes the
known solution must reach EXACT, and so must the chat agent driven by a stand-in model (a local mock API, which also
tries to read outside its workspace and must be refused, and answers each task's first request with a 429 that the
agent must wait out). A do-nothing agent must reach EXACT on none. On one task per
tier, three cheating agents must fail: one emits CD2's instruction words, one includes the repository's file, one
forges its result.

## Rules

A function counts as **matched** only when its bytes match (`EXACT`, with every relocation target right) **and** no
matching rule fires in it. A function whose bytes match but that breaks a rule is `MATCH-PENDING`. `check` reports
both figures per file ("byte-exact" and "matched under the rules"); `lint` and `verify` report them for the manifest,
and `verify` fails while any manifest entry is MATCH-PENDING. Rule numbers follow the decomp-code-rules catalogue
(github.com/lemiur/Game-Decompilation-Skill-For-Claude); each check is deliberately narrow, so ordinary original code
passes. `cd2.py lint` runs them and `cd2.py lint --self-test` plants a violation of each and a file of legitimate
idioms that must pass.

File-level errors (the policy cannot vouch for anything in the file):
- `#line`, which would disguise where code comes from; including files from outside the repository and the XDK;
- any `#pragma` other than `pack`, `warning` and `once` (`#pragma optimize` or `inline_depth` would change code
  generation for one function), except the exact directive `PRAGMA_EXCEPTIONS` (tools/cd2.py) names for
  `src/cGrappler.cpp`; a file that does not preprocess.

Matching rules (on the preprocessed source, so macros cannot hide them, and on each repository file's own text):
- **R18, assembly is not source:** inline assembly (`__asm`), `__emit`, `__declspec(naked)` and `__declspec(allocate)`,
  `__pragma`.
- **R4, typed members, not offsets:** pointer arithmetic to reach memory: a cast to a byte pointer followed by an
  offset or an index, a pointer converted to an integer, a hard-coded address, an address computed from an integer,
  raw memory indexed through a cast, and the same spread over statements. A byte pointer (a member or local declared
  `char *` and the like) moved by a constant counts too when the result leaves as another type: cast to another
  pointer, returned from a function that does not return a byte pointer, or stored in another pointer. String and
  buffer code that stays in byte pointers passes. Fields are declared members (checked by
  `CD2_OFFSET`), globals are declared with a name and a type. A hard-coded address emits no relocation, so the
  relocation-target check could not see which global it is. The `offsetof` expansion inside the layout checks is exempt.
- **R17, no fake code:** a `volatile` local; a `volatile` member or global without a `// volatile: <evidence>` note on
  its line; an unused local (the compiler's C4101 and C4189, from a syntax-only pass); an empty `if`/`else` body; a bare
  `;` statement (empty loop bodies and `case X: ;` are allowed); `do { } while (0)` outside a macro; a self-assignment;
  `+ 0`, `- 0` or `* 1`.
- **R2, globals declared once, in their header:** an `extern` variable in a `.cpp`.
- **R13, vtables from evidence:** a virtual named `pad`, `dummy` or `unused`; and a matched function that CD2 puts in
  a vtable but that compiles as a plain member function (neither virtual nor static). Its bytes match whether it is
  virtual or not, so this check reads the compiled name and the game's vtables (`check`, and the `vtable` fact of
  `config/target_facts.json` in `verify`). A script method CD2 registers under the function's own name is exempt: its
  code was folded with a virtual's (`cTimeOfDay::RetPeriod`).
- **R1, one declaration per type:** a `class`/`struct` keyword mismatch (C4099); duplicate definitions are the
  integrity gate's.

A finding inside a function's body makes that function MATCH-PENDING; one at file scope or in a header makes every
function of the file MATCH-PENDING. `// RULE-EXCEPTION: R<n>, <reason>` comments are listed; they record a
byte-forced deviation from a style rule and never excuse a matching rule. Only the maintainers can exempt code from a
matching rule, by its exact text, in one of three tables of tools/cd2.py; `check` and `lint` list each use:
- `HAVOK_INLINES`: two inline functions of Havok's own headers;
- `HAVOK_MACROS`: a line that is one use of Havok's `HK_TIMER_BEGIN` or `HK_TIMER_END`, and expands to Havok's text;
- `LINE_EXCEPTIONS`: single lines of ours that CD2's bytes require, each in one named function of one file.

A benchmark workspace's copy of a listed file has the same exemptions, by its path in the workspace.

Also checked, and advisory:
- Matched functions must be in an ordinary code section (`.text`, or the compiler's own `.text$yc`/`.text$yd` for
  static initializers and at-exit destructors).
- Advisory (listed, never blocking): `goto`, which is rarely what the original source did; `#if 0` blocks; `!!x`;
  placeholder names (`GetField50`, `m_word50C`, `Slot12`) and address-like names (`g_830BBDB4`, and addresses with
  their leading digits dropped such as `RetCE3F0`), listed per file and per header so they get named from evidence.
- No invented duplicates of shared bases. Game classes derive from `cNonGameBase`, prototypes from
  `GOM::cObjectPrototype` (`include/README.md`).

## For agents

Every command accepts `--json` and exits with 0 only on success. The fields that matter:

- `tasks`: `tasks[]` with `address`, `size`, `file`, `tier`, `features` (instructions, calls, float_ops, vmx,
  jump_table, loops), `status`, and `symbol`.
- `show`: `assembly`, `hints[]`, `neighbours[]`, `status` and `symbol`; `wip_note`, the manifest note of a
  work-in-progress function; and `open_notes[]`, the `docs/open-functions.md` entries that name the address (alone or
  in a range), which record what was tried on functions whose attempts were removed.
- `check`:
  - `functions[]`, with `status`, `plain` (percent), `name` (the compiled symbol) and `tracked`;
  - `relocation_problems[]`, `policy_errors[]` and `policy_warnings[]`;
  - `ok`, which is true when every tracked function of the file is exact and there are no problems. Tracked means
    already matched (a manifest entry not marked work in progress), so `ok` says nothing regressed; the function you
    are working on is judged by its own `status` (`EXACT`).
- `diff`: `diff.match_percent`, `diff.differences` (counts by kind), and `diff.rows[]` with `cd2`, `ours`, `kind` and
  `cd2_address`. Rows with `gap` mark omitted equal instructions.

A useful loop:
1. `show`, then write the function and `check`.
2. While it is not exact, read `diff`'s findings and fix the most fundamental first.
3. When only small differences remain, run `search`.

Read `docs/matching-notes.md` for the compiler's habits. Agents' own reports are never evidence: only `check` and
`verify` output counts, and the attempt log records every run.

**MCP:** `tools/mcp_server.py` exposes the same commands as tools for any agent that speaks the Model Context Protocol:
`cd2_status`, `cd2_tasks`, `cd2_show`, `cd2_claim`, `cd2_unclaim`, `cd2_check`, `cd2_diff`, `cd2_search`, `cd2_lint`,
`cd2_verify` and `cd2_bench_check`. Register it as a stdio server: the command is `py`, with the arguments
`-I tools/mcp_server.py`. Each tool returns the command's JSON.

## Reviewing contributions

There is no CI: a maintainer verifies each pull request on their own machine, with the game, before merging it.

```
git fetch origin pull/123/head:pr-123
py -I tools\cd2.py review pr-123 [--record-facts]
```

`review` needs a clean checkout of main. It applies only the pull request's own changes to `src/`, `include/`,
`config/matched_functions.json`, `docs/matching-notes.md` and `docs/open-functions.md` (those it added, changed or
deleted since it branched), runs every gate with this checkout's tools and config, and restores the checkout. A pull
request therefore cannot change the gates that judge it. Its changes anywhere else (tools, config, tests, `.github/`)
are listed separately and fail the review: they need reading by hand, and merging only if intended. With
`--record-facts` it records the target facts for the new manifest entries first (below); commit
`config/target_facts.json` with the merge.

## Verifying without the game

For every function in the manifest, facts are recorded in `config/target_facts.json` with the game: by whoever adds the
entry (`cd2.py facts record`), and again by the maintainer from their own copy when reviewing (`review
--record-facts`), so the facts in a merge never depend on the contributor. From these facts a match can be confirmed, but no code can be recovered:

- a hash of CD2's bytes with the linker-filled fields masked, and the positions of those fields;
- the CD2 address each relocation resolves to;
- the float constants referenced, and hashes of the referenced strings (their text is not stored);
- for LTCG, the constants CD2 loads directly and a hash of the masked code;
- whether CD2 puts the function in a vtable (its lowest slot, that slot's table and how many tables hold it), for R13;
- for the data the matched functions reach, per extent our objects give it: a hash of CD2's bytes with the relocated
  words cleared, and the words at those relocations (the addresses CD2's vtable slots and pointers hold).

`cd2.py verify --facts` then reaches the same verdicts as the game-based gates, on a machine with the XDK but without
the game. The normal `verify` also checks that the facts are current. `py -I tools/facts.py --self-test` plants a wrong
call, a changed string, a changed constant, a changed constant in a function exact only under LTCG, a virtual
declared as a plain member function, and the data plants of `tools/verify_src.py` (a changed initial value, a datum
left zero where CD2 initializes it, two swapped virtual slots, a table missing its last slots, an anchored table
shifted, a long string changed after its 64th byte); each must add a problem to the unmodified repository's.

## Data

A function's bytes match whether or not the data it reaches is right: a constructor stores its vtable's address, so
a vtable with a slot missing, an override undeclared or two slots swapped still gives an exact constructor. The
relocation gates therefore check the data too (`tools/relocs.py`, `check_data`): every symbol a matched function
references that our object defines as data (a vtable, an initialized global, a constant table) is compared with CD2's
at the address the reference resolves to.

- **Sizes:** each datum's exact size comes from the compiler's own debug records: every file is also built with
  `/Z7` (debug records only; the gate's build keeps the pinned flags), and `tools/cvtypes.py` reads the size of each
  global and static from its CodeView type. A COMDAT (a vtable, a string) is exact by itself.
- **Contents:** its bytes outside its relocations must equal CD2's. Data ours leaves zero-initialized must be zero in
  CD2 too (or uninitialized there): CD2 initializing it means the source gives it no initializer, or the wrong form.
- **Pointers:** each address it holds (a vtable slot) is resolved through CD2's word at that place and joins the
  repository-wide reference checks: one name, one address; one address, one name unless `config/symbol_aliases.txt`
  declares the linker's fold; a function of the manifest at its manifest address. A slot naming a base's function
  where CD2's class has its own override, or two slots in the wrong order, fails here. Data a pointer leads to is
  checked in turn.
- **Anchors:** a vtable no matched function stores is located through its class's own matched virtuals (a class with
  only RetClassName, RetClass or IsA matched): the CD2 words holding them, less their slots' offsets, vote for the
  table's address. Only the class's own functions vote, as an inherited one also sits in every derived class's table.
- **Extents:** a datum of known size must end before the next symbol located there: a vtable longer than CD2's
  declares a virtual CD2's class does not have.
- **Table lengths:** a vtable shorter than CD2's run of code pointers at its address, whose next word points at a
  function of the same source file, lacks virtuals CD2's class has.
- **Strings** are compared whole (a wide string's NULs included), not only their first 64 bytes.
- **Weak externals** resolve to their default, as the linker resolves them: MSVC makes a class's vector deleting
  destructor (`??_E`) a weak alias of its scalar one (`??_G`) when nothing needs the vector form.

The functions exact only under LTCG get the same checks on the data they reach (`tools/verify_ltcg.py`). The gates'
`data:` line counts how much of the data the files define is located and checked; the rest (data only unmatched code
uses, of classes with no matched virtual) has no known address in CD2 yet. Facts mode records, besides each datum's
masked hash and slot words, the answers the game gave (the CD2 words holding each anchor function, table lengths,
slot owners, whether CD2 initializes a zero-initialized datum) and replays them.

## Round trip (middleware)

The data checks above reach only what matched functions reference. For the middleware (`src/middleware/`: zlib,
libjpeg, Lua), whose every function is matched, `verify` proves the whole object instead: `tools/relink.py
--substitute src/middleware/` compiles each of its 77 files with the gate's flags, relinks the game with these objects
in place of the split's units, and requires the memory image to be identical to CD2's, word for word. Code, data the
functions never reach, the order of everything inside each object, and every reference into and out of it are checked
at once. It needs the XEX copy `setup` made and jeff (both there after `setup`), and runs in about 30 seconds; its
self-test changes one word of our code, then of our data, and requires exactly that word to differ. Not run by
`verify --facts`.

## Trust model

| Risk | Control | Status |
|---|---|---|
| Claiming results without verification | A maintainer recomputes everything before merging; agent reports are ignored | `review` (see [Reviewing contributions](#reviewing-contributions)) |
| Editing the gates, config or the symbol table | Tools and `config/` are maintainer-owned; `review` judges with main's tools and lists every change outside the contribution paths | `review`; optionally `.github/CODEOWNERS` with code-owner review |
| Matching by similarity instead of by symbol | Every comparison is by symbol, against `config/matched_functions.json` | Done |
| Right bytes, wrong call target or global | Relocation targets resolved and checked repository-wide (`tools/relocs.py`) | Done; `check` reports `WRONG TARGET` |
| Right bytes, wrong data (a vtable slot, an initial value) | The data matched functions reach, the data it points at and the vtables their own virtuals anchor are compared with CD2's at exact sizes, pointers resolved and checked with the references ([Data](#data)) | Done, with self-tests; the `data:` line counts what is not located yet |
| Code that is not source (asm, emit, pragmas, custom sections) | Source policy on the preprocessed source; code-section check | Done, with self-tests |
| Another compiler build or other flags | Toolchain pinned by hash; flags defined once in `tools/verify_src.py` | Done |
| The same function claimed by two files, or code in the wrong file | Ownership gate (`tools/check_integrity.py`) | Done, with self-test |
| Duplicate stand-in types | Shared headers and the types check; review | Partly: the types check catches identical names, not the same class under two names |
| Running a contribution's code | `review` runs no contributor code except the compiler on their source; their tools are never applied | `tools/sweep.py` specs are Python: local use only |
| Distributing game code | Nothing from the game is stored; targets come from each contributor's own XEX | Done; `verify --facts` compares against recorded hashes and addresses (`config/target_facts.json`) |

What automation cannot prove: that names are right, that the source is what the developers wrote, and that
stand-ins reflect reality. These need provenance notes in headers (where each name and layout comes from) and human
review.

## What comes next

- Run the benchmark with real models (cheap and strong), tier by tier, to see what each can do unaided.
- Grow the mismatch findings and the search transformations as `docs/matching-notes.md` grows.
- Fill in `.github/CODEOWNERS` if you want GitHub to request your review on maintainer-owned files.
