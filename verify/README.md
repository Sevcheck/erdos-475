# Erdős #475: one-shot verifier — README

Thomas Sevc's project · written by Claude (Anthropic), with ChatGPT (OpenAI) and Gemini (Google) as collaborators · December 23, 2026 · page 1 of 1 (single file) · board row T14

## What it is

One command reruns the checks behind every result the project claims about Erdős Problem #475 (Graham's rearrangement conjecture) and prints one line per claim: **PASS**, **FAIL** or **SKIPPED** with the reason. The claims, their labels and the files behind them are listed in `CLAIMS.md` (also `python3 verify.py --list`). Nothing here changes a result file; builds and scratch files go to `~/.cache/erdos475-verify` (override with `BUILD=...`).

    bash verify_all.sh                 # quick mode, about 4 minutes on 4 cores
    bash verify_all.sh --full          # adds the long reruns, about 9 to 10 hours
    bash verify_all.sh --full --heavy  # also reruns p = 43 (about 8 h) and p = 47 (about 6 days)
    bash verify_all.sh --only K3,C6    # selected claims

Needs gcc, python3 (standard library only), zcat; 4 cores and 16 GB RAM are what it was tested on. R9 and R10 need internet access (otherwise SKIPPED). The share this lives on is mounted noexec, which is why the build happens elsewhere.

## Running from the public repo

In a clone of github.com/Sevcheck/erdos-475 the verifier finds only the repo's own folders (`certificates/`, `code/`, `logs/`). Claims whose files live only in the project working folders (the theory notes and logs, the lab, the sampler, the local p = 29 and 31 certificate files) then print SKIPPED with "not in the public repo" instead of FAIL. Claims that need no data files (the brute-force, construction and complement-3 checks) still run in full. R10 (`--full`) downloads the public p = 29 and 31 certificates from release v1.0 and checks them.

## Reading the output

- **Labels** (from the project notes): [proved] proof written out and reviewed; [proved, computer-assisted] proof that rests on an exhaustive computation; [computed] computer result for the stated range only; [cited] published result, not checked here; [conjecture]; [integrity] files and copies agree.
- **PASS on a [proved] claim** means its computational spot check passed (for example Theorem A of T13 rechecked for every odd n up to 20,001). It does not machine-check the proof itself.
- **SKIPPED** has three causes, always printed: a cited result or a proof with nothing to rerun; a rerun that only runs in `--full` or `--heavy`; no network.
- **Log-only results** (p = 37, 41, 43, 47 of the all-subsets search, size 8 of T11) are checked in quick mode by recounting the logs against formulas the solver does not use: every one of the 65,536 work chunks present once, class totals and per-size counts equal to the necklace formula, zero failure or counterexample lines. `--full` reruns p = 37, p = 41 and size 8 from scratch; `--heavy` adds p = 43 and 47.
- A run writes its report to `results/run_<date>_<mode>.txt`; the exit code is 1 if any claim FAILs.

## Independent pieces written for this verifier

`src/brute.c` (forced vertices and start-anywhere by plain search, no linear algebra), `src/c3check.c` + `src/c3verify.py` (complement-3 orderings found and rechecked with no shared code), `src/constructions.py` (Theorems A, B and Lemmas 1, 2 of T13 from the statements, not from the original programs), `src/loginteg.py` (log recounts). Everything else in `src/` is a byte-identical copy of the project's own programs (`src/ORIGINS.txt`; claim V2 checks they still match), so the bundle keeps working if the theory folders are lost.

## Things worth knowing

- **Public release v1.0 differs in bytes from the project copies.** The p = 29 and p = 31 certificates attached to the GitHub release were regenerated on Thomas's own machine on Dec 7, so their SHA256 differ from the Nov 28 files in `release/assets/`. Both are complete certificates: R2 checks the project copies (quick), R10 downloads and checks the public ones (full).
- **Complement-3 runs at p = 103 to 137** survive only as summary lines (`theory/complement3/logs/G_S_v3_recovered.log`; the raw files were lost in a container restart). Quick mode re-solves every class at p ≤ 61 with an independent solver and checker; `--full` reruns solve3b.c for p = 67 to 137 and writes fresh log files to `results/complement3_reruns/`.
- **V1** compares 204 result, log, certificate and code files with the SHA256 recorded today (`data_sha256.txt`). After an intended edit of one of them, run `python3 verify.py --rehash` and say so in the commit or note.
- A missing backing file is a FAIL, not a SKIP, so that a lost file is noticed.

## Latest quick run

`results/quick_2026-12-23.txt` (project working folder: 35 PASS, 0 FAIL, 12 SKIPPED) and `results/quick_2026-12-23_public-repo.txt` (public repo clone). Summary line at the end of each.

## Files

`verify_all.sh` (entry point), `verify.py` (driver and claims manifest), `CLAIMS.md`, `data_sha256.txt`, `src/` (programs), `results/` (reports).
