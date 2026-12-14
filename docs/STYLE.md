# Style

## Code

- `style(9)`, as in the FreeBSD tree.
- Identifiers are camelCase with the prefix of their driver: `cywfmBoardFind`, `rp1fanTick`. Shared code uses the prefix `rpi`.
- Code that needs no kernel goes into its own file, so that a host test can compile it. Such a file includes kernel headers only inside `#ifdef _KERNEL`.
- A changed file keeps at least 98 percent line coverage in the host tests.
- No code and no facts from Linux. Facts come from the vendor's documents, the boot firmware, the FreeBSD tree and measurements on a board.

## Where a fact comes from

Documents mark facts about hardware:

| Mark | Meaning |
| --- | --- |
| **[M]** | measured on a board |
| **[R]** | read in a named source |
| **[U]** | unverified; the text names the check that would settle it |

## Documents

- A README tells a reader how to install and use the driver. Test counts and the way something was tested belong in `docs/`.
- One status for each thing: it works, or it is not tested on a board.
- When a status changes, rewrite the sentence. Do not add a second one.
- Plain English and short sentences.

## Commits and tags

- One driver per commit where possible. Start the message with the driver: `soc: ...`.
- All drivers share one version, written once in `VERSION` at the top; a Makefile, a script or a README badge never holds its own number (`tests/test_versions.sh` checks). A release is one tag `v<version>` for the whole repository, and it raises the number of every driver, changed or not.
- A version never goes down. The first release here is 1.0.0, above the last version of every old repository.
- The top `CHANGELOG.md` lists each release and the changes to `common/`, `tools/` and `docs/`. The driver changelogs hold the details.
