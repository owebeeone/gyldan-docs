# COWAR alpha qualification

**Passed on 1 December 2026.** The tested member revision on `main` is `8facebea0d1dfd633cea4931599fbd591418f376`, with Gyldan Base `ebfb55018c3ab86eca6f4e0727b8cd3451bd2ccf`. All 34 tracked member files matched the GCI source bundle byte for byte. The GCI snapshot including the dependency is `64c3fc6f1cc329a17c2c12c558e41cf8ed52b6ed70b8e5a4644f667c8be12645`. This record was added after running the checks.

## Builds and ordinary entry points

All 13 configured GCI targets passed Debug and Release. With the two Raspberry Pi filesystems this gives 28 complete suite runs and 140 top-level CTest passes. Each suite exercises forced bucket collision, clone eligibility and I/O failure, the golden manifest, the external CLI and a package/consumer check. The latter installs to a private prefix, builds and runs a separate CMake consumer, and exercises source consumption with test dependency downloads disabled. The WSL Clang 18 ASan/UBSan Debug run passed all five tests separately. clang-format 19.1.5 reported no differences.

| Machine and execution mode | Compiler / CMake | Exercised |
| --- | --- | --- |
| Windows 11 AMD64, x64 and x86 binaries | MSVC 19.44.35228.0 / 4.4.5 | NTFS and ReFS targets for both architectures |
| Windows 10 AMD64, x64 and x86 binaries | MSVC 19.33.31630.0 / 4.4.5 | NTFS and ReFS targets for both architectures |
| WSL2 Linux 6.18.33.2, x86-64 | GCC 14.3.0 and Clang 18.1.8 / 4.2.3 | Native Linux code in both toolchains, additional Clang sanitizer run |
| Raspberry Pi Linux 6.12.62, AArch64 | GCC 14.2.0 / 3.31.6 | GCI verified XFS and Btrfs fixture mounts separately. The CLI required a positive successful clone count on creation and restoration on each mount. |
| Apple Silicon, Darwin 25.6 | AppleClang 21.0.0.21000099 / 4.3.3 | Native arm64 and Rosetta x86-64. The data volume reported APFS and 4,096-byte allocation blocks. Resource-fork and xattr fixtures exercised the range-copy route. |

The local GCI record is `C:/Users/gianni/.gci/runs/20261201-145813-q3uliqht/summary.json` with per-target logs beside it. From a configured checkout, reproduce the matrix with `gyldan-gci --repo . --dependency gyldan-base=../gyldan-base --parallel --max-workers 5`. Hosted jobs are defined in the member. The recorded runs used the listed machines. Hosted runner images and native Intel Mac hardware remain unqualified.

## Standalone install

A separate ordinary Git clone under the Windows temporary directory contained only COWAR. Gyldan Base was configured, built and installed in advance to a separate prefix. Its installed `gyldan-base-config.cmake` satisfied `find_package`. The checkout's sibling-source fallback was pointed at a nonexistent directory. The MSVC x64 Release configure/build/install completed with member tests disabled. A second project found the installed COWAR and Base packages, compiled and ran its consumer, and invoked the installed CLI target. Both consumer tests passed.

The installed standalone CLI then passed create/list/verify/extract, cross-volume fallback, physical ReFS sharing, and the closed-catalog reopen fixture. An identical install is available at `build/install/bin/cowar.exe` in the canonical member checkout. The observed executable is 225,792 bytes with SHA-256 `08c00ee5f1ee4c3f85686641cc6aa38628839b7c6d75d15f7f800c3d0cd4c1f9`. This identifies the tested binary. Build timestamps and toolchains can change binary hashes on recompilation. The [README](../README.md) contains the independent build commands.

## Data placement and transport

| Fixture | Creation | Extraction |
| --- | ---: | ---: |
| Same ReFS volume, 4 KiB archive page | 8,192 bytes cloned, 3 copied | 24,576 bytes cloned, 6 copied |
| Same ReFS volume, 64 KiB archive page | 131,072 bytes cloned, 3 copied | 393,216 bytes cloned, 6 copied |
| ReFS source to NTFS archive, then back to ReFS, 64 KiB page | 0 cloned, 65,540 copied | 0 cloned, 131,076 copied |

These are successful operation byte counts for the fixtures. On the local 4,096-byte-cluster ReFS volume, an independent retrieval-pointer check compared every one of 32 nonzero payload clusters. The source logical clusters, archive payload clusters and restored file clusters all mapped to the same physical cluster numbers. Rewriting the first source page and the second restored page preserved the other file's bytes and the independently verified archive. The test performs its own geometry query. The Linux qualification checked successful range cloning on both filesystems. Whole-volume allocation savings and Linux physical extent refcounts were outside these measurements.

The CLI suite verified and extracted a golden archive constructed independently in Python. It covered 4 KiB and 64 KiB pages, copy transport after removing source data, mixed and entirely sparse files, trailing holes, packed tails, exclusions, empty root and nested directories, hard-link identity, independent duplicates, private permissions, timestamps and supported native stream data. The Windows fixtures covered a directory ADS and a junction with an explicit inert omission. A Windows-to-WSL and WSL-to-Windows round trip exercised both native encodings on ordinary data, a hard-link pair, a relative symbolic link and an empty directory. The 64 KiB Windows archive and 4 KiB Linux return archive each verified on the receiving system. The recovered stream SHA-256 was `fec693f89f48c031885c1f617b47682623732a2a8a3650b1ff78333488876121`.

The collision regression forced unequal pages into one hash bucket, verified two distinct units and restored both byte sequences. Separate corrupt payload, manifest and footer cases were refused. A recomputed structural digest around an invalid path, a too-small logical output budget and attempts to overwrite an existing result also failed before publication.

## Gyldan fixture and reproduction

The optional fixture created a database, wrote a record in a committed transaction and closed it. It archived the catalog, copied the archive, removed its source, verified it, extracted into a new directory and reopened with the saved database ID. It fetched the saved record ID and checked its original title. This demonstrates reopening that deliberately stable fixture. Ordinary live archives can interleave changes and have no transactional or point-in-time catalog guarantee.

Run from the member checkout, substituting a writable directory on each named filesystem. The final command uses an environment with the Gyldan Shared Python bindings.

```text
python tests/roundtrip.py build/install/bin/cowar.exe
python tests/refs_sharing.py build/install/bin/cowar.exe REFS_DIRECTORY
python tests/cross_volume.py build/install/bin/cowar.exe REFS_DIRECTORY NTFS_DIRECTORY
python tests/catalog_reopen.py build/install/bin/cowar.exe
```

## Qualification boundaries

Owner-private extraction deliberately retains privileged metadata in the archive. The CLI reports per-object differences and exact mode refuses any loss before publishing. The tests covered private-mode behavior, native streams, acquisition failures and exact refusal. A separate ordinary-principal race against Windows staging, a complete privileged ACL/SACL replay matrix, power-cut recovery and sustained concurrent writer stress remain unqualified. Windows explicitly reports visible installation with namespace durability unconfirmed. Physical COW measurements concern the tested volume and workload. The original peer-blind GO covers the design revision recorded in the workzone verdict. These implementation results are engineering qualification for alpha.
