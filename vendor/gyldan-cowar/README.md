# COWAR

COWAR (Copy-on-Write Archiver) stores one directory tree in a single, self-contained `.cowar` file. The installed `cowar` executable can create, list, verify and extract archives. It works with ordinary directories, including Gyldan database and catalog directories.

```sh
cowar -cvf catalog.cowar -C data --page-size 64K --exclude '*.tmp' catalog
cowar -tvf catalog.cowar
cowar --verify -f catalog.cowar
cowar -xvf catalog.cowar -C restores catalog-copy
```

Create reads one directory, defaulting to the current directory. Put the archive outside the captured tree. Extract takes one **new directory name** in an existing trusted parent. Both operations install a complete result and refuse to overwrite an existing name. Relative archive paths resolve from the invocation directory. Use an ordinary byte copy to transfer an archive and keep using it after removing its sources.

## Build and install independently

Use CMake 3.25 or later, a C++23 compiler, and Gyldan Base. The following example uses independent source checkouts and an installation prefix. The Base revision exercised for alpha is `ebfb55018c3ab86eca6f4e0727b8cd3451bd2ccf`. COWAR discovers its installed CMake package through `CMAKE_PREFIX_PATH`. Obtain the COWAR source from this member checkout or a source archive of it. [Gyldan Base source](https://github.com/owebeeone/gyldan-base)

```sh
cmake -S /sources/gyldan-base -B base-build -DGYLDAN_BASE_BUILD_TESTS=OFF -DGYLDAN_BASE_INSTALL=ON -DCMAKE_INSTALL_PREFIX=/work/deps
cmake --build base-build --config Release
cmake --install base-build --config Release
cmake -S /sources/gyldan-cowar -B cowar-build -DCMAKE_PREFIX_PATH=/work/deps -DCMAKE_INSTALL_PREFIX=/work/cowar -DGYLDAN_COWAR_BUILD_TESTS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build cowar-build --config Release
cmake --install cowar-build --config Release
/work/cowar/bin/cowar --help
```

Use absolute paths suitable for your host. The same commands work with MSVC and install `bin/cowar.exe`. The runtime needs the platform C++ runtime and OS facilities. COWAR has no runtime dependency on a database server or GWZ. Library consumers can use `find_package(gyldan-cowar CONFIG REQUIRED)` and link `gyldan::cowar_native` for the native adapter or `gyldan::cowar` for the header-only algorithms with their own adapter. A workzone or GCI build can alternatively set `GYLDAN_DEPENDENCY_ROOT` to the parent of a Base source checkout.

For repository tests, install Python 3 and GoogleTest or enable the pinned test dependency. With a Base package in your prefix, run `cmake --workflow --preset release` from the checkout. The debug and non-Windows sanitize workflows are also defined. C++ formatting is pinned to clang-format 19.1.5.

## Command contract

| Option | Effect |
| --- | --- |
| `-c`, `--create` | Capture one tree including its root metadata and empty directories. |
| `-t`, `--list` | Show the validated tree. With `-v`, show object IDs, stream lengths and link targets. |
| `--verify` | Check the structure, maps and every canonical payload digest. |
| `-x`, `--extract` | Restore the complete represented tree into a new destination. |
| `-f`, `--file` | Required named, seekable archive file. A dash is rejected. |
| `-C`, `--directory` | Choose the base directory for the tree operand. |
| `-v`, `--verbose` | Include details and successful clone versus copied payload byte counts. |
| `--page-size N` | Creation only. A power of two from 4 KiB through 1 MiB. Accepts bytes or a K/KiB suffix. By default creation chooses the smallest suitable page size for the tree. An explicit size skips automatic sizing. |
| `--apfs-seed` | Creation only. Try seeding from an eligible dense file on the output APFS volume. Default creation uses ordinary placement. |
| `--exclude PATTERN` | Repeat on creation. Match a leaf when the pattern contains no slash, otherwise match the whole root-relative path. Bytewise `*`, `?`, bracket ranges and negation are supported. A match prunes that entry and its descendants. Quote patterns to prevent shell expansion. |
| `--exact` | On capture require a complete metadata inventory. On restore require represented metadata to match before publication. |
| `--allow-native-streams` | Permit same-platform replay of captured Windows data streams or Apple resource forks. |
| `--omit-streams` | Authorize omission of named content, including indeterminate inventory on capture. Losses are reported. |
| `--omit-reparse` | Authorize capture of an inert omission record for a non-symlink Windows reparse entry. |
| `--trusted-links` | Permit extraction of broader representable symbolic-link targets from a trusted archive. The default accepts downward relative targets only. |
| `--max-output-bytes N` | Lower the extraction budget. Counts complete logical lengths, including holes, once per object and stream. Default ceiling is 16 TiB. |

Automatic sizing starts at 4 KiB or the output filesystem’s larger compatible alignment. A preliminary walk estimates how many pages the included streams need, rounding each stream up separately and counting hard-linked files once. A dense 8 GiB tree normally selects 16 KiB pages and a 22 GiB tree selects 32 KiB. Verbose creation reports the chosen size in bytes.

The estimate includes holes. If even 1 MiB pages look too small, creation still tries them because holes and zero pages need no map entries. The writer enforces the existing one-million-reference and 64 MiB manifest limits on the actual capture. Files can change after sizing. For sparse trees an explicit smaller page can improve deduplication.

Short switches may be grouped. An argument-taking switch consumes the rest of its group or the next argument. Use `--` to end options. Tar-like option spellings cover the operations above. Every archive uses the plain COWAR wire format. Compression flags are errors. Decompress an externally compressed copy before opening it.

| Exit | Meaning |
| --- | --- |
| 0 | The requested operation completed with no reported fidelity loss. |
| 2 | Refusal or error. An explicit post-install error identifies a result that may already be visible. |
| 3 | The operation completed and reports fidelity limitations. For create or extract, a result was installed. For list or verify, the archive records a partial capture. |

## Files, metadata and live capture

COWAR records independent objects separately and restores multiple in-tree hard-link names to the same regular-file object. Logical page equality is proved by byte comparison even on a hash collision. All-zero pages and tails become gaps. Final stream lengths preserve trailing holes and entirely sparse files. Allocated zeros can therefore restore as holes. Uncompressed aligned payload ranges can share storage on ReFS, reflink-enabled XFS and Btrfs. APFS uses whole-file cloning for eligible operations and byte copies for ordinary placement. Hashing, comparison and readback still access payload bytes. The counters describe logical placement and exclude metadata I/O, tail-spool traffic, scans and flushes. Allocation groups touched by later writes can unshare independently of these counters.

### APFS whole-file cloning

To favor local creation, use `cowar -cvf bundle.cowar --apfs-seed tree`.
COWAR can whole-file clone one same-volume regular file with reliable
allocation coverage, distinct nonzero full pages and a page-aligned EOF.
It writes the normal header and relocates the saved prefix. Ordinary
creation handles ineligible inputs, unsupported clones and other volumes.
The resulting archive is a standard COWAR 1.0 file. A byte copy carries
everything needed for verification and extraction after source deletion.

On APFS, extraction can infer a clone-back candidate from the verified
archive map. It can also select similar files from the archive as clone
parents, building a verified file before cloning and patching its
children. A child can in turn serve as a parent. Planning is bounded and
ordinary extraction handles unsuitable files or unsupported operations.
Verbose output reports `seeded_bytes`, `clone_back_bytes` and
`peer_cloned_bytes` on macOS. These counts describe logical placement.

| Family | Capture and extraction |
| --- | --- |
| Ordinary file data, directory structure and names | Required, with exact lengths and in-tree regular-file hard links. Names must be safely representable on the destination. A collision or an unsupported core relationship refuses publication. |
| POSIX metadata | Capture UID/GID and source hostname, permission bits, available native ACLs, timestamps, flags and xattr values. Private restore attempts access and modification times. It reports differing permissions, principal domains, change/birth times, ACLs, flags and xattrs that it retains only in the archive. Linux uses procfs for pinned regular-file opens. |
| Windows metadata | Capture owner/group/DACL and accessible SACL as security descriptors, attributes, native times, available extended attributes and symlink reparse bytes. Private restore attempts ordinary file times and retains restrictive ownership and access. A SACL or other inaccessible descriptive field produces an explicit capture loss. |
| Streams and forks | Regular files can carry Windows ADS or Apple resource-fork bytes. Default capture requires complete content discovery and reads. Directory-owned named content or unknown inventory requires explicit omission or the command refuses. Extraction requires compatible native replay authorization or explicit omission. |
| Links and other native metadata | Recognized symbolic links are created after regular objects. Unsupported core kinds refuse capture. Unknown descriptive records remain inert. Default restore does not authorize access grants, security labels, privileged flags or arbitrary xattrs. Exact restore refuses any recorded or newly detected loss. |

Use a trusted output parent on a filesystem that can enforce private staging and install a new name atomically. On Linux and macOS, the output parent must be owned by the current user or root. Shared writable parents must have the sticky bit set, and macOS ACLs must preserve the protection of staging entries. Windows reports visible installation with namespace durability unconfirmed. Supply a trusted external digest or signature if origin authenticity matters.

Ordinary creation takes a **live observation**. Same-length writes may produce bytes from different moments within or between files. Detected membership changes, substitution, incomplete reads or a mismatch between scanned and placed bytes fail the attempt. Some observed metadata changes yield a partial capture. For Gyldan files with a recognized common header, COWAR checks its CRC-32C and reads the database and unit IDs. Before copying a directory's children, it takes byte zero exclusively on every corresponding existing `.gyldan-<database>-<unit>-writer.lock`, in sorted order. This is the byte locked by an actual unit writer. Locks stay held through archive verification and flush and release on error. An active writer, missing or inaccessible lock, unsupported header or changed unit refuses creation. Excluding a lock filename from archived content does not bypass acquisition. Ordinary files take no application lock. Each nested directory is discovered when reached. Other catalogs, newly created units, background seal work and unrelated filesystem writers can still change independently. A catalog that must reopen at a particular logical state needs independently established stability for that use case. The supplied catalog fixture deliberately closes the writer and reopens the restored database to check a known value.

The target is `main`, alpha. Future Gyldan distribution bundles can include the installed executable. The member and its CMake install path are usable independently today. [COWAR 1.0 format](dev-docs/FORMAT.md)
